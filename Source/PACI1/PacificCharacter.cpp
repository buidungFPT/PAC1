#include "PacificCharacter.h"
#include "JaegerMovementComponent.h"
#include "PacificArena.h"
#include "PacificEffects.h"
#include "JaegerVisualComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

APacificCharacter::APacificCharacter(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer.SetDefaultSubobjectClass<UJaegerMovementComponent>(ACharacter::CharacterMovementComponentName))
{
    PrimaryActorTick.bCanEverTick = true;
    GetCapsuleComponent()->InitCapsuleSize(105, 280);
    bUseControllerRotationYaw = false;
    auto* Move = GetCharacterMovement();
    Move->bOrientRotationToMovement = false;
    Move->MaxStepHeight = 65;

    Jaeger = CreateDefaultSubobject<UJaegerVisualComponent>(TEXT("Jaeger"));
    Jaeger->SetupAttachment(RootComponent);

    CameraArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraArm"));
    CameraArm->SetupAttachment(RootComponent);
    CameraArm->TargetArmLength = 1180;
    CameraArm->SocketOffset = FVector(0,140,150);
    CameraArm->bUsePawnControlRotation = true;
    CameraArm->bEnableCameraLag = true;
    CameraArm->CameraLagSpeed = 7;
    CameraArm->ProbeSize = 30;
    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
    Camera->SetupAttachment(CameraArm, USpringArmComponent::SocketName);
    Camera->FieldOfView = 74;
    Servo = CreateDefaultSubobject<UAudioComponent>(TEXT("Servo"));
    Servo->SetupAttachment(RootComponent);
    Servo->bAutoActivate = false;
}
void APacificCharacter::BeginPlay()
{
    Super::BeginPlay();
    int32 InitialModel = 0;
    FParse::Value(FCommandLine::Get(), TEXT("Jaeger="), InitialModel);
    if (!Jaeger->SelectModel(InitialModel)) Jaeger->CycleModel(1);
    CastChecked<UJaegerMovementComponent>(GetCharacterMovement())->ConfigureModel(Jaeger->GetModelIndex());
    StepSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/Step.Step"));
    ShotSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/Shot.Shot"));
    Servo->SetSound(LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/Servo.Servo")));
    Servo->SetVolumeMultiplier(0);
    Servo->Play();
}
FHitResult APacificCharacter::GetAimHit() const
{
    FHitResult Hit;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(MechAim), false, this);
    GetWorld()->LineTraceSingleByChannel(Hit, Camera->GetComponentLocation(),
        Camera->GetComponentLocation() + Camera->GetForwardVector() * 35000, ECC_Visibility, Query);
    return Hit;
}
FVector APacificCharacter::GetAimPoint() const
{
    const FHitResult Hit = GetAimHit();
    return Hit.bBlockingHit ? FVector(Hit.ImpactPoint) : Camera->GetComponentLocation() + Camera->GetForwardVector()*35000;
}
void APacificCharacter::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    if (!Controller) return;
    const FRotator Aim = Controller->GetControlRotation();
    const FRotator Yaw(0, Aim.Yaw, 0);
#if WITH_DEV_AUTOMATION_TESTS
    if (bVerificationDrive) Drive = VerificationDrive;
    if (bVerificationRun) bRunningRequested = VerificationRun;
    if (bVerificationTrigger) bTrigger = VerificationTrigger;
#endif
    const FVector Direction = Yaw.Vector()*Drive.Y + FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y)*Drive.X;
    auto* Dynamics = CastChecked<UJaegerMovementComponent>(GetCharacterMovement());
    Dynamics->SetRunning(bRunningRequested && !Drive.IsNearlyZero());
    FVector MotorDirection = FVector::ZeroVector;
    if (!Drive.IsNearlyZero())
    {
        // Heading is shared by walking and running. Load forward only after
        // the chassis has turned; an opposing request first applies the brakes.
        const float Alignment = FVector::DotProduct(GetActorForwardVector(), Direction.GetSafeNormal());
        const float Thrust = FMath::Clamp((Alignment-.5f)*2.f, 0.f, 1.f);
        MotorDirection = GetActorForwardVector()*FMath::Min(Drive.Size(),1.f)*Thrust;
    }
    AddMovementInput(MotorDirection.GetSafeNormal(), MotorDirection.Size());
    if (!Drive.IsNearlyZero()) Dynamics->SetFacingTarget(Direction.Rotation().Yaw);
    const float RelativeYaw = FRotator::NormalizeAxis(Aim.Yaw - GetActorRotation().Yaw);
    if (Drive.IsNearlyZero() && FMath::Abs(RelativeYaw) > 65.f)
    {
        const FRotator Desired(0, Aim.Yaw - FMath::Sign(RelativeYaw) * 55.f, 0);
        Dynamics->SetFacingTarget(Desired.Yaw);
    }
}
void APacificCharacter::UpdateVisualPose(float DeltaTime)
{
    if (!Controller) return;
    const FRotator Aim = Controller->GetControlRotation();
    const float Speed = GetVelocity().Size2D() / GetCharacterMovement()->MaxWalkSpeed;
    bool bVisualTrigger = bTrigger;
#if WITH_DEV_AUTOMATION_TESTS
    // Controller input can run after Tick but before OnMovementUpdated.
    // Resolve verification intent where the visual actually consumes it.
    if (bVerificationTrigger) bVisualTrigger = VerificationTrigger;
#endif
    Jaeger->UpdatePose(DeltaTime, GetVelocity(), FRotator(Aim.Pitch,
        FRotator::NormalizeAxis(Aim.Yaw - GetActorRotation().Yaw), 0), bVisualTrigger, GetCharacterMovement()->IsMovingOnGround());
    if (Jaeger->HadFootContact())
    {
        UGameplayStatics::PlaySoundAtLocation(this, StepSound, GetActorLocation()-FVector(0,0,260), .7f,
            FMath::FRandRange(.94f,1.06f));
        LandingResponse = FMath::Max(LandingResponse, Speed);
    }
    Servo->SetVolumeMultiplier(Speed*.16f);
    Servo->SetPitchMultiplier(.8f+Speed*.35f);
    const int32 ShotCount = Jaeger->HadWeaponShot() ? 1 : 0;
    for (int32 Index = 0; Index < ShotCount; ++Index) Fire();
    if (Jaeger->HadMeleeImpact()) Strike();
    Recoil = FMath::FInterpTo(Recoil, 0, DeltaTime, 12);
    HitFeedback = FMath::Max(0.f, HitFeedback-DeltaTime);
    LandingResponse = FMath::FInterpTo(LandingResponse, 0.f, DeltaTime, 4.f);
    Camera->SetRelativeLocation(FVector(0, 0,
        -LandingResponse*2.f + Recoil*FMath::Sin(GetWorld()->TimeSeconds*70)));
}
void APacificCharacter::Fire()
{
    if (!Jaeger->CanFireWeapon()) return;
    ++ShotsFired;
    bLeftGun = !bLeftGun;
    const FVector Muzzle = Jaeger->GetMuzzleLocation(bLeftGun);
    const auto WeaponKind = Jaeger->GetWeaponKind();
    // Plasma/beam/missile weapons use dedicated effects; the rifle keeps the generic gunshot.
    const bool bEffectLoadout = WeaponKind != JaegerWeapons::Kind::None && WeaponKind != JaegerWeapons::Kind::Cannon;
    FVector AimPoint = GetAimPoint();
    if (WeaponKind == JaegerWeapons::Kind::Flame)
        AimPoint = Muzzle + (AimPoint-Muzzle).GetClampedToMaxSize(1100.f);
    FHitResult Hit;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(MechShot), false, this);
    // Trace from the body to the barrel as well: a barrel protruding through cover must not fire through it.
    const FVector GunOrigin = GetActorLocation() + FVector(0, 0, 60);
    const bool bCovered = GetWorld()->LineTraceSingleByChannel(Hit, GunOrigin, Muzzle, ECC_Visibility, Query);
    if (!bCovered)
        GetWorld()->LineTraceSingleByChannel(Hit, Muzzle, AimPoint, ECC_Visibility, Query);
    const FVector End = Hit.bBlockingHit ? FVector(Hit.ImpactPoint) : AimPoint;
    const bool bProjectile = bEffectLoadout && (WeaponKind == JaegerWeapons::Kind::Plasma
        || WeaponKind == JaegerWeapons::Kind::Missile);
    if (bEffectLoadout)
    {
        const TWeakObjectPtr<APacificCharacter> WeakThis(this);
        APacificEffect::WeaponShot(GetWorld(), bCovered ? GunOrigin : Muzzle, End,
            Hit.ImpactNormal, Hit.bBlockingHit, WeaponKind, this,
            [WeakThis](AActor* HitActor) { if (WeakThis.IsValid()) WeakThis->ApplyRangedHit(HitActor); });
    }
    else APacificEffect::Shot(GetWorld(), bCovered ? GunOrigin : Muzzle, End, Hit.ImpactNormal, Hit.bBlockingHit);
    if (!bProjectile) ApplyRangedHit(Hit.GetActor());
    // The existing Shot asset is a generic gunshot, unsuitable for energy/thermal weapons.
    if (!bEffectLoadout)
        UGameplayStatics::PlaySoundAtLocation(this, ShotSound, Muzzle, .6f, FMath::FRandRange(.94f,1.06f));
    Recoil = 6;
}

void APacificCharacter::ApplyRangedHit(AActor* HitActor)
{
    if (!IsValid(HitActor)) return;
    auto* Target = Cast<APacificTarget>(HitActor);
    const bool bWasAlive = Target && Target->IsAlive();
    UGameplayStatics::ApplyDamage(HitActor, 24, Controller, this, nullptr);
    if (bWasAlive)
    {
        HitFeedback = .13f;
        if (!Target->IsAlive()) ++Kills;
    }
}

void APacificCharacter::CycleJaeger(int32 Direction)
{
    if (Jaeger->CycleModel(Direction))
        CastChecked<UJaegerMovementComponent>(GetCharacterMovement())->ConfigureModel(Jaeger->GetModelIndex());
}
void APacificCharacter::SelectJaeger(int32 Index)
{
    if (Jaeger->SelectModel(Index))
        CastChecked<UJaegerMovementComponent>(GetCharacterMovement())->ConfigureModel(Jaeger->GetModelIndex());
}
FString APacificCharacter::GetJaegerName() const
{
    return Jaeger->GetModelName();
}

bool APacificCharacter::IsRangedAttack() const { return Jaeger->IsRanged(); }

void APacificCharacter::ToggleWeaponMode()
{
    Jaeger->ToggleWeaponMode();
}

void APacificCharacter::SetCombatMode(bool bRanged)
{
    Jaeger->SetMeleeMode(!bRanged);
}

FString APacificCharacter::GetWeaponModeLabel() const
{
    const bool bMelee = Jaeger->IsMeleeRequested();
    const TCHAR* Name = TEXT("FISTS");
    switch (Jaeger->GetModelIndex())
    {
        case 0: Name=bMelee ? TEXT("FISTS") : TEXT("PULSE CANNON"); break;
        case 2: Name=TEXT("ARC FISTS"); break;
        case 3: Name=TEXT("BLADE"); break;
        case 4: Name=TEXT("CLAWS"); break;
        case 5: Name=bMelee ? TEXT("ROCKET PUNCH") : TEXT("CHEST BEAM"); break;
        case 6: Name=bMelee ? TEXT("FISTS") : TEXT("RIFLE"); break;
        default: break;
    }
    return FString::Printf(TEXT("%s // %s"), bMelee ? TEXT("MELEE") : TEXT("RANGED"), Name);
}

FString APacificCharacter::GetWeaponStatusLabel() const
{
    if (!Jaeger->SupportsCombatModes()) return TEXT("MELEE ONLY");
    if (Jaeger->IsRetractingWeapon())
        return FString::Printf(TEXT("RETRACTING %d%% - ATTACK LOCKED"), FMath::RoundToInt((1-Jaeger->GetWeaponDeployment())*100));
    if (Jaeger->IsSwitchingWeapon())
        return FString::Printf(TEXT("DEPLOYING %d%% - ATTACK LOCKED"), FMath::RoundToInt(Jaeger->GetWeaponDeployment()*100));
    switch (Jaeger->GetWeaponPhase())
    {
        case JaegerWeapons::Phase::Charging: return TEXT("CHARGING");
        case JaegerWeapons::Phase::Firing: return TEXT("FIRING");
        case JaegerWeapons::Phase::Cooldown: return TEXT("COOLDOWN");
        default: return TEXT("READY");
    }
}

void APacificCharacter::Strike()
{
    if (Jaeger->IsRanged() || !Jaeger->CanAttack()) return;
    FVector Start, End;
    Jaeger->GetStrikeSegment(Start, End);
    FHitResult Hit;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(MechStrike), false, this);
    // The first blocking object stops the strike, including walls and cover.
    if (!GetWorld()->SweepSingleByChannel(Hit, Start, End, FQuat::Identity,
        ECC_Visibility, FCollisionShape::MakeSphere(45.f), Query)) return;
    auto* Target = Cast<APacificTarget>(Hit.GetActor());
    const bool bWasAlive = Target && Target->IsAlive();
    if (Hit.GetActor()) UGameplayStatics::ApplyDamage(Hit.GetActor(), 48, Controller, this, nullptr);
    if (bWasAlive)
    {
        HitFeedback = .18f;
        if (!Target->IsAlive()) ++Kills;
    }
    if (Jaeger->GetWeaponKind() != JaegerWeapons::Kind::None)
        APacificEffect::WeaponContact(GetWorld(), Hit.ImpactPoint, Jaeger->GetWeaponKind());
    else UGameplayStatics::PlaySoundAtLocation(this, StepSound, Hit.ImpactPoint, .7f);
    Recoil = 2;
}
