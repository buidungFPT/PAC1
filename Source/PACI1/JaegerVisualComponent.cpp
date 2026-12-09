#include "JaegerVisualComponent.h"
#include "JaegerMotion.h"
#include "JaegerDynamics.h"
#include "PacificEffects.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
#include "BoneContainer.h"
#include "Misc/PackageName.h"
#include "Engine/SkinnedAssetCommon.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

namespace
{
// Slot order = model index (see JaegerWeapons.h and Scripts/Generated/Mechs).
const TCHAR* Ids[] = {TEXT("Atlas09"), TEXT("Aether02"), TEXT("Seraph03"), TEXT("Ronin04"),
    TEXT("Scorpio05"), TEXT("Titan06")};
const TCHAR* Names[] = {TEXT("ATLAS-09"), TEXT("AETHER-02"), TEXT("SERAPH-03"), TEXT("RONIN-04"),
    TEXT("SCORPIO-05"), TEXT("TITAN-06")};
static_assert(UE_ARRAY_COUNT(Ids) == UJaegerVisualComponent::ModelCount && UE_ARRAY_COUNT(Names) == UJaegerVisualComponent::ModelCount,
    "Model tables must match ModelCount");
}

UJaegerVisualComponent::UJaegerVisualComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
    SetCollisionEnabled(ECollisionEnabled::NoCollision);
    BoundsScale = 1.5f;
}

const TCHAR* UJaegerVisualComponent::ModelId(int32 Index)
{
    return Index >= 0 && Index < ModelCount ? Ids[Index] : TEXT("");
}

FString UJaegerVisualComponent::GetModelName() const
{
    return ModelIndex >= 0 ? Names[ModelIndex] : TEXT("Model unavailable");
}

int32 UJaegerVisualComponent::Joint(const TCHAR* Name) const
{
    return GetBoneIndex(FName(Name));
}

bool UJaegerVisualComponent::HasLocomotionRig() const
{
    for (const TCHAR* Name : {TEXT("pelvis"), TEXT("spine"), TEXT("thigh_l"), TEXT("calf_l"),
            TEXT("foot_l"), TEXT("thigh_r"), TEXT("calf_r"), TEXT("foot_r")})
        if (Joint(Name) == INDEX_NONE) return false;
    return true;
}

bool UJaegerVisualComponent::SelectModel(int32 Index)
{
    if (Index < 0 || Index >= ModelCount) return false;
    const FString Path = FString::Printf(TEXT("/Game/Mechs/%s/SK_%s.SK_%s"), Ids[Index], Ids[Index], Ids[Index]);
    USkeletalMesh* Mesh = LoadObject<USkeletalMesh>(nullptr, *Path);
    if (!Mesh || !Mesh->GetSkeleton()) return false;
    SetSkinnedAssetAndUpdate(Mesh, true);
    for (int32 LOD = 0; LOD < Mesh->GetLODNum(); ++LOD) ShowAllMaterialSections(LOD);
    const FReferenceSkeleton& Skeleton = Mesh->GetRefSkeleton();
    ReferenceLocal = Skeleton.GetRefBonePose();
    Parents.SetNum(ReferenceLocal.Num());
    for (int32 Bone = 0; Bone < Parents.Num(); ++Bone) Parents[Bone] = Skeleton.GetParentIndex(Bone);
    BoneSpaceTransforms = ReferenceLocal;
    RebuildPose();
    ReferenceComponent = PoseComponent;
    ModelIndex = Index;
    bHasFacingIntent = false;
    Attack = {};
    ClipChain = {};
    bTriggerActive = bMeleeClipActive = false;
    TriggerTime = TriggerLength = ClipTime = ClipWeight = 0;
    LocoWeight = LocoPhase = IdleTime = MotionWeight = 0;
    LoadClips();
    WeaponCycle = {};
    bWeaponTransitionPending = bWeaponWasReady = false;
    bWeaponShot = false;
    bMeleeMode = !HasRangedWeapon();
    bRequestedMeleeMode = bMeleeMode;
    bMeleeImpact = false;
    AimYaw = AimPitch = 0;
    RunWeight = 0;
    bFootContact = false;
    // Imported source units vary; fit the visible original mesh to the existing capsule.
    const FBoxSphereBounds Bounds = Mesh->GetBounds();
    const float Scale = 540.f / FMath::Max(1.f, float(Bounds.BoxExtent.Z * 2));
    SetRelativeScale3D(FVector(Scale));
    SetRelativeLocation(FVector(0, 0, -280 - (Bounds.Origin.Z - Bounds.BoxExtent.Z) * Scale));
    PreviousYaw = GetComponentRotation().Yaw;
    MarkRefreshTransformDirty();
    RefreshBoneTransforms();
    UE_LOG(LogTemp, Display, TEXT("MECH_SELECTED %s bones=%d rig=%d"), Ids[Index], ReferenceLocal.Num(), HasLocomotionRig());
    return true;
}

void UJaegerVisualComponent::LoadClips()
{
    ClipAssets.Init(nullptr, JaegerClip::ClipCount);
    for (auto& Bones : ClipBones) Bones.Reset();
    for (int32 Loop = 0; Loop < 2; ++Loop)
    {
        LocoCycle[Loop] = 0;
        LocoContact[Loop][0] = LocoContact[Loop][1] = -1;
    }
    if (ModelIndex < 0 || ModelIndex >= ModelCount) return;
    for (int32 Clip = 0; Clip < JaegerClip::ClipCount; ++Clip)
    {
        const EJaegerClip Id = EJaegerClip(Clip);
        FString Package = FString::Printf(TEXT("/Game/Mechs/%s/Anims/A_%s_%s"), ModelId(ModelIndex), ModelId(ModelIndex),
            ANSI_TO_TCHAR(JaegerClip::Name(Id)));
        if (JaegerClip::IsLocomotion(Id))
        {
            const FString EpicPackage = FString::Printf(TEXT("/Game/Mechs/%s/GASP/A_%s_%s"),
                ModelId(ModelIndex), ModelId(ModelIndex), ANSI_TO_TCHAR(JaegerClip::Name(Id)));
            Package = EpicPackage;
        }
        // Missing clips keep the reference pose; never synthesize a legacy gait.
        if (!FPackageName::DoesPackageExist(Package)) continue;
        UAnimSequence* Sequence = LoadObject<UAnimSequence>(nullptr,
            *(Package + TEXT(".") + FPackageName::GetShortName(Package)), nullptr, LOAD_NoWarn | LOAD_Quiet);
        if (!Sequence || !Sequence->GetSkeleton()) continue;
#if WITH_EDITOR
        // A freshly imported/loaded sequence may still be compressing; sampling it then returns the rest pose.
        Sequence->WaitOnExistingCompression();
#endif
        const FReferenceSkeleton& Reference = Sequence->GetSkeleton()->GetReferenceSkeleton();
        auto AddBones = [&](const auto& BoneNames, bool bUpper)
        {
            for (const char* Name : BoneNames)
            {
                const FName Bone(ANSI_TO_TCHAR(Name));
                const int32 MeshBone = GetBoneIndex(Bone), SkeletonBone = Reference.FindBoneIndex(Bone);
                if (MeshBone != INDEX_NONE && SkeletonBone != INDEX_NONE)
                    ClipBones[Clip].Add({MeshBone, SkeletonBone, Bone == FName(TEXT("pelvis")), bUpper});
            }
        };
        AddBones(JaegerClip::UpperBodyBones, true);
        if (JaegerClip::IsFullBody(Id)) AddBones(JaegerClip::LowerBodyBones, false);
        if (!ClipBones[Clip].IsEmpty()) ClipAssets[Clip] = Sequence;
        if (ClipAssets[Clip] && (Id == EJaegerClip::Walk || Id == EJaegerClip::Run)) MeasureLocomotionClip(Clip);
    }
}

void UJaegerVisualComponent::MeasureLocomotionClip(int32 Clip)
{
    // Natural ground speed (planted-foot sweep) and foot contact phases, measured from the imported loop itself
    // to synchronize playback and contact events without changing the authored pose.
    const int32 Loop = Clip == int32(EJaegerClip::Run) ? 1 : 0;
    const UAnimSequence* Sequence = ClipAssets[Clip];
    const float Length = Sequence->GetPlayLength();
    const FReferenceSkeleton& Reference = Sequence->GetSkeleton()->GetReferenceSkeleton();
    const TArray<FTransform>& Rest = Reference.GetRefBonePose();
    constexpr int32 Samples = 96;
    double GroundSpeed = 0;
    for (int32 Side = 0; Side < 2; ++Side)
    {
        const int32 Foot = Reference.FindBoneIndex(Side ? TEXT("foot_r") : TEXT("foot_l"));
        if (Foot == INDEX_NONE || !(Length > 0)) return;
        TArray<int32> Chain;
        for (int32 Bone = Foot; Bone != INDEX_NONE; Bone = Reference.GetParentIndex(Bone)) Chain.Insert(Bone, 0);
        double X[Samples];
        for (int32 Sample = 0; Sample < Samples; ++Sample)
        {
            FTransform Component = FTransform::Identity;
            for (const int32 Bone : Chain)
            {
                FTransform Local = Rest[Bone];
                // The runtime never animates the root (the pipeline's floor lift is keyed there): measure the same way.
                if (Reference.GetParentIndex(Bone) != INDEX_NONE)
                    Sequence->GetBoneTransform(Local, FSkeletonPoseBoneIndex(Bone), double(Length) * Sample / Samples, false);
                Component = Local * Component;
            }
            X[Sample] = Component.GetLocation().X;
        }
        GroundSpeed += JaegerClip::GroundSpeed(X, Samples, Length) * .5;
        LocoContact[Loop][Side] = float(JaegerClip::ContactPhase(X, Samples));
    }
    LocoCycle[Loop] = float(GroundSpeed * Length);
    UE_LOG(LogTemp, Display, TEXT("MECH_LOCO_CLIP %s %s cycle=%.1fcm length=%.3fs contacts=%.3f/%.3f"), ModelId(ModelIndex),
        ANSI_TO_TCHAR(JaegerClip::Name(EJaegerClip(Clip))), LocoCycle[Loop], Length, LocoContact[Loop][0], LocoContact[Loop][1]);
}

float UJaegerVisualComponent::GetLocomotionCycle(EJaegerClip Clip) const
{
    if ((Clip != EJaegerClip::Walk && Clip != EJaegerClip::Run) || !HasClip(Clip)) return 0;
    return LocoCycle[Clip == EJaegerClip::Run ? 1 : 0] * float(GetComponentScale().Z);
}

void UJaegerVisualComponent::ApplyLocomotionPose(float LowerWeight, float UpperWeight)
{
    // Walk and Run share a normalized phase (the pipeline aligns their left contacts); RunWeight blends them.
    const UAnimSequence* Walk = ClipAssets[int32(EJaegerClip::Walk)];
    const UAnimSequence* Run = ClipAssets[int32(EJaegerClip::Run)];
    if (!Walk) return;
    const float RunBlend = Run && LocoCycle[1] > 1 ? RunWeight : 0.f;
    const TArray<FTransform>& Rest = Walk->GetSkeleton()->GetReferenceSkeleton().GetRefBonePose();
    for (const FClipBone& Bone : ClipBones[int32(EJaegerClip::Walk)])
    {
        const float Weight = Bone.bUpper ? UpperWeight : LowerWeight;
        if (Weight <= 0 || !BoneSpaceTransforms.IsValidIndex(Bone.MeshBone) || !Rest.IsValidIndex(Bone.SkeletonBone)) continue;
        FTransform Local = Rest[Bone.SkeletonBone];
        Walk->GetBoneTransform(Local, FSkeletonPoseBoneIndex(Bone.SkeletonBone), LocoPhase * Walk->GetPlayLength(), false);
        if (RunBlend > 0)
        {
            // One skeleton per mecha: the Run asset shares bone indices with the Walk asset.
            FTransform RunLocal = Rest[Bone.SkeletonBone];
            Run->GetBoneTransform(RunLocal, FSkeletonPoseBoneIndex(Bone.SkeletonBone), LocoPhase * Run->GetPlayLength(), false);
            Local.SetRotation(FQuat::Slerp(Local.GetRotation(), RunLocal.GetRotation(), RunBlend).GetNormalized());
            Local.SetTranslation(FMath::Lerp(Local.GetTranslation(), RunLocal.GetTranslation(), RunBlend));
        }
        if (const UAnimSequence* Idle = ClipAssets[int32(EJaegerClip::Idle)])
        {
            FTransform IdleLocal;
            Idle->GetBoneTransform(IdleLocal, FSkeletonPoseBoneIndex(Bone.SkeletonBone), IdleTime, false);
            Local.SetRotation(FQuat::Slerp(IdleLocal.GetRotation(), Local.GetRotation(), MotionWeight).GetNormalized());
            Local.SetTranslation(FMath::Lerp(IdleLocal.GetTranslation(), Local.GetTranslation(), MotionWeight));
        }
        FTransform& Current = BoneSpaceTransforms[Bone.MeshBone];
        Current.SetRotation(FQuat::Slerp(Current.GetRotation(), Local.GetRotation(), Weight).GetNormalized());
        if (Bone.bTranslate) Current.SetTranslation(FMath::Lerp(Current.GetTranslation(), Local.GetTranslation(), Weight));
    }
    RebuildPose();
}

bool UJaegerVisualComponent::HasClip(EJaegerClip Clip) const
{
    return ClipAssets.IsValidIndex(int32(Clip)) && ClipAssets[int32(Clip)] != nullptr;
}

float UJaegerVisualComponent::GetClipLength(EJaegerClip Clip) const
{
    return HasClip(Clip) ? float(ClipAssets[int32(Clip)]->GetPlayLength()) : 0.f;
}

unsigned UJaegerVisualComponent::MeleeClipMask() const
{
    unsigned Mask = 0;
    for (int32 Clip = 0; Clip < JaegerClip::MeleeCount; ++Clip)
        if (HasClip(EJaegerClip(Clip))) Mask |= JaegerClip::Bit(EJaegerClip(Clip));
    return Mask;
}

bool UJaegerVisualComponent::PlayClip(EJaegerClip Clip)
{
    // Walk/Run are loops driven by travel speed (UpdatePose), never one-shot triggers.
    if (!HasClip(Clip) || JaegerClip::IsLocomotion(Clip)) return false;
    if (bTriggerActive && TriggerClip == EJaegerClip::Death) return Clip == EJaegerClip::Death;
    TriggerClip = Clip;
    TriggerTime = 0;
    TriggerLength = FMath::Max(.01f, ClipAssets[int32(Clip)]->GetPlayLength());
    bTriggerActive = true;
    if (Clip == EJaegerClip::Death)
    {
        Attack = {};
        bMeleeClipActive = bMeleeImpact = false;
    }
    return true;
}

void UJaegerVisualComponent::StopClip()
{
    bTriggerActive = bMeleeClipActive = false;
    TriggerTime = TriggerLength = ClipTime = ClipWeight = 0;
}

bool UJaegerVisualComponent::PlayHitReaction()
{
    if (bTriggerActive && (TriggerClip == EJaegerClip::Death || TriggerTime < .3f)) return false;
    return PlayClip(ClipChain.NextHit()) || PlayClip(ClipChain.NextHit());
}

bool UJaegerVisualComponent::ResolveClip(EJaegerClip& Clip, float& Time, float& Weight) const
{
    if (bTriggerActive)
    {
        Clip = TriggerClip;
        Time = float(JaegerClip::SampleTime(TriggerTime, TriggerLength, JaegerClip::Mode(Clip)));
        Weight = float(JaegerClip::PlaybackWeight(TriggerTime, TriggerLength,
            Clip == EJaegerClip::Death ? JaegerClip::DeathBlendIn : JaegerClip::ReactBlendIn,
            JaegerClip::ReactBlendOut, JaegerClip::Mode(Clip)));
    }
    else if (bMeleeClipActive && HasClip(MeleeClip))
    {
        Clip = MeleeClip;
        // The 1.0 s attack cycle is the clock: the clip is stretched so its impact lands at t=.35.
        Time = float(JaegerClip::WarpAttackToClip(Attack.Time, ClipAssets[int32(Clip)]->GetPlayLength()));
        Weight = float(JaegerClip::Weight(Attack.Time, JaegerClip::AttackLength,
            JaegerClip::MeleeBlendIn, JaegerClip::MeleeBlendOut, false));
    }
    else return false;
    return HasClip(Clip);
}

void UJaegerVisualComponent::ApplyClipPose(bool bAfterLegs)
{
    EJaegerClip Clip;
    float Time, Weight;
    if (!ResolveClip(Clip, Time, Weight))
    {
        if (!bAfterLegs) ClipTime = ClipWeight = 0;
        return;
    }
    if (!bAfterLegs) { ClipTime = Time; ClipWeight = Weight; }
    if (JaegerClip::IsFullBody(Clip) != bAfterLegs || Weight <= 0) return;
    const UAnimSequence* Sequence = ClipAssets[int32(Clip)];
    const TArray<FTransform>& Rest = Sequence->GetSkeleton()->GetReferenceSkeleton().GetRefBonePose();
    for (const FClipBone& Bone : ClipBones[int32(Clip)])
    {
        if (!BoneSpaceTransforms.IsValidIndex(Bone.MeshBone) || !Rest.IsValidIndex(Bone.SkeletonBone)) continue;
        FTransform Local = Rest[Bone.SkeletonBone];
        Sequence->GetBoneTransform(Local, FSkeletonPoseBoneIndex(Bone.SkeletonBone), Time, false);
        FTransform& Current = BoneSpaceTransforms[Bone.MeshBone];
        Current.SetRotation(FQuat::Slerp(Current.GetRotation(), Local.GetRotation(), Weight).GetNormalized());
        if (Bone.bTranslate) Current.SetTranslation(FMath::Lerp(Current.GetTranslation(), Local.GetTranslation(), Weight));
    }
    RebuildPose();
}

void UJaegerVisualComponent::SetFacingIntent(float WorldYaw)
{
    if (!FMath::IsFinite(WorldYaw)) return;
    FacingYaw = FRotator::NormalizeAxis(WorldYaw);
    bHasFacingIntent = true;
}

float UJaegerVisualComponent::GetTurnDriveScale() const
{
    // Imported animation no longer gates the movement motor through procedural contacts.
    return 1.f;
}

bool UJaegerVisualComponent::CycleModel(int32 Direction)
{
    // Missing imports never remove the currently working model.
    for (int32 Offset = 1; Offset <= ModelCount; ++Offset)
    {
        const int32 Index = JaegerMotion::NextModel(ModelIndex < 0 ? 0 : ModelIndex,
            Direction * Offset, ModelCount);
        if (SelectModel(Index)) return true;
    }
    return false;
}

void UJaegerVisualComponent::RebuildPose()
{
    PoseComponent.SetNum(BoneSpaceTransforms.Num());
    for (int32 Bone = 0; Bone < BoneSpaceTransforms.Num(); ++Bone)
        PoseComponent[Bone] = Parents[Bone] == INDEX_NONE ? BoneSpaceTransforms[Bone]
            : BoneSpaceTransforms[Bone] * PoseComponent[Parents[Bone]];
}

void UJaegerVisualComponent::RotateJoint(int32 Bone, const FQuat& ComponentDelta)
{
    if (!PoseComponent.IsValidIndex(Bone)) return;
    FTransform Desired = PoseComponent[Bone];
    Desired.SetRotation((ComponentDelta * Desired.GetRotation()).GetNormalized());
    BoneSpaceTransforms[Bone] = Parents[Bone] == INDEX_NONE ? Desired
        : Desired.GetRelativeTransform(PoseComponent[Parents[Bone]]);
    RebuildPose();
}

void UJaegerVisualComponent::UpdatePose(float DeltaTime, FVector WorldVelocity, FRotator RelativeAim, bool bFiring, bool bGrounded)
{
    bFootContact = false;
    bMeleeImpact = false;
    bWeaponShot = false;
    if (!HasLocomotionRig() || DeltaTime <= 0 || ReferenceLocal.IsEmpty()) return;
    const float Dt = DeltaTime;
    bool bBeginDeployment=false;
    if (bWeaponTransitionPending)
    {
        EmitWeaponTransform(false);
        bWeaponTransitionPending=false;
    }
    if (SupportsCombatModes())
    {
        if (IsRetractingWeapon())
        {
            // Retract the old geometry completely before changing the active loadout.
            WeaponCycle.Advance(Dt, false, ModelIndex, bMeleeMode);
            if (WeaponCycle.Deployment <= 0)
            {
                bMeleeMode = bRequestedMeleeMode;
                WeaponCycle = {};
                bBeginDeployment=true;
            }
            bFiring = false;
        }
        else
            bWeaponShot = WeaponCycle.Advance(Dt, bFiring && CanAttack(), ModelIndex,
                bMeleeMode, true);
    }
    if (!IsRanged() && CanAttack() && !(bTriggerActive && TriggerClip == EJaegerClip::Death)) bMeleeImpact = Attack.Advance(Dt, bFiring);
    // A new strike starts at Time==0: pick the next available imported strike.
    if (Attack.Active && Attack.Time <= 0)
    {
        const EJaegerClip Next = ClipChain.NextMelee(MeleeClipMask());
        bMeleeClipActive = Next != EJaegerClip::Count;
        if (bMeleeClipActive) MeleeClip = Next;
    }
    if (!Attack.Active || IsRanged()) bMeleeClipActive = false;
    if (bTriggerActive)
    {
        TriggerTime += Dt;
        if (JaegerClip::HoldsLastFrame(TriggerClip)) TriggerTime = float(JaegerClip::SampleTime(TriggerTime, TriggerLength, JaegerClip::Mode(TriggerClip)));
        else if (JaegerClip::Mode(TriggerClip) == JaegerClip::Playback::OneShot && TriggerTime >= TriggerLength) bTriggerActive = false;
    }
    BoneSpaceTransforms = ReferenceLocal;
    RebuildPose();
    const FTransform ComponentWorld = GetComponentTransform();
    const float ModelScale = FMath::Max(.001f, float(GetComponentScale().Z));
    const float Speed = WorldVelocity.Size2D();
    const float YawRate = FMath::FindDeltaAngleDegrees(PreviousYaw, GetComponentRotation().Yaw) / FMath::Max(Dt, .001f);
    PreviousYaw = GetComponentRotation().Yaw;
    const float FacingActivity = bHasFacingIntent ? FMath::Clamp(FMath::Abs(
        FMath::FindDeltaAngleDegrees(GetComponentRotation().Yaw, FacingYaw))/25.f, 0.f, 1.f) : 0.f;
    const float WalkSpeed = JaegerDynamics::ModelProfile(ModelIndex).maxSpeed;
    const float RunTarget = bGrounded ? FMath::Clamp((Speed/WalkSpeed-1.05f)/.75f, 0.f, 1.f) : 0.f;
    RunWeight = FMath::FInterpConstantTo(RunWeight, RunTarget, Dt, 2.f);
    const float AimLimit = FMath::Lerp(60.f, 20.f, RunWeight);
    AimYaw = FMath::FInterpConstantTo(AimYaw, FMath::Clamp(RelativeAim.Yaw, -AimLimit, AimLimit), Dt, 35.f);
    AimPitch = FMath::FInterpConstantTo(AimPitch, FMath::Clamp(FRotator::NormalizeAxis(RelativeAim.Pitch), -25.f, 22.f), Dt, 25.f);
    const bool bLocoClips = HasClip(EJaegerClip::Walk) && LocoCycle[0] > 1;
    LocoWeight = bLocoClips ? 1.f : 0.f;
    if (HasClip(EJaegerClip::Idle))
        IdleTime = FMath::Fmod(IdleTime + Dt, GetClipLength(EJaegerClip::Idle));
    if (bLocoClips)
    {
        const bool bRunLoop = HasClip(EJaegerClip::Run) && LocoCycle[1] > 1;
        const float CycleDistance = FMath::Lerp(LocoCycle[0], bRunLoop ? LocoCycle[1] : LocoCycle[0], RunWeight) * ModelScale;
        const float TurnTravel = FMath::Max(FMath::Abs(YawRate)/35.f, FacingActivity) * WalkSpeed * .35f;
        const float PoseSpeed = bGrounded ? FMath::Max(Speed, TurnTravel) : 0.f;
        MotionWeight = FMath::FInterpConstantTo(MotionWeight, PoseSpeed > .1f ? 1.f : 0.f, Dt, 3.f);
        const float PreviousPhase = LocoPhase;
        const float Forward = ComponentWorld.InverseTransformVectorNoScale(WorldVelocity).X;
        if (PoseSpeed > .1f)
            LocoPhase = float(JaegerClip::AdvancePhase(LocoPhase, Forward >= -1.f ? PoseSpeed : -PoseSpeed, CycleDistance, Dt));
        else
        {
            const float SignedPhase = LocoPhase > .5f ? LocoPhase - 1.f : LocoPhase;
            LocoPhase = float(JaegerClip::Wrap01(FMath::FInterpTo(SignedPhase, 0.f, Dt, 6.f)));
        }
        const int32 Loop = RunWeight >= .5f && bRunLoop ? 1 : 0;
        if (PoseSpeed > .1f)
            for (int32 Side = 0; Side < 2; ++Side)
                bFootContact |= Forward >= -1.f
                    ? JaegerClip::Crossed(PreviousPhase, LocoPhase, LocoContact[Loop][Side])
                    : JaegerClip::Crossed(LocoPhase, PreviousPhase, LocoContact[Loop][Side]);
        ApplyLocomotionPose(1.f, 1.f);
    }
    // Aim affects only the chest. Legs/pelvis remain exactly as authored in the imported clips.
    RotateJoint(Joint(TEXT("spine")), FRotator(AimPitch*.65f, AimYaw, 0).Quaternion());
    ApplyClipPose(false);
    ApplyClipPose(true);
    MarkRefreshTransformDirty();
    RefreshBoneTransforms();
    if (bBeginDeployment) EmitWeaponTransform(true);
    const bool bReady=SupportsCombatModes() && CanAttack();
    if (bReady && !bWeaponWasReady) EmitWeaponTransform(true);
    bWeaponWasReady=bReady;
}

FVector UJaegerVisualComponent::GetMuzzleLocation(bool bLeft) const
{
    const FTransform World = GetComponentTransform();
    const FVector Aim = World.TransformVectorNoScale(FRotator(AimPitch, AimYaw, 0).Vector());
    auto Position = [&](int32 Bone) { return World.TransformPosition(PoseComponent[Bone].GetLocation()); };
    if (JaegerWeapons::Ranged(ModelIndex) == JaegerWeapons::Kind::Flame)
    {
        // Titan chest beam leaves the chest plate along the aim direction.
        const int32 Chest = Joint(TEXT("spine"));
        if (PoseComponent.IsValidIndex(Chest)) return Position(Chest) + Aim * 70.f;
    }
    else if (SupportsCombatModes())
    {
        // Atlas pulse cannon fires from the right forearm (a rifle_r bone is used if a rig has one).
        const int32 Rifle = Joint(TEXT("rifle_r"));
        const int32 Hand = Joint(TEXT("hand_r")), Elbow = Joint(TEXT("lowerarm_r"));
        const int32 Mount = PoseComponent.IsValidIndex(Rifle) ? Rifle : Hand;
        if (PoseComponent.IsValidIndex(Mount) && PoseComponent.IsValidIndex(Hand) && PoseComponent.IsValidIndex(Elbow))
        {
            const FVector Forward = (PoseComponent[Hand].GetLocation() - PoseComponent[Elbow].GetLocation()).GetSafeNormal();
            return Position(Mount) + World.TransformVectorNoScale(Forward) * (Mount == Rifle ? 80.f : 45.f);
        }
    }
    const int32 Hand = Joint(bLeft ? TEXT("hand_l") : TEXT("hand_r"));
    if (PoseComponent.IsValidIndex(Hand)) return Position(Hand) + Aim * 36.f;
    return GetComponentLocation() + FVector(0, 0, 330);
}

void UJaegerVisualComponent::GetStrikeSegment(FVector& Start, FVector& End) const
{
    const bool bLeft = Attack.Side == 0;
    Start = GetBoneLocation(bLeft ? TEXT("upperarm_l") : TEXT("upperarm_r"));
    End = GetBoneLocation(bLeft ? TEXT("hand_l") : TEXT("hand_r"));
    // Reach beyond the hand: Ronin sword, Scorpio claws, Titan rocket fist.
    const float Reach = ModelIndex == 3 ? 110.f : ModelIndex == 4 ? 60.f : ModelIndex == 5 ? 80.f : 0.f;
    End += (End-Start).GetSafeNormal()*Reach;
}

void UJaegerVisualComponent::SetMeleeMode(bool bEnabled)
{
    if (!SupportsCombatModes() || bRequestedMeleeMode == bEnabled) return;
    bRequestedMeleeMode = bEnabled;
    bWeaponTransitionPending = true;
    bWeaponWasReady = false;
    Attack = {};
    bMeleeClipActive = false;
    // Requests can reverse before UpdatePose; never retain the previous plasma charge.
    WeaponCycle.Charge = 0;
    bWeaponShot = bMeleeImpact = false;
}

void UJaegerVisualComponent::EmitWeaponTransform(bool bDeploying)
{
    if (!GetWorld() || !SupportsCombatModes()) return;
    const auto Kind=GetWeaponKind();
    const bool bChestBeam = IsRanged() && JaegerWeapons::Ranged(ModelIndex)==JaegerWeapons::Kind::Flame;
    for (int32 Side=0;Side<(IsRanged() ? 1 : 2);++Side)
    {
        // Ranged weapons are single mounts (right arm / rifle / chest); melee uses both forearms.
        const bool bRight = IsRanged() || Side==1;
        const FName Hand = bRight ? TEXT("hand_r") : TEXT("hand_l");
        const FName Elbow = bRight ? TEXT("lowerarm_r") : TEXT("lowerarm_l");
        const FName Bone = bChestBeam ? FName(TEXT("spine")) : Elbow;
        const FVector Position = IsRanged() ? GetMuzzleLocation(false) : GetBoneLocation(Hand);
        const FVector Direction = bChestBeam
            ? GetComponentRotation().RotateVector(FRotator(AimPitch,AimYaw,0).Vector())
            : (GetBoneLocation(Hand)-GetBoneLocation(Elbow)).GetSafeNormal();
        APacificEffect::WeaponTransform(GetWorld(),this,Bone,Position,Direction,Kind,bDeploying);
    }
    // Reuse the existing servo motor sound; never fire the gunshot during transformation.
    if (GetWorld()->IsGameWorld())
        UGameplayStatics::PlaySoundAtLocation(this,LoadObject<USoundBase>(nullptr,TEXT("/Game/Audio/Servo.Servo")),
            GetComponentLocation(),.25f,bDeploying ? 1.3f : .85f);
}

bool UJaegerVisualComponent::CanFireWeapon() const
{
    return IsRanged() && HasRangedWeapon() && CanAttack();
}

bool UJaegerVisualComponent::HasRangedWeapon() const
{
    return SupportsCombatModes();
}

bool UJaegerVisualComponent::CanAttack() const
{
    return ModelIndex >= 0 && !IsSwitchingWeapon() && (!IsRanged() || HasRangedWeapon());
}

JaegerWeapons::Kind UJaegerVisualComponent::GetWeaponKind() const
{
    return bMeleeMode ? JaegerWeapons::Melee(ModelIndex) : JaegerWeapons::Ranged(ModelIndex);
}
