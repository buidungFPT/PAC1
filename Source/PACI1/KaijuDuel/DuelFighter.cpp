#include "DuelFighter.h"
#include "DuelGameMode.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/FloatingPawnMovement.h"
#include "GameFramework/SpringArmComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/World.h"

ADuelFighter::ADuelFighter()
{
    PrimaryActorTick.bCanEverTick = true;
    Capsule = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Collision"));
    Capsule->InitCapsuleSize(90.f, 220.f);
    Capsule->SetCollisionProfileName(TEXT("Pawn"));
    SetRootComponent(Capsule);
    Movement = CreateDefaultSubobject<UFloatingPawnMovement>(TEXT("Movement"));
    Movement->UpdatedComponent = Capsule;
    Movement->MaxSpeed = 650.f;
    Movement->Acceleration = 3000.f;
    Movement->Deceleration = 4000.f;
    Model = CreateDefaultSubobject<USceneComponent>(TEXT("Model"));
    Model->SetupAttachment(Capsule);
    StrikePivot = CreateDefaultSubobject<USceneComponent>(TEXT("StrikePivot"));
    StrikePivot->SetupAttachment(Model);
    auto* Arm = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraArm"));
    Arm->SetupAttachment(Capsule);
    Arm->TargetArmLength = 1700.f;
    Arm->SetUsingAbsoluteRotation(true);
    Arm->SetRelativeRotation(FRotator(-43.f, -35.f, 0.f));
    Arm->TargetOffset = FVector(0.f, 0.f, 100.f);
    Arm->bDoCollisionTest = false;
    Arm->bEnableCameraLag = true;
    Arm->CameraLagSpeed = 6.f;
    auto* Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
    Camera->SetupAttachment(Arm);
    Camera->FieldOfView = 75.f;
    static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeAsset(TEXT("/Engine/BasicShapes/Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereAsset(TEXT("/Engine/BasicShapes/Sphere"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeAsset(TEXT("/Engine/BasicShapes/Cone"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Mat(TEXT("/Game/KaijuPrototype/Materials/M_Prototype"));
    Cube = CubeAsset.Object; Sphere = SphereAsset.Object; Cone = ConeAsset.Object; BaseMaterial = Mat.Object;
}
UPawnMovementComponent* ADuelFighter::GetMovementComponent() const { return Movement; }
void ADuelFighter::BeginPlay()
{
    Super::BeginPlay();
    // The default pawn is the mech; the game mode configures the enemy explicitly.
}
UStaticMeshComponent* ADuelFighter::AddPart(const TCHAR* Name, UStaticMesh* Mesh, FVector Location,
    FVector Scale, FLinearColor Color, USceneComponent* Parent, FRotator Rotation)
{
    auto* Part = NewObject<UStaticMeshComponent>(this, FName(Name));
    Part->SetupAttachment(Parent ? Parent : Model.Get());
    Part->SetStaticMesh(Mesh);
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetRelativeLocation(Location);
    Part->SetRelativeScale3D(Scale);
    Part->SetRelativeRotation(Rotation);
    if (BaseMaterial)
    {
        auto* Mat = UMaterialInstanceDynamic::Create(BaseMaterial, this);
        Mat->SetVectorParameterValue(TEXT("Tint"), Color);
        Part->SetMaterial(0, Mat);
    }
    Part->RegisterComponent();
    return Part;
}
void ADuelFighter::Configure(bool bAsMonster)
{
    if (bConfigured) return;
    bConfigured = true;
    bMonster = bAsMonster;
    Vitals = FDuelVitals(bMonster ? 300.f : 250.f);
    Movement->MaxSpeed = bMonster ? 290.f : 650.f;
    if (bMonster && !GetController())
    {
        auto* Brain = GetWorld()->SpawnActor<ADuelEnemyController>();
        if (Brain) Brain->Possess(this);
    }
    const FLinearColor Armor(.07f, .22f, .32f), Steel(.23f, .34f, .40f), Glow(.15f, 2.f, 2.4f);
    const FLinearColor Hide(.24f, .16f, .10f), Bone(.85f, .62f, .29f);
    if (!bMonster)
    {
        AddPart(TEXT("Chest"), Cube, {0,0,35}, {1.3f,1.65f,1.65f}, Armor);
        AddPart(TEXT("Waist"), Cube, {0,0,-65}, {.85f,1.05f,.5f}, Steel);
        AddPart(TEXT("Head"), Cube, {10,0,160}, {.8f,.85f,.65f}, Steel);
        AddPart(TEXT("Visor"), Cube, {52,0,163}, {.06f,.7f,.18f}, Glow);
        AddPart(TEXT("Reactor"), Sphere, {69,0,45}, {.2f,.65f,.65f}, Glow);
        for (int32 Side : {-1, 1})
        {
            const FString S = Side < 0 ? TEXT("L") : TEXT("R");
            AddPart(*(S+TEXT("Shoulder")), Cube, {0,Side*116.f,90}, {.95f,.65f,.85f}, Steel);
            AddPart(*(S+TEXT("Arm")), Cube, {20,Side*120.f,-15}, {.7f,.65f,1.3f}, Armor, StrikePivot);
            AddPart(*(S+TEXT("Fist")), Cube, {35,Side*120.f,-85}, {.85f,.8f,.65f}, Steel, StrikePivot);
            AddPart(*(S+TEXT("Leg")), Cube, {0,Side*48.f,-135}, {.75f,.75f,1.5f}, Armor);
            AddPart(*(S+TEXT("Foot")), Cube, {25,Side*48.f,-202}, {1.2f,.85f,.35f}, Steel);
        }
    }
    else
    {
        AddPart(TEXT("Body"), Sphere, {-30,0,-5}, {2.4f,2.6f,3.15f}, Hide);
        AddPart(TEXT("Neck"), Sphere, {75,0,90}, {1.9f,1.7f,1.6f}, Hide, StrikePivot);
        AddPart(TEXT("Jaw"), Cube, {145,0,58}, {1.3f,1.2f,.45f}, Bone, StrikePivot);
        AddPart(TEXT("HeadBlade"), Cone, {180,0,135}, {.8f,.45f,2.5f}, Bone, StrikePivot, {90,0,0});
        for (int32 Side : {-1, 1})
        {
            const FString S = Side < 0 ? TEXT("L") : TEXT("R");
            AddPart(*(S+TEXT("Eye")), Sphere, {147,Side*73.f,110}, {.24f,.15f,.19f}, {2.f,.7f,.04f}, StrikePivot);
            AddPart(*(S+TEXT("Arm")), Sphere, {40,Side*138.f,-35}, {1.f,.65f,1.75f}, Hide, StrikePivot);
            AddPart(*(S+TEXT("Claw")), Cone, {70,Side*140.f,-126}, {.7f,.65f,1.2f}, Bone, StrikePivot, {180,0,0});
            AddPart(*(S+TEXT("Leg")), Sphere, {-40,Side*83.f,-145}, {1.2f,1.f,1.45f}, Hide);
        }
        for (int32 Index = 0; Index < 5; ++Index)
            AddPart(*FString::Printf(TEXT("BackPlate%d"), Index), Cone, {-105.f-Index*32.f,0,80.f-Index*52.f},
                {.65f,.35f,.95f}, Bone, nullptr, {-35,0,0});
        AddPart(TEXT("Tail"), Sphere, {-240,0,-130}, {3.f,.5f,.6f}, Hide);
    }
}
bool ADuelFighter::IsDuelActive() const
{
    const auto* Mode = GetWorld()->GetAuthGameMode<ADuelGameMode>();
    return Mode && Mode->GetResult() == EDuelResult::Fighting;
}
void ADuelFighter::TryStrike()
{
    if (!IsDuelActive() || !Opponent || !Vitals.TryAttack(GetWorld()->GetTimeSeconds(), bMonster ? 2.2 : .65)) return;
    const FVector Direction = (Opponent->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
    SetActorRotation(Direction.Rotation());
    StrikeStarted = GetWorld()->GetTimeSeconds();
    StrikeTime = StrikeStarted + (bMonster ? .85 : .22);
}
float ADuelFighter::GetStrikeProgress() const
{
    return IsWindingUp() ? FMath::Clamp(float((GetWorld()->GetTimeSeconds()-StrikeStarted)/(bMonster ? .85 : .22)), 0.f, 1.f) : 0.f;
}
void ADuelFighter::ReceiveStrike(float Amount)
{
    if (!IsDuelActive()) return;
    Vitals.Damage(Amount);
    HitFlash = .25f;
}
void ADuelFighter::ResetFighter(const FVector& Position)
{
    Vitals.Reset(); StrikeTime = -1.; HitFlash = 0.f;
    Movement->StopMovementImmediately();
    ConsumeMovementInputVector();
    SetActorLocation(Position, false, nullptr, ETeleportType::TeleportPhysics);
    Model->SetRelativeLocation(FVector::ZeroVector);
    Model->SetRelativeRotation(FRotator::ZeroRotator);
    StrikePivot->SetRelativeLocation(FVector::ZeroVector);
}
void ADuelFighter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!bConfigured) return;
    HitFlash = FMath::Max(0.f, HitFlash - DeltaSeconds);
    if (!IsDuelActive())
    {
        StrikeTime = -1.; Movement->StopMovementImmediately(); ConsumeMovementInputVector();
        Model->SetRelativeRotation(Vitals.IsAlive() ? FRotator::ZeroRotator : FRotator(0,0,75));
        return;
    }
    if (bMonster && Opponent && !IsWindingUp())
    {
        FVector Direction = Opponent->GetActorLocation() - GetActorLocation();
        const float Distance = Direction.Size2D();
        Direction = Direction.GetSafeNormal2D();
        SetActorRotation(Direction.Rotation());
        if (Distance > 330.f) AddMovementInput(Direction);
        if (Distance <= 410.f) TryStrike();
    }
    if (IsWindingUp() && bMonster) Movement->StopMovementImmediately();
    const float Progress = GetStrikeProgress();
    StrikePivot->SetRelativeLocation(IsWindingUp() ? FVector((bMonster ? -60.f : 90.f)*FMath::Sin(Progress*PI),0,0) : FVector::ZeroVector);
    if (IsWindingUp() && GetWorld()->GetTimeSeconds() >= StrikeTime)
    {
        StrikeTime = -1.;
        if (Opponent)
        {
            FVector Direction = Opponent->GetActorLocation() - GetActorLocation();
            if (CanMeleeHit(Direction.Size2D(), FVector::DotProduct(Direction.GetSafeNormal2D(), GetActorForwardVector()), bMonster ? 430.f : 380.f))
                Opponent->ReceiveStrike(bMonster ? 34.f : 28.f);
        }
    }
    FVector Position = GetActorLocation();
    Position.X = FMath::Clamp(Position.X, -2350.f, 2350.f);
    Position.Y = FMath::Clamp(Position.Y, -2350.f, 2350.f);
    Position.Z = 225.f;
    SetActorLocation(Position);
    const float Bob = GetVelocity().Size2D() > 10.f ? 5.f*FMath::Sin(GetWorld()->GetTimeSeconds()*9.f) : 0.f;
    Model->SetRelativeLocation(FVector(0,0,Bob + HitFlash*35.f));
    Model->SetRelativeRotation(FRotator(0,0,HitFlash*35.f));
}
