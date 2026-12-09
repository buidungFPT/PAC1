#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "ControlModel.h"
#include "PacificCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UStaticMeshComponent;
class UAudioComponent;
class USoundBase;
class UJaegerVisualComponent;

UCLASS()
class PACI1_API APacificCharacter : public ACharacter
{
    GENERATED_BODY()
public:
    APacificCharacter(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;
    void UpdateVisualPose(float DeltaTime);
    void SetDrive(FVector2D Value) { Drive = Value; }
    void SetTrigger(bool Value) { bTrigger = Value; }
    void SetRunning(bool Value) { bRunningRequested = Value; }
    bool IsRunningRequested() const { return bRunningRequested; }
    FHitResult GetAimHit() const;
    FVector GetAimPoint() const;
    float GetHitFeedback() const { return HitFeedback; }
    int32 GetKills() const { return Kills; }
    bool IsRangedAttack() const;
    void ToggleWeaponMode();
    UFUNCTION(BlueprintCallable, Category="Combat") void SetCombatMode(bool bRanged);
    FString GetWeaponModeLabel() const;
    FString GetWeaponStatusLabel() const;
    int32 GetShotsFired() const { return ShotsFired; }
    void CycleJaeger(int32 Direction);
    UFUNCTION(Exec) void SelectJaeger(int32 Index);
    FString GetJaegerName() const;
    UJaegerVisualComponent* GetJaegerVisual() const { return Jaeger; }
#if WITH_DEV_AUTOMATION_TESTS
    void SetVerificationInputLocked(bool Value) { bVerificationInputLocked = Value; }
    bool IsVerificationInputLocked() const { return bVerificationInputLocked; }
    void SetVerificationDrive(FVector2D Value) { bVerificationDrive = true; VerificationDrive = Value; }
    void SetVerificationRun(bool Value) { bVerificationRun = true; VerificationRun = Value; }
    void SetVerificationTrigger(bool Value) { bVerificationTrigger = true; VerificationTrigger = Value; }
#endif
private:
    void Fire();
    void Strike();
    void ApplyRangedHit(AActor* HitActor);
    UPROPERTY() TObjectPtr<USpringArmComponent> CameraArm;
    UPROPERTY() TObjectPtr<UCameraComponent> Camera;
    UPROPERTY() TObjectPtr<UJaegerVisualComponent> Jaeger;
    UPROPERTY() TObjectPtr<UAudioComponent> Servo;
    UPROPERTY() TObjectPtr<USoundBase> StepSound;
    UPROPERTY() TObjectPtr<USoundBase> ShotSound;
    FVector2D Drive = FVector2D::ZeroVector;
#if WITH_DEV_AUTOMATION_TESTS
    FVector2D VerificationDrive = FVector2D::ZeroVector;
    bool bVerificationInputLocked = false;
    bool bVerificationDrive = false;
    bool bVerificationRun = false;
    bool VerificationRun = false;
    bool bVerificationTrigger = false;
    bool VerificationTrigger = false;
#endif
    bool bTrigger = false;
    bool bRunningRequested = false;
    bool bLeftGun = false;
    float LandingResponse = 0;
    float Recoil = 0;
    float HitFeedback = 0;
    int32 Kills = 0;
    int32 ShotsFired = 0;
};
