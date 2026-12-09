#include "JaegerMovementComponent.h"
#include "PacificCharacter.h"
#include "JaegerVisualComponent.h"

UJaegerMovementComponent::UJaegerMovementComponent()
{
    MaxAcceleration=1000; // Input normalization only: actual acceleration is F/m below.
    GroundFriction=0;
    BrakingDecelerationWalking=0;
    bOrientRotationToMovement=false;
    Mass=Profile.massKg;
    MaxWalkSpeed=Profile.maxSpeed;
}
void UJaegerMovementComponent::ConfigureModel(int32 Index)
{
    const auto Next=JaegerDynamics::ModelProfile(Index);
    // Selection changes the engineering profile, preserving linear and angular momentum.
    Velocity*=Profile.massKg/Next.massKg;
    YawVelocity*=JaegerDynamics::Inertia(Profile)/JaegerDynamics::Inertia(Next);
    Profile=Next;
    DriveState={};
    Mass=Profile.massKg;
    MaxWalkSpeed=bRunningRequested ? JaegerDynamics::RunningProfile(Profile).maxSpeed : Profile.maxSpeed;
}
void UJaegerMovementComponent::SetRunning(bool bRunning)
{
    if (bRunningRequested && !bRunning) bRunBraking=true;
    if (bRunning) bRunBraking=false;
    bRunningRequested=bRunning;
    MaxWalkSpeed=bRunning ? JaegerDynamics::RunningProfile(Profile).maxSpeed : Profile.maxSpeed;
}
void UJaegerMovementComponent::CalcVelocity(float DeltaTime,float Friction,bool bFluid,float BrakingDeceleration)
{
    if (!IsMovingOnGround() || HasAnimRootMotion() || CurrentRootMotion.HasOverrideVelocity())
    {
        DriveState={};
        Super::CalcVelocity(DeltaTime,Friction,bFluid,BrakingDeceleration);
        return;
    }
    if (DeltaTime<MIN_TICK_TIME) return;
    // Import collision response and external impulses each call, rather than retaining hidden velocity.
    DriveState.vx=Velocity.X;
    DriveState.vy=Velocity.Y;
    const auto MotorProfile=bRunningRequested ? JaegerDynamics::RunningProfile(Profile) : Profile;
    // The chassis carries the motor axis. Character input already meters thrust
    // against its desired heading; project once here to exclude lateral drive.
    const FVector Forward=UpdatedComponent ? UpdatedComponent->GetForwardVector().GetSafeNormal2D() : FVector::ForwardVector;
    const double Throttle=FMath::Clamp(FVector::DotProduct(Acceleration,Forward)/MaxAcceleration,0.0,1.0);
    JaegerDynamics::Advance(MotorProfile,DriveState,Forward.X*Throttle,Forward.Y*Throttle,DeltaTime,bRunBraking);
    if (std::hypot(DriveState.vx,DriveState.vy)<=Profile.maxSpeed+.001) bRunBraking=false;
    Velocity.X=DriveState.vx;
    Velocity.Y=DriveState.vy;
    // PhysWalking retains floor detection, stepping, sweep/slide collision and movement modes.
}
void UJaegerMovementComponent::PhysicsRotation(float DeltaTime)
{
    if (!UpdatedComponent || !bHasFacingTarget) return;
    const FRotator Current=UpdatedComponent->GetComponentRotation();
    float SupportDrive=1.f;
    if (auto* Robot=Cast<APacificCharacter>(CharacterOwner))
    {
        auto* Visual=Robot->GetJaegerVisual();
        // Animation follows heading intent; it no longer locks the motor to procedural contacts.
        Visual->SetFacingIntent(FacingYaw);
        if (IsMovingOnGround()) SupportDrive=Visual->GetTurnDriveScale();
    }
    // Running momentum also limits steering during the run-to-walk coast down.
    const auto SteeringProfile=(bRunningRequested || bRunBraking) && Velocity.Size2D()>Profile.maxSpeed*1.01
        ? JaegerDynamics::RunningProfile(Profile) : JaegerDynamics::SupportedTurningProfile(Profile,Velocity.Size2D());
    const double Yaw=JaegerDynamics::Turn(SteeringProfile,Current.Yaw,FacingYaw,YawVelocity,DeltaTime*SupportDrive);
    MoveUpdatedComponent(FVector::ZeroVector,FRotator(0,Yaw,0),true);
}

void UJaegerMovementComponent::OnMovementUpdated(float DeltaTime, const FVector& OldLocation, const FVector& OldVelocity)
{
    Super::OnMovementUpdated(DeltaTime, OldLocation, OldVelocity);
    if (bJustTeleported) {
        DriveState={};
        YawVelocity=0;
    }
    // Sample animation after the capsule has moved/rotated.
    if (auto* Robot = Cast<APacificCharacter>(CharacterOwner)) Robot->UpdateVisualPose(DeltaTime);
}
