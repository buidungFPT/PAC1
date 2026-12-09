#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
#include "Engine/SkeletalMesh.h"
#include "../JaegerVisualComponent.h"
#include "../JaegerDynamics.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

namespace
{
// Minimal world with one mecha visual component; destroyed with the fixture.
struct FClipFixture
{
    UWorld* World = nullptr;
    AActor* Owner = nullptr;
    UJaegerVisualComponent* Visual = nullptr;
    FClipFixture(const TCHAR* Name)
    {
        World = UWorld::CreateWorld(EWorldType::Game, false, Name, nullptr, true, ERHIFeatureLevel::SM5,
            &UWorld::InitializationValues().AllowAudioPlayback(false).RequiresHitProxies(false)
                .CreatePhysicsScene(false).CreateNavigation(false).CreateAISystem(false)
                .ShouldSimulatePhysics(false).SetTransactional(false));
        if (!World) return;
        GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
        Owner = World->SpawnActor<AActor>();
        Visual = NewObject<UJaegerVisualComponent>(Owner);
        Owner->SetRootComponent(Visual);
        Visual->RegisterComponent();
    }
    ~FClipFixture()
    {
        if (!World) return;
        GEngine->DestroyWorldContext(World);
        World->DestroyWorld(false);
    }
    void Step(int32 Frames, bool bHeld = false)
    {
        for (int32 Frame = 0; Frame < Frames; ++Frame)
            Visual->UpdatePose(1.f/60, FVector::ZeroVector, FRotator::ZeroRotator, bHeld);
    }
    // Switch to melee mode and wait until the weapon (if any) is stowed/deployed.
    void PrepareMelee()
    {
        Visual->SetMeleeMode(true);
        for (int32 Frame = 0; Frame < 200 && (Visual->IsSwitchingWeapon() || Visual->IsRetractingWeapon()); ++Frame) Step(1);
    }
    FVector Bone(const TCHAR* Name) const { return Visual->GetBoneLocation(Name); }
    FQuat Rotation(const TCHAR* Name) const
    {
        return Visual->GetBoneTransform(Visual->GetBoneIndex(Name)).GetRotation();
    }
};
}

// Melee_A/B/C cycle over the clips each mecha actually has, one clip per strike.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FJaegerClipChainTest, "PACI1.Jaegers.ClipChain",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FJaegerClipChainTest::RunTest(const FString& Parameters)
{
    FClipFixture Fixture(TEXT("ClipChainWorld"));
    if (!TestNotNull(TEXT("World"), Fixture.World)) return false;
    auto* Visual = Fixture.Visual;
    for (int32 Model = 0; Model < UJaegerVisualComponent::ModelCount; ++Model)
    {
        const FString Id = UJaegerVisualComponent::ModelId(Model);
        if (!TestTrue(Id + TEXT(" loads"), Visual->SelectModel(Model))) continue;
        TestTrue(Id + TEXT(" has the required Melee_A clip"), Visual->HasClip(EJaegerClip::MeleeA));
        TestTrue(Id + TEXT(" has HitChest"), Visual->HasClip(EJaegerClip::HitChest));
        TestTrue(Id + TEXT(" has HitHead"), Visual->HasClip(EJaegerClip::HitHead));
        TestTrue(Id + TEXT(" has Death"), Visual->HasClip(EJaegerClip::Death));
        unsigned Mask = 0;
        for (int32 Clip = 0; Clip < JaegerClip::MeleeCount; ++Clip)
            if (Visual->HasClip(EJaegerClip(Clip))) Mask |= JaegerClip::Bit(EJaegerClip(Clip));
        if (!Mask) continue;
        Fixture.PrepareMelee();
        JaegerClip::Chain Expected;
        int32 Impacts = 0;
        for (int32 Frame = 0; Frame < 60 * 6; ++Frame)
        {
            Fixture.Step(1, true);
            if (!Visual->HadMeleeImpact()) continue;
            ++Impacts;
            TestTrue(Id + TEXT(" strike is clip driven"), Visual->IsMeleeClipDriven());
            TestEqual(Id + FString::Printf(TEXT(" strike %d follows the chain"), Impacts),
                int32(Visual->GetMeleeClip()), int32(Expected.NextMelee(Mask)));
        }
        TestTrue(Id + TEXT(" lands several strikes"), Impacts >= 4);
    }
    return true;
}

// Each melee clip is stretched onto the 1.0 s attack cycle with its impact at t=.35.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FJaegerClipTimeWarpTest, "PACI1.Jaegers.ClipTimeWarp",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FJaegerClipTimeWarpTest::RunTest(const FString& Parameters)
{
    FClipFixture Fixture(TEXT("ClipWarpWorld"));
    if (!TestNotNull(TEXT("World"), Fixture.World)) return false;
    auto* Visual = Fixture.Visual;
    constexpr float Dt = 1.f/60;
    for (int32 Model = 0; Model < UJaegerVisualComponent::ModelCount; ++Model)
    {
        const FString Id = UJaegerVisualComponent::ModelId(Model);
        if (!TestTrue(Id + TEXT(" loads"), Visual->SelectModel(Model)) || !Visual->HasClip(EJaegerClip::MeleeA)) continue;
        Fixture.PrepareMelee();
        int32 Checked = 0;
        float PeakRatio = 0;
        for (int32 Frame = 0; Frame < 60 * 7; ++Frame)
        {
            Fixture.Step(1, true);
            if (!Visual->IsMeleeClipDriven()) continue;
            const float Length = Visual->GetClipLength(Visual->GetMeleeClip());
            TestTrue(Id + TEXT(" clip time stays inside the clip"), Visual->GetClipTime() >= 0 && Visual->GetClipTime() <= Length + KINDA_SMALL_NUMBER);
            PeakRatio = FMath::Max(PeakRatio, Visual->GetClipTime() / FMath::Max(Length, .01f));
            if (Visual->HadMeleeImpact())
            {
                ++Checked;
                // Impact frame is within one tick after attack t=.35.
                TestTrue(Id + FString::Printf(TEXT(" impact at 35%% of the clip (%.3f of %.3f)"), Visual->GetClipTime(), Length),
                    FMath::Abs(Visual->GetClipTime() - .35f*Length) <= Length*Dt + .002f);
            }
        }
        TestTrue(Id + TEXT(" checks impacts"), Checked >= 3);
        TestTrue(Id + TEXT(" plays through to the end of the clip"), PeakRatio >= .9f);
    }
    return true;
}

// Upper-body reactions preserve imported legs; death is full body and held.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FJaegerClipSamplingTest, "PACI1.Jaegers.ClipSampling",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FJaegerClipSamplingTest::RunTest(const FString& Parameters)
{
    FClipFixture Fixture(TEXT("ClipSamplingWorld"));
    if (!TestNotNull(TEXT("World"), Fixture.World)) return false;
    auto* Visual = Fixture.Visual;
    for (int32 Model = 0; Model < UJaegerVisualComponent::ModelCount; ++Model)
    {
        const FString Id = UJaegerVisualComponent::ModelId(Model);
        if (!TestTrue(Id + TEXT(" loads"), Visual->SelectModel(Model))) continue;
        for (const EJaegerClip Clip : {EJaegerClip::HitChest, EJaegerClip::HitHead, EJaegerClip::MeleeA})
        {
            if (!Visual->HasClip(Clip)) { AddError(Id + TEXT(" is missing ") + ANSI_TO_TCHAR(JaegerClip::Name(Clip))); continue; }
            const FString Label = Id + TEXT(" ") + ANSI_TO_TCHAR(JaegerClip::Name(Clip));
            Fixture.Step(240);
            const FVector HandRest = Fixture.Bone(TEXT("hand_r")), HandRestL = Fixture.Bone(TEXT("hand_l"));
            const FQuat SpineRest = Fixture.Rotation(TEXT("spine"));
            
            TestTrue(Label + TEXT(" starts idle"), !Visual->IsClipPlaying());
            TestTrue(Label + TEXT(" plays"), Visual->PlayClip(Clip));
            TestTrue(Label + TEXT(" is reported"), Visual->IsClipPlaying() && Visual->GetTriggeredClip() == Clip);
            float MaxHand = 0, MaxSpineDegrees = 0, MaxFoot = 0, MaxWeight = 0;
            const int32 Frames = int32(Visual->GetClipLength(Clip)*60) + 12;
            for (int32 Frame = 0; Frame < Frames; ++Frame)
            {
                Fixture.Step(1);
                MaxWeight = FMath::Max(MaxWeight, Visual->GetClipWeight());
                MaxHand = FMath::Max(MaxHand, float(FMath::Max(FVector::Distance(HandRest, Fixture.Bone(TEXT("hand_r"))),
                    FVector::Distance(HandRestL, Fixture.Bone(TEXT("hand_l"))))));
                MaxSpineDegrees = FMath::Max(MaxSpineDegrees,
                    FMath::RadiansToDegrees(float(SpineRest.AngularDistance(Fixture.Rotation(TEXT("spine"))))));
                const auto* IdleAsset = Visual->ClipAssets[int32(EJaegerClip::Idle)].Get();
                for (const auto& Bone : Visual->ClipBones[int32(EJaegerClip::Idle)])
                    if (!Bone.bUpper)
                    {
                        FTransform Expected;
                        IdleAsset->GetBoneTransform(Expected, FSkeletonPoseBoneIndex(Bone.SkeletonBone), Visual->IdleTime, false);
                        MaxFoot = FMath::Max(MaxFoot, float(Expected.GetRotation().AngularDistance(Visual->BoneSpaceTransforms[Bone.MeshBone].GetRotation())));
                    }
            }
            TestTrue(Label + TEXT(" blends in"), MaxWeight > .9f);
            TestTrue(Label + FString::Printf(TEXT(" moves hand or spine (hand %.1fcm, spine %.1fdeg)"), MaxHand, MaxSpineDegrees),
                MaxHand > 2.f || MaxSpineDegrees > 1.f);
            TestTrue(Label + FString::Printf(TEXT(" keeps authored Idle legs (%.5frad)"), MaxFoot), MaxFoot < .001f);
            TestFalse(Label + TEXT(" ends"), Visual->IsClipPlaying());
            Fixture.Step(60);
            float SettledError = 0;
            const auto* IdleAsset = Visual->ClipAssets[int32(EJaegerClip::Idle)].Get();
            for (const auto& Bone : Visual->ClipBones[int32(EJaegerClip::Idle)])
            {
                FTransform Expected;
                IdleAsset->GetBoneTransform(Expected, FSkeletonPoseBoneIndex(Bone.SkeletonBone), Visual->IdleTime, false);
                SettledError = FMath::Max(SettledError, float(Expected.GetRotation().AngularDistance(Visual->BoneSpaceTransforms[Bone.MeshBone].GetRotation())));
            }
            TestTrue(Label + TEXT(" returns to the current frame of the new Idle animation"), SettledError < .001f);
        }
        if (!Visual->HasClip(EJaegerClip::Death)) continue;
        Fixture.Step(60);
        const FVector Pelvis = Fixture.Bone(TEXT("pelvis")), Knee = Fixture.Bone(TEXT("calf_l")), Foot = Fixture.Bone(TEXT("foot_l"));
        TestTrue(Id + TEXT(" death plays"), Visual->PlayClip(EJaegerClip::Death));
        Fixture.Step(int32(Visual->GetClipLength(EJaegerClip::Death)*60) + 30);
        TestTrue(Id + TEXT(" death holds its last frame"), Visual->IsDeathHeld() && Visual->IsClipPlaying());
        TestTrue(Id + TEXT(" death weight is full"), Visual->GetClipWeight() > .99f);
        const float Moved = FMath::Max3(float(FVector::Distance(Pelvis, Fixture.Bone(TEXT("pelvis")))),
            float(FVector::Distance(Knee, Fixture.Bone(TEXT("calf_l")))), float(FVector::Distance(Foot, Fixture.Bone(TEXT("foot_l")))));
        TestTrue(Id + FString::Printf(TEXT(" death drives pelvis and legs (%.1fcm)"), Moved), Moved > 10.f);
        const FVector Held = Fixture.Bone(TEXT("pelvis"));
        int32 DeadImpacts = 0;
        for (int32 Frame = 0; Frame < 120; ++Frame)
        {
            Fixture.Step(1, true);
            DeadImpacts += Visual->HadMeleeImpact();
        }
        TestTrue(Id + TEXT(" held pose does not drift"), Held.Equals(Fixture.Bone(TEXT("pelvis")), .05f));
        TestEqual(Id + TEXT(" dead mecha cannot strike"), DeadImpacts, 0);
        TestFalse(Id + TEXT(" no new clip interrupts death"), Visual->PlayClip(EJaegerClip::HitChest));
        TestFalse(Id + TEXT(" no hit reaction interrupts death"), Visual->PlayHitReaction());
    }
    return true;
}

// Missing assets do not resurrect procedural animation or change clip state.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FJaegerClipFallbackTest, "PACI1.Jaegers.ClipFallback",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FJaegerClipFallbackTest::RunTest(const FString& Parameters)
{
    FClipFixture Fixture(TEXT("ClipFallbackWorld"));
    if (!TestNotNull(TEXT("World"), Fixture.World)) return false;
    auto* Visual = Fixture.Visual;
    if (!TestTrue(TEXT("Ronin loads"), Visual->SelectModel(3))) return false;
    auto Strike = [&](const TCHAR* Label, bool bExpectClip)
    {
        int32 Impacts = 0;
        bool bAnyClip = false;
        for (int32 Frame = 0; Frame < 60*4; ++Frame)
        {
            Fixture.Step(1, true);
            Impacts += Visual->HadMeleeImpact();
            bAnyClip |= Visual->IsMeleeClipDriven();
        }
        TestTrue(FString(Label) + TEXT(" strikes land"), Impacts >= 3);
        TestEqual(FString(Label) + TEXT(" clip driven"), bAnyClip, bExpectClip);
    };
    Strike(TEXT("Imported strike:"), true);
    Visual->SelectModel(3);
    // Drop every asset: all entry points degrade quietly.
    Visual->ClipAssets.Init(nullptr, JaegerClip::ClipCount);
    for (auto& Bones : Visual->ClipBones) Bones.Reset();
    for (int32 Clip = 0; Clip < JaegerClip::ClipCount; ++Clip)
    {
        TestFalse(TEXT("Missing clip reports absent"), Visual->HasClip(EJaegerClip(Clip)));
        TestFalse(TEXT("Missing clip does not play"), Visual->PlayClip(EJaegerClip(Clip)));
        TestEqual(TEXT("Missing clip has no length"), Visual->GetClipLength(EJaegerClip(Clip)), 0.f);
    }
    TestFalse(TEXT("No clip state after failed play"), Visual->IsClipPlaying());
    TestFalse(TEXT("Hit reaction needs an asset"), Visual->PlayHitReaction());
    TestFalse(TEXT("Death is not held without an asset"), Visual->IsDeathHeld());
    Fixture.Step(30, false);
    const FVector HandBefore = Fixture.Bone(TEXT("hand_r"));
    Strike(TEXT("No assets:"), false);
    TestEqual(TEXT("No clip weight without assets"), Visual->GetClipWeight(), 0.f);
    int32 Moved = 0;
    for (int32 Frame = 0; Frame < 90; ++Frame)
    {
        Fixture.Step(1, true);
        Moved += !HandBefore.Equals(Fixture.Bone(TEXT("hand_r")), 5.f);
    }
    TestEqual(TEXT("No procedural strike without assets"), Moved, 0);
    // Rolling back to a real selection reloads whatever exists (state is rebuilt, not stale).
    Visual->SelectModel(3);
    TestFalse(TEXT("Reselect starts without a clip"), Visual->IsClipPlaying());
    return true;
}

// Walk/Run mocap loops own travelling: speed-synced phase (no sole skating), walk->run blend,
// contact events from the clip and unchanged authored leg poses at every speed.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FJaegerLocomotionClipTest, "PACI1.Jaegers.LocomotionClips",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FJaegerLocomotionClipTest::RunTest(const FString& Parameters)
{
    // A physics scene lets the regression check prove terrain cannot alter leg rotations.
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, false, TEXT("LocomotionClipWorld"), nullptr, true, ERHIFeatureLevel::SM5,
        &UWorld::InitializationValues().AllowAudioPlayback(false).RequiresHitProxies(false)
            .CreatePhysicsScene(true).CreateNavigation(false).CreateAISystem(false)
            .ShouldSimulatePhysics(false).SetTransactional(false));
    if (!TestNotNull(TEXT("World"), World)) return false;
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
    AActor* Owner = World->SpawnActor<AActor>();
    UJaegerVisualComponent* Visual = NewObject<UJaegerVisualComponent>(Owner);
    Owner->SetRootComponent(Visual);
    Visual->RegisterComponent();
    constexpr float Dt = 1.f/60;
    auto Foot = [&](int32 Side) { return Visual->GetBoneLocation(Side ? TEXT("foot_r") : TEXT("foot_l")); };
    // Travels at Speed along the owner's forward axis; returns {cycles counted by phase wraps, contacts,
    // 10th-percentile world sole speed of each foot / body speed (a planted sole must come to rest)}.
    struct FRun { int32 Wraps = 0; int32 Contacts = 0; float Rest[2] = {1, 1}; float MaxJump = 0; float PoseError = 0; };
    auto Travel = [&](float Speed, int32 Frames, int32 Measure, bool bFiring = false)
    {
        FRun Result;
        TArray<float> SoleSpeeds[2];
        FVector Last[2] = {Foot(0), Foot(1)};
        float LastPhase = Visual->GetLocomotionPhase();
        for (int32 Frame = 0; Frame < Frames; ++Frame)
        {
            const FVector Velocity = Owner->GetActorForwardVector() * Speed;
            Owner->AddActorWorldOffset(Velocity * Dt);
            Visual->UpdatePose(Dt, Velocity, FRotator::ZeroRotator, bFiring);
            const float Phase = Visual->GetLocomotionPhase();
            const auto* Walk = Visual->ClipAssets[int32(EJaegerClip::Walk)].Get();
            const auto* Run = Visual->ClipAssets[int32(EJaegerClip::Run)].Get();
            for (const auto& Bone : Visual->ClipBones[int32(EJaegerClip::Walk)])
                if (!Bone.bUpper)
                {
                    FTransform A, B;
                    Walk->GetBoneTransform(A, FSkeletonPoseBoneIndex(Bone.SkeletonBone), Phase*Walk->GetPlayLength(), false);
                    Run->GetBoneTransform(B, FSkeletonPoseBoneIndex(Bone.SkeletonBone), Phase*Run->GetPlayLength(), false);
                    FQuat Expected = FQuat::Slerp(A.GetRotation(), B.GetRotation(), Visual->RunWeight).GetNormalized();
                    FTransform Idle;
                    const auto* IdleAsset = Visual->ClipAssets[int32(EJaegerClip::Idle)].Get();
                    IdleAsset->GetBoneTransform(Idle, FSkeletonPoseBoneIndex(Bone.SkeletonBone), Visual->IdleTime, false);
                    Expected = FQuat::Slerp(Idle.GetRotation(), Expected, Visual->MotionWeight).GetNormalized();
                    Result.PoseError = FMath::Max(Result.PoseError, float(Expected.AngularDistance(Visual->BoneSpaceTransforms[Bone.MeshBone].GetRotation())));
                }

            for (int32 Side = 0; Side < 2; ++Side)
            {
                const FVector Now = Foot(Side);
                if (Frame >= Frames - Measure)
                {
                    SoleSpeeds[Side].Add(FVector::Dist2D(Now, Last[Side]) / Dt);
                    Result.MaxJump = FMath::Max(Result.MaxJump, float(FVector::Dist(Now, Last[Side])));
                }
                Last[Side] = Now;
            }
            if (Frame >= Frames - Measure)
            {
                Result.Wraps += Phase < LastPhase ? 1 : 0;
                Result.Contacts += Visual->HadFootContact() ? 1 : 0;
            }
            LastPhase = Phase;
        }
        for (int32 Side = 0; Side < 2; ++Side)
            if (SoleSpeeds[Side].Num() && Speed > 0)
            {
                SoleSpeeds[Side].Sort();
                Result.Rest[Side] = SoleSpeeds[Side][SoleSpeeds[Side].Num() / 10] / Speed;
            }
        TestTrue(TEXT("Finished legs match authored animation throughout travel"), Result.PoseError < .001f);
        return Result;
    };
    for (int32 Model = 0; Model < UJaegerVisualComponent::ModelCount; ++Model)
    {
        const FString Id = UJaegerVisualComponent::ModelId(Model);
        Owner->SetActorRotation(FRotator(0, 30, 0));   // travel off the world axes
        if (!TestTrue(Id + TEXT(" loads"), Visual->SelectModel(Model))) continue;
        TestTrue(Id + TEXT(" has Walk"), Visual->HasClip(EJaegerClip::Walk));
        TestTrue(Id + TEXT(" has Run"), Visual->HasClip(EJaegerClip::Run));
        const float WalkCycle = Visual->GetLocomotionCycle(EJaegerClip::Walk), RunCycle = Visual->GetLocomotionCycle(EJaegerClip::Run);
        UE_LOG(LogTemp, Display, TEXT("LOCO_CLIP %s walkCycle=%.1f runCycle=%.1f"), *Id, WalkCycle, RunCycle);
        TestTrue(Id + TEXT(" walk loop covers ground"), WalkCycle > 80.f && WalkCycle < 1200.f);
        TestTrue(Id + TEXT(" run loop covers ground"), RunCycle > 80.f && RunCycle < 3000.f);
        TestFalse(Id + TEXT(" loops are not one-shot triggers"), Visual->PlayClip(EJaegerClip::Walk) || Visual->PlayClip(EJaegerClip::Run));
        // The imported stance remains authoritative at rest and through slow starts.
        Travel(0, 90, 0);
        TestEqual(Id + TEXT(" imported stance at rest"), Visual->GetLocomotionWeight(), 1.f);
        Travel(4.f, 60, 0);
        TestEqual(Id + TEXT(" slow start never uses the old gait"), Visual->GetLocomotionWeight(), 1.f);
        if (!Visual->IsRanged())
        {
            const UAnimSequence* WalkAsset = Visual->ClipAssets[int32(EJaegerClip::Walk)];
            for (const auto& Bone : Visual->ClipBones[int32(EJaegerClip::Walk)])
                if (Bone.MeshBone == Visual->Joint(TEXT("spine")))
                {
                    FTransform Expected;
                    WalkAsset->GetBoneTransform(Expected, FSkeletonPoseBoneIndex(Bone.SkeletonBone),
                        Visual->GetLocomotionPhase() * WalkAsset->GetPlayLength(), false);
                    TestTrue(Id + TEXT(" slow torso matches imported animation without procedural rotation"),
                        Visual->BoneSpaceTransforms[Bone.MeshBone].GetRotation().Equals(Expected.GetRotation(), .001f));
                }
        }
        // Regression: the finished leg rotations must be the imported sample,
        // even at rest/low speed; an IK/stride pass must not rewrite them.
        const UAnimSequence* LegWalk = Visual->ClipAssets[int32(EJaegerClip::Walk)];
        float LegError = 0;
        for (const auto& Bone : Visual->ClipBones[int32(EJaegerClip::Walk)])
            if (!Bone.bUpper)
            {
                FTransform Expected;
                LegWalk->GetBoneTransform(Expected, FSkeletonPoseBoneIndex(Bone.SkeletonBone),
                    Visual->GetLocomotionPhase() * LegWalk->GetPlayLength(), false);
                LegError = FMath::Max(LegError, float(Visual->BoneSpaceTransforms[Bone.MeshBone].GetRotation().AngularDistance(Expected.GetRotation())));
            }
        TestTrue(Id + FString::Printf(TEXT(" finished legs match imported sample (error %.3f degrees)"), FMath::RadiansToDegrees(LegError)), LegError < .001f);
        const float TurnPhase = Visual->GetLocomotionPhase();
        for (int32 Frame = 0; Frame < 60; ++Frame)
        {
            Owner->AddActorWorldRotation(FRotator(0, .3f, 0));
            Visual->UpdatePose(Dt, FVector::ZeroVector, FRotator::ZeroRotator, false);
        }
        TestEqual(Id + TEXT(" turn uses imported gait"), Visual->GetLocomotionWeight(), 1.f);
        TestTrue(Id + TEXT(" turn advances imported steps"), FMath::Abs(Visual->GetLocomotionPhase() - TurnPhase) > .01f);

        // Loop cycles per second follow travel directly; there is no minimum cadence/stride warp.
        auto CyclesPerSecond = [&](EJaegerClip Clip, float Speed)
        {
            const float Cycle = Visual->GetLocomotionCycle(Clip);
            return Speed / Cycle;
        };
        const float WalkSpeed = float(JaegerDynamics::ModelProfile(Model).maxSpeed);
        const FRun Walk = Travel(WalkSpeed, 360, 240);
        const float WalkCycles = 240 * Dt * CyclesPerSecond(EJaegerClip::Walk, WalkSpeed);
        UE_LOG(LogTemp, Display, TEXT("LOCO_WALK %s weight=%.2f run=%.2f stride=%.2f wraps=%d expect=%.2f contacts=%d rest=%.3f/%.3f jump=%.1f"), *Id,
            Visual->GetLocomotionWeight(), Visual->RunWeight, 1.f, Walk.Wraps, WalkCycles, Walk.Contacts, Walk.Rest[0], Walk.Rest[1], Walk.MaxJump);
        TestTrue(Id + TEXT(" walking is clip driven"), Visual->GetLocomotionWeight() > .97f);
        TestTrue(Id + TEXT(" walk plays the Walk loop"), Visual->RunWeight < .05f);
        TestTrue(Id + TEXT(" phase follows ground travel"), FMath::Abs(Walk.Wraps - WalkCycles) <= 1.01f);
        TestTrue(Id + TEXT(" two clip foot contacts per walk cycle"), FMath::Abs(Walk.Contacts - 2 * WalkCycles) <= 2.01f);
        for (int32 Side = 0; Side < 2; ++Side)
            TestTrue(Id + FString::Printf(TEXT(" walking sole comes to rest side=%d (%.3f)"), Side, Walk.Rest[Side]), Walk.Rest[Side] < .2f);
        TestTrue(Id + TEXT(" no walking foot teleport"), Walk.MaxJump < 15.f);

        const float RunSpeed = WalkSpeed * 2.2f;
        // Use complete cycles: a fractional window can under-sample one foot's stance
        // (Ronin's old 1.58-cycle window contained only one right-foot contact).
        const float RunHz = CyclesPerSecond(EJaegerClip::Run, RunSpeed);
        const int32 RunFrames = FMath::CeilToInt(3.f / (Dt * RunHz));
        const FRun Run = Travel(RunSpeed, 180 + RunFrames, RunFrames);
        const float RunCycles = RunFrames * Dt * RunHz;
        UE_LOG(LogTemp, Display, TEXT("LOCO_RUN %s weight=%.2f run=%.2f stride=%.2f wraps=%d expect=%.2f contacts=%d rest=%.3f/%.3f jump=%.1f"), *Id,
            Visual->GetLocomotionWeight(), Visual->RunWeight, 1.f, Run.Wraps, RunCycles, Run.Contacts, Run.Rest[0], Run.Rest[1], Run.MaxJump);
        TestTrue(Id + TEXT(" run plays the Run loop"), Visual->RunWeight > .95f);
        TestTrue(Id + TEXT(" run phase follows ground travel"), FMath::Abs(Run.Wraps - RunCycles) <= 1.01f);
        for (int32 Side = 0; Side < 2; ++Side)
            TestTrue(Id + FString::Printf(TEXT(" running sole comes to rest side=%d (%.3f)"), Side, Run.Rest[Side]), Run.Rest[Side] < .25f);

        // Firing keeps the authored leg pose.
        if (Visual->IsRanged())
        {
            Travel(WalkSpeed, 150, 0, true);
            TestTrue(Id + TEXT(" firing preserves imported animation"), Visual->HasClip(EJaegerClip::Walk));
            TestTrue(Id + TEXT(" firing keeps walking legs on the loop"), Visual->GetLocomotionWeight() > .97f);
        }
        // Stopping settles the imported stance without falling back to old stepping.
        Travel(0, 240, 0);
        TestEqual(Id + TEXT(" imported stance after stopping"), Visual->GetLocomotionWeight(), 1.f);
    }

    // Terrain cannot rewrite clip rotations. It is the capsule motor's job to
    // follow the floor; no post-animation leg solver remains.
    Owner->SetActorRotation(FRotator::ZeroRotator);
    Visual->SelectModel(0);
    UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (TestNotNull(TEXT("Engine cube"), Cube))
    {
        const FVector Location = Owner->GetActorLocation();
        AStaticMeshActor* Ground = World->SpawnActor<AStaticMeshActor>(Location - FVector(0,0,25), FRotator::ZeroRotator);
        Ground->GetStaticMeshComponent()->SetStaticMesh(Cube);
        Ground->SetActorScale3D(FVector(200, 200, 1));
        Ground->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
        Travel(float(JaegerDynamics::ModelProfile(0).maxSpeed), 240, 120);
    }
    GEngine->DestroyWorldContext(World);
    World->DestroyWorld(false);
    return true;
}
// Epic locomotion is retargeted offline; the runtime must sample the target skeleton,
// while preserving the original attack clips and a seamless in-place loop.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FJaegerGASPTest, "PACI1.Jaegers.GameAnimationSample",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FJaegerGASPTest::RunTest(const FString& Parameters)
{
    FClipFixture Fixture(TEXT("GASPWorld"));
    if (!TestNotNull(TEXT("World"), Fixture.World)) return false;
    auto* Visual = Fixture.Visual;
    for (int32 Model = 0; Model < UJaegerVisualComponent::ModelCount; ++Model)
    {
        const FString Id = UJaegerVisualComponent::ModelId(Model);
        if (!TestTrue(Id + TEXT(" loads"), Visual->SelectModel(Model))) continue;
        TestNotNull(Id + TEXT(" has a dedicated new Idle clip"), LoadObject<UAnimSequence>(nullptr,
            *FString::Printf(TEXT("/Game/Mechs/%s/GASP/A_%s_Idle.A_%s_Idle"), *Id, *Id, *Id)));
        for (EJaegerClip Clip : {EJaegerClip::Idle, EJaegerClip::Walk, EJaegerClip::Run})
        {
            auto* Sequence = Visual->ClipAssets[int32(Clip)].Get();
            if (!TestNotNull(Id + TEXT(" locomotion"), Sequence)) continue;
            const FString Expected = FString::Printf(TEXT("/Game/Mechs/%s/GASP/A_%s_%s"),
                *Id, *Id, ANSI_TO_TCHAR(JaegerClip::Name(Clip)));
            TestEqual(Id + TEXT(" uses Epic locomotion"), Sequence->GetOutermost()->GetName(), Expected);
            TestTrue(Id + TEXT(" matches target skeleton"), Sequence->GetSkeleton() == Visual->GetSkinnedAsset()->GetSkeleton());
            const FReferenceSkeleton& Ref = Sequence->GetSkeleton()->GetReferenceSkeleton();
            for (const TCHAR* Bone : {TEXT("pelvis"), TEXT("thigh_l"), TEXT("foot_r")})
            {
                FTransform First, Last;
                const FSkeletonPoseBoneIndex Index(Ref.FindBoneIndex(Bone));
                Sequence->GetBoneTransform(First, Index, 0., false);
                Sequence->GetBoneTransform(Last, Index, Sequence->GetPlayLength(), false);
                TestTrue(Id + TEXT(" loop seam ") + Bone, First.Equals(Last, .01f));
            }
        }
        TestTrue(Id + TEXT(" preserves original melee"),
            Visual->ClipAssets[int32(EJaegerClip::MeleeA)]->GetOutermost()->GetName().Contains(TEXT("/Anims/")));
    }
    return true;
}
#endif
