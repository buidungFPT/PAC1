#pragma once
#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "JaegerDynamics.h"
#include "JaegerMovementComponent.generated.h"

UCLASS()
class PACI1_API UJaegerMovementComponent : public UCharacterMovementComponent
{
    GENERATED_BODY()
public:
    UJaegerMovementComponent();
    void ConfigureModel(int32 Index);
    void SetRunning(bool bRunning);
    void SetFacingTarget(float Yaw) { FacingYaw=Yaw; bHasFacingTarget=true; }
    virtual void CalcVelocity(float DeltaTime, float Friction, bool bFluid, float BrakingDeceleration) override;
    virtual void PhysicsRotation(float DeltaTime) override;
    virtual void OnMovementUpdated(float DeltaTime, const FVector& OldLocation, const FVector& OldVelocity) override;
private:
    JaegerDynamics::Profile Profile;
    JaegerDynamics::State DriveState;
    double YawVelocity=0;
    float FacingYaw=0;
    bool bHasFacingTarget=false;
    bool bRunningRequested=false;
    bool bRunBraking=false;
};
