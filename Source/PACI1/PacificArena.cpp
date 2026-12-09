#include "PacificArena.h"
#include "KaijuVisual.h"
#include "PacificCharacter.h"
#include "PacificController.h"
#include "PacificEffects.h"
#include "PacificHUD.h"
#include "PacificVisuals.h"
#include "Components/BoxComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"

APacificTarget::APacificTarget()
{
    auto* Body = CreateDefaultSubobject<UBoxComponent>(TEXT("TargetCollision"));
    RootComponent = Body;
    Body->InitBoxExtent(FVector(115, 175, 260));
    Body->SetCollisionProfileName(TEXT("BlockAll"));
    Body->SetCanEverAffectNavigation(false);
    MechPart(this, TEXT("TargetBody"), Body, FVector(0, 0, 30), FVector(1.8, 2.5, 2.1), TEXT("M_Blue"));
    MechPart(this, TEXT("TargetChest"), Body, FVector(-99, 0, 30), FVector(.2, 1.85, 1.2), TEXT("M_Dark"));
    MechPart(this, TEXT("TargetCore"), Body, FVector(-113, 0, 30), FVector(.2, .65, .65), TEXT("M_Amber"), TEXT("Sphere"));
    MechPart(this, TEXT("TargetHead"), Body, FVector(0, 0, 179), FVector(.85, 1, .7), TEXT("M_Dark"));
    MechPart(this, TEXT("TargetVisor"), Body, FVector(-46, 0, 182), FVector(.1, .82, .19), TEXT("M_Amber"));
    for (int32 Side = 0; Side < 2; ++Side)
    {
        const float Y = Side ? 155.f : -155.f;
        MechPart(this, Side ? TEXT("TargetRightArm") : TEXT("TargetLeftArm"), Body,
            FVector(0, Y, 4), FVector(.8, .6, 1.6), TEXT("M_Dark"));
        MechPart(this, Side ? TEXT("TargetRightLeg") : TEXT("TargetLeftLeg"), Body,
            FVector(0, Y * .5f, -147), FVector(.9, .8, 1.45), TEXT("M_Blue"));
        MechPart(this, Side ? TEXT("TargetRightFoot") : TEXT("TargetLeftFoot"), Body,
            FVector(-20, Y * .5f, -236), FVector(1.4, .95, .4), TEXT("M_Dark"));
    }
}

void APacificTarget::BeginPlay()
{
    Super::BeginPlay();
    AttachKaijuVisual(this, TEXT("Spearback"), 520.f, -260.f, 180.f);
    ImpactSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/Impact.Impact"));
    ExplosionSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/Explosion.Explosion"));
}

float APacificTarget::TakeDamage(float Amount, const FDamageEvent& Event, AController* Instigator, AActor* Causer)
{
    if (!IsAlive() || Amount <= 0 || !FMath::IsFinite(Amount)) return 0;
    const float Applied = FMath::Min(Health, Amount);
    Health -= Applied;
    Super::TakeDamage(Applied, Event, Instigator, Causer);
    if (IsAlive())
    {
        UGameplayStatics::PlaySoundAtLocation(this, ImpactSound, GetActorLocation(), .65f);
    }
    else
    {
        APacificEffect::Explosion(GetWorld(), GetActorLocation());
        UGameplayStatics::PlaySoundAtLocation(this, ExplosionSound, GetActorLocation(), .8f);
        SetActorHiddenInGame(true);
        SetActorEnableCollision(false);
        GetWorldTimerManager().SetTimer(RespawnTimer, this, &APacificTarget::Respawn, 5.f, false);
    }
    return Applied;
}

void APacificTarget::Respawn()
{
    Health = 240.f;
    SetActorHiddenInGame(false);
    SetActorEnableCollision(true);
}

void APacificTarget::EndPlay(const EEndPlayReason::Type Reason)
{
    GetWorldTimerManager().ClearTimer(RespawnTimer);
    Super::EndPlay(Reason);
}

APacificGameMode::APacificGameMode()
{
    DefaultPawnClass = APacificCharacter::StaticClass();
    PlayerControllerClass = APacificController::StaticClass();
    HUDClass = APacificHUD::StaticClass();
}

void APacificGameMode::BeginPlay()
{
    Super::BeginPlay();
    UWorld* World = GetWorld();
    auto AddBlock = [World](const FVector& Position, const FVector& Size, const TCHAR* Material)
    {
        auto* Actor = World->SpawnActor<AStaticMeshActor>(Position, FRotator::ZeroRotator);
        if (!Actor) return;
        auto* Mesh = Actor->GetStaticMeshComponent();
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
        Mesh->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr,
            *FString::Printf(TEXT("/Game/Materials/%s.%s"), Material, Material)));
        Mesh->SetWorldScale3D(Size);
        Mesh->SetCollisionProfileName(TEXT("BlockAll"));
    };

    AddBlock(FVector(2500, 0, -100), FVector(140, 110, 2), TEXT("M_CityRoad"));
    AddBlock(FVector(2500, -5500, 500), FVector(140, 2, 12), TEXT("M_Blue"));
    AddBlock(FVector(2500, 5500, 500), FVector(140, 2, 12), TEXT("M_Blue"));
    AddBlock(FVector(-4500, 0, 500), FVector(2, 110, 12), TEXT("M_Blue"));
    AddBlock(FVector(9500, 0, 500), FVector(2, 110, 12), TEXT("M_Blue"));
    // Thin lane markings give the player a useful scale reference while moving.
    for (int32 Lane = -2; Lane <= 2; ++Lane)
        AddBlock(FVector(2500, Lane * 1800, 2), FVector(130, .08, .02), TEXT("M_Amber"));
    for (int32 Row = 0; Row < 4; ++Row)
        AddBlock(FVector(Row * 2200, 0, 3), FVector(.08, 100, .02), TEXT("M_Amber"));

    // Decorative facade pieces are batched by material and never alter cover
    // collision. The original four building envelopes remain the same.
    auto* District = World->SpawnActor<AActor>();
    auto* DistrictRoot = NewObject<USceneComponent>(District);
    District->SetRootComponent(DistrictRoot);
    DistrictRoot->RegisterComponent();
    TMap<FName,UInstancedStaticMeshComponent*> FacadeBatches;
    auto Detail = [&](FVector Position,FVector Size,const TCHAR* Material)
    {
        UInstancedStaticMeshComponent*& Batch = FacadeBatches.FindOrAdd(FName(Material));
        if (!Batch)
        {
            Batch = NewObject<UInstancedStaticMeshComponent>(District);
            Batch->SetupAttachment(DistrictRoot);
            Batch->SetMobility(EComponentMobility::Movable);
            Batch->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
            Batch->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,
                *FString::Printf(TEXT("/Game/Materials/%s.%s"),Material,Material)));
            Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Batch->SetCanEverAffectNavigation(false);
            Batch->SetCastShadow(false);
            Batch->RegisterComponent();
        }
        Batch->AddInstance(FTransform(FQuat::Identity,Position,Size/100.f),true);
    };
    auto Building = [&](FVector Centre,FVector Size,const TCHAR* Facade)
    {
        AddBlock(Centre,Size/100.f,Facade);
        const float Bottom = Centre.Z-Size.Z*.5f;
        Detail(FVector(Centre.X,Centre.Y,Bottom+Size.Z+14),FVector(Size.X+35,Size.Y+35,28),TEXT("M_CityIvory"));
        Detail(FVector(Centre.X,Centre.Y,Bottom+Size.Z+55),FVector(Size.X*.45f,Size.Y*.55f,65),TEXT("M_CityTeal"));
        for (int32 Floor=0; Floor<int32(Size.Z/170); ++Floor)
        {
            const float Z = Bottom+115+Floor*170;
            // Windows on all four elevations remain readable while circling.
            for (int32 Face=0;Face<4;++Face)
            {
                const bool AlongX=Face<2;
                const float Width=AlongX?Size.Y:Size.X;
                for (int32 Column=0;Column<int32(Width/155);++Column)
                {
                    const float Offset=-Width*.5f+95+Column*155;
                    const float Sign=Face%2?1.f:-1.f;
                    const FVector Position = Centre+FVector(AlongX?Sign*(Size.X*.5f+3):Offset,
                        AlongX?Offset:Sign*(Size.Y*.5f+3),Z-Centre.Z);
                    const FVector PaneSize=AlongX?FVector(6,78,90):FVector(78,6,90);
                    Detail(Position,PaneSize,(Column+Floor+Face)%3?TEXT("M_CityGlass"):TEXT("M_CityWindowWarm"));
                }
            }
            Detail(FVector(Centre.X,Centre.Y,Bottom+Floor*170+30),
                FVector(Size.X+12,Size.Y+12,12),TEXT("M_CityIvory"));
        }
        // Shop canopy and a coloured entrance break up the ground-floor mass.
        Detail(FVector(Centre.X-Size.X*.5f-35,Centre.Y,Bottom+125),
            FVector(95,Size.Y*.7f,22),TEXT("M_CityTerracotta"));
        Detail(FVector(Centre.X-Size.X*.5f-5,Centre.Y,Bottom+50),
            FVector(12,95,100),TEXT("M_CityWindowCool"));
    };
    Building(FVector(1800,-1700,270),FVector(800,500,540),TEXT("M_CityTeal"));
    Building(FVector(3300,1700,420),FVector(500,800,840),TEXT("M_CitySand"));
    Building(FVector(5200,-2900,240),FVector(700,500,480),TEXT("M_CityTerracotta"));
    Building(FVector(-1800,1800,400),FVector(700,600,800),TEXT("M_CityIvory"));
    const TCHAR* Colours[]={TEXT("M_CityTeal"),TEXT("M_CityIvory"),TEXT("M_CitySand"),TEXT("M_CityTerracotta")};
    for(int32 Side=0;Side<2;++Side)
        for(int32 Block=0;Block<8;++Block)
        {
            const float Height=1500+(Block*379+Side*211)%1500;
            Building(FVector(-3700+Block*1750,Side?6500:-6500,Height*.5f),
                FVector(1050,850,Height),Colours[(Block+Side)%4]);
        }

    const FVector TargetPositions[] = {
        FVector(3200, 0, 260), FVector(4700, -1800, 260), FVector(5700, 2000, 260),
        FVector(7200, -3600, 260), FVector(8000, 3400, 260)
    };
    for (const FVector& Position : TargetPositions)
        World->SpawnActor<APacificTarget>(Position, FRotator::ZeroRotator);

    auto* Sun = World->SpawnActor<ADirectionalLight>(FVector(0, 0, 3000), FRotator(-50, -30, 0));
    if (Sun)
    {
        Sun->GetLightComponent()->SetMobility(EComponentMobility::Movable);
        Sun->GetLightComponent()->SetIntensity(7.5f);
        CastChecked<UDirectionalLightComponent>(Sun->GetLightComponent())->SetAtmosphereSunLight(true);
        Sun->GetLightComponent()->SetLightColor(FLinearColor(1.f,.93f,.80f));
    }
    auto* Sky = World->SpawnActor<ASkyLight>();
    if (Sky)
    {
        auto* Light = Sky->GetLightComponent();
        Light->SetMobility(EComponentMobility::Movable);
        Light->SetIntensity(1.6f);
        Light->SetLightColor(FLinearColor(.76f,.88f,1.f));
        Light->bLowerHemisphereIsBlack = false;
        Light->SetLowerHemisphereColor(FLinearColor(.28f,.32f,.38f));
        Light->RecaptureSky();
    }
    // A skylight capture can be empty before an atmosphere is ready. A soft
    // shadow-free rear light keeps shaded building faces readable regardless.
    auto* Fill=World->SpawnActor<ADirectionalLight>(FVector(0,0,2500),FRotator(-35,140,0));
    if(Fill)
    {
        Fill->GetLightComponent()->SetMobility(EComponentMobility::Movable);
        Fill->GetLightComponent()->SetIntensity(2.5f);
        Fill->GetLightComponent()->SetLightColor(FLinearColor(.72f,.85f,1.f));
        Fill->GetLightComponent()->SetCastShadows(false);
        CastChecked<UDirectionalLightComponent>(Fill->GetLightComponent())->SetAtmosphereSunLight(false);
    }
    auto* Grade=World->SpawnActor<APostProcessVolume>();
    if(Grade)
    {
        Grade->bUnbound=true;
        Grade->Settings.bOverride_ColorSaturation=true;
        Grade->Settings.ColorSaturation=FVector4(1.08f,1.08f,1.08f,1.f);
    }
}
