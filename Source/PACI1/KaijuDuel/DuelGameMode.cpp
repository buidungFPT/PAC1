#include "DuelGameMode.h"
#include "DuelFighter.h"
#include "DuelPlayerController.h"
#include "DuelHUD.h"
#include "Engine/World.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Components/StaticMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

ADuelGameMode::ADuelGameMode()
{
    DefaultPawnClass = ADuelFighter::StaticClass();
    PlayerControllerClass = ADuelPlayerController::StaticClass();
    HUDClass = ADuelHUD::StaticClass();
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Mat(TEXT("/Game/KaijuPrototype/Materials/M_Prototype"));
    ArenaCube = Cube.Object; ArenaMaterial = Mat.Object;
}
void ADuelGameMode::StartPlay()
{
    Super::StartPlay();
    BuildArena();
    Jaeger = Cast<ADuelFighter>(UGameplayStatics::GetPlayerPawn(this, 0));
    if (!Jaeger) Jaeger = GetWorld()->SpawnActor<ADuelFighter>(FVector(-500,0,225), FRotator::ZeroRotator);
    Monster = GetWorld()->SpawnActor<ADuelFighter>(FVector(500,0,225), FRotator(0,180,0));
    if (!Jaeger || !Monster) return;
    Jaeger->Configure(false); Monster->Configure(true);
    Jaeger->Opponent = Monster; Monster->Opponent = Jaeger;
    if (auto* PC = UGameplayStatics::GetPlayerController(this, 0)) PC->Possess(Jaeger);
    ResetDuel();
}
EDuelResult ADuelGameMode::GetResult() const
{
    return Jaeger && Monster ? GetDuelResult(Jaeger->GetVitals(), Monster->GetVitals()) : EDuelResult::Fighting;
}
void ADuelGameMode::ResetDuel()
{
    if (!Jaeger || !Monster) return;
    Jaeger->ResetFighter(FVector(-500,0,225));
    Monster->ResetFighter(FVector(500,0,225));
    Jaeger->SetActorRotation(FRotator::ZeroRotator);
    Monster->SetActorRotation(FRotator(0,180,0));
}
void ADuelGameMode::BuildArena()
{
    auto Block = [this](FVector Position, FVector Scale, FLinearColor Color, bool bCollision = false)
    {
        auto* Actor = GetWorld()->SpawnActor<AStaticMeshActor>(Position, FRotator::ZeroRotator);
        auto* Mesh = Actor->GetStaticMeshComponent();
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetStaticMesh(ArenaCube);
        Mesh->SetWorldScale3D(Scale);
        Mesh->SetCollisionEnabled(bCollision ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
        if (ArenaMaterial)
        {
            auto* Mat = UMaterialInstanceDynamic::Create(ArenaMaterial, Actor);
            Mat->SetVectorParameterValue(TEXT("Tint"), Color);
            Mesh->SetMaterial(0, Mat);
        }
    };
    Block({0,0,-65}, {100,100,1}, {.015f,.055f,.075f}, true);
    Block({0,0,-15}, {50,50,.3f}, {.10f,.15f,.18f}, true);
    for (int32 I=-5; I<=5; ++I)
    {
        Block({I*450.f,0,2}, {.025f,48,.02f}, {.19f,.26f,.28f});
        Block({0,I*450.f,2}, {48,.025f,.02f}, {.19f,.26f,.28f});
    }
    for (int32 Side : {-1, 1})
    {
        Block({Side*2470.f,0,8}, {.6f,50,.16f}, {.1f,.9f,1.f});
        Block({0,Side*2470.f,8}, {50,.6f,.16f}, {.1f,.9f,1.f});
        for (int32 I=-5; I<=5; ++I)
        {
            float Height = 450.f + float((I*I*137+Side*31+1000)%750);
            Block({I*620.f,Side*3500.f,Height*.5f}, {3.5f,4.f,Height/100.f}, {.045f,.085f,.115f});
            Block({I*620.f,Side*3295.f,Height*.65f}, {2.6f,.03f,.08f}, {.12f,.75f,1.f});
        }
    }
    auto* Sun = GetWorld()->SpawnActor<ADirectionalLight>(FVector(0,0,1800), FRotator(-48,-45,0));
    Sun->GetLightComponent()->SetIntensity(5.f);
    Sun->GetLightComponent()->SetLightColor(FLinearColor(.65f,.82f,1.f));
    auto* Fill = GetWorld()->SpawnActor<ADirectionalLight>(FVector(0,0,1800), FRotator(-35,140,0));
    Fill->GetLightComponent()->SetIntensity(2.f);
    Fill->GetLightComponent()->SetLightColor(FLinearColor(1.f,.65f,.35f));
    Fill->GetLightComponent()->SetCastShadows(false);
    auto* Fog = GetWorld()->SpawnActor<AExponentialHeightFog>();
    Fog->GetComponent()->SetFogDensity(.006f);
    Fog->GetComponent()->SetFogInscatteringColor(FLinearColor(.025f,.065f,.105f));
    Fog->GetComponent()->SetStartDistance(1000.f);
}
