#pragma once

#include "CoreMinimal.h"
#include "Components/PoseableMeshComponent.h"
#include "JaegerAttack.h"
#include "JaegerClip.h"
#include "JaegerWeapons.h"
#include "JaegerVisualComponent.generated.h"

class UAnimSequence;
using EJaegerClip = JaegerClip::Id;

/** Imported Walk/Run and combat clips drive the six mecha rigs without procedural leg correction. */
UCLASS(ClassGroup=Rendering)
class PACI1_API UJaegerVisualComponent : public UPoseableMeshComponent
{
    GENERATED_BODY()
public:
    UJaegerVisualComponent();
    bool SelectModel(int32 Index);
    bool CycleModel(int32 Direction);
    void UpdatePose(float DeltaTime, FVector WorldVelocity, FRotator RelativeAim, bool bFiring, bool bGrounded = true);
    void SetFacingIntent(float WorldYaw);
    float GetTurnDriveScale() const;
    FVector GetMuzzleLocation(bool bLeft) const;
    bool IsRanged() const { return SupportsCombatModes() && !bMeleeMode; }
    bool SupportsCombatModes() const { return JaegerWeapons::SupportsCombatModes(ModelIndex); }
    bool HasRangedWeapon() const;
    bool CanAttack() const;
    void SetMeleeMode(bool bEnabled);
    void ToggleWeaponMode() { SetMeleeMode(!bRequestedMeleeMode); }
    bool IsRetractingWeapon() const { return bRequestedMeleeMode != bMeleeMode; }
    bool IsSwitchingWeapon() const { return SupportsCombatModes() && (IsRetractingWeapon() || WeaponCycle.Deployment < 1); }
    float GetWeaponDeployment() const { return float(WeaponCycle.Deployment); }
    bool IsMeleeRequested() const { return bRequestedMeleeMode; }
    bool CanFireWeapon() const;
    bool HadWeaponShot() const { return bWeaponShot; }
    JaegerWeapons::Kind GetWeaponKind() const;
    JaegerWeapons::Phase GetWeaponPhase() const { return WeaponCycle.State; }
    bool HadMeleeImpact() const { return bMeleeImpact; }
    void GetStrikeSegment(FVector& Start, FVector& End) const;
    FString GetModelName() const;
    int32 GetModelIndex() const { return ModelIndex; }
    bool HasLocomotionRig() const;
    bool HadFootContact() const { return bFootContact; }
    /** Mocap clips (GASP Walk/Run; combat clips from /Game/Mechs/<Id>/Anims);
     *  missing assets retain the reference pose. */
    bool HasClip(EJaegerClip Clip) const;
    /** Plays an imported clip over the locomotion pose; false (and no state change) if its asset is missing. */
    bool PlayClip(EJaegerClip Clip);
    /** Alternates HitChest/HitHead; ignored while a death clip is held or a hit just started. */
    bool PlayHitReaction();
    void StopClip();
    bool IsClipPlaying() const { return bTriggerActive || bMeleeClipActive; }
    EJaegerClip GetTriggeredClip() const { return bTriggerActive ? TriggerClip : MeleeClip; }
    bool IsDeathHeld() const { return bTriggerActive && TriggerClip == EJaegerClip::Death && TriggerTime >= TriggerLength; }
    bool IsMeleeClipDriven() const { return bMeleeClipActive; }
    EJaegerClip GetMeleeClip() const { return MeleeClip; }
    /** Sampled time (s) and blend weight of the clip applied by the last UpdatePose (0 when none). */
    float GetClipTime() const { return ClipTime; }
    float GetClipLength(EJaegerClip Clip) const;
    float GetClipWeight() const { return ClipWeight; }
    /** Weight of imported locomotion (1 includes rest/turns; 0 = missing asset) and shared normalized phase. */
    float GetLocomotionWeight() const { return LocoWeight; }
    float GetLocomotionPhase() const { return LocoPhase; }
    /** Ground distance (cm, model scale) one cycle of the Walk or Run loop covers at its natural rate; 0 when missing. */
    float GetLocomotionCycle(EJaegerClip Clip) const;
    static constexpr int32 ModelCount = 6;
    static const TCHAR* ModelId(int32 Index);
private:
    friend class FJaegerAssetTest;
    friend class FJaegerClipFallbackTest;
    friend class FJaegerLocomotionClipTest;
    friend class FJaegerGASPTest;
    friend class FJaegerClipSamplingTest;
    void RebuildPose();
    void LoadClips();
    bool ResolveClip(EJaegerClip& Clip, float& Time, float& Weight) const;
    void ApplyClipPose(bool bAfterLegs);
    void MeasureLocomotionClip(int32 Clip);
    void ApplyLocomotionPose(float LowerWeight, float UpperWeight);
    unsigned MeleeClipMask() const;
    struct FClipBone { int32 MeshBone; int32 SkeletonBone; bool bTranslate; bool bUpper; };
    UPROPERTY(Transient) TArray<TObjectPtr<UAnimSequence>> ClipAssets;
    TArray<FClipBone> ClipBones[JaegerClip::ClipCount];
    JaegerClip::Chain ClipChain;
    EJaegerClip TriggerClip = EJaegerClip::HitChest;
    EJaegerClip MeleeClip = EJaegerClip::MeleeA;
    bool bTriggerActive = false;
    bool bMeleeClipActive = false;
    float TriggerTime = 0;
    float TriggerLength = 0;
    float ClipTime = 0;
    float ClipWeight = 0;
    // Measured cycle distances and contact phases; timing follows travel without warping the pose.
    float LocoCycle[2] = {};
    float LocoContact[2][2] = {{-1, -1}, {-1, -1}};
    float LocoWeight = 0;
    float LocoPhase = 0;
    float IdleTime = 0;
    float MotionWeight = 0;
    void EmitWeaponTransform(bool bDeploying);
    JaegerWeapons::Cycle WeaponCycle;
    bool bMeleeMode = false;
    bool bRequestedMeleeMode = false;
    bool bWeaponShot = false;
    bool bWeaponTransitionPending = false;
    bool bWeaponWasReady = false;
    void RotateJoint(int32 Bone, const FQuat& ComponentDelta);
    int32 Joint(const TCHAR* Name) const;
    TArray<FTransform> ReferenceLocal;
    TArray<FTransform> ReferenceComponent;
    TArray<FTransform> PoseComponent;
    TArray<int32> Parents;
    bool bFootContact = false;
    float FacingYaw = 0;
    bool bHasFacingIntent = false;
    JaegerAttack::Cycle Attack;
    bool bMeleeImpact = false;
    float RunWeight = 0;
    float AimYaw = 0;
    float AimPitch = 0;
    float PreviousYaw = 0;
    int32 ModelIndex = INDEX_NONE;
};
