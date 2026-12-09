#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../PacificEffects.h"
#include "Components/BoxComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FJaegerWeaponTravelTest, "PACI1.Weapons.ProjectileTravelAndCover",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FJaegerWeaponTravelTest::RunTest(const FString& Parameters)
{
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, false, TEXT("WeaponTravelWorld"),
        nullptr, true, ERHIFeatureLevel::SM5, &UWorld::InitializationValues()
            .AllowAudioPlayback(false).CreatePhysicsScene(true).CreateNavigation(false)
            .CreateAISystem(false).ShouldSimulatePhysics(false));
    if (!TestNotNull(TEXT("Test world"), World)) return false;
    FWorldContext& Context = GEngine->CreateNewWorldContext(EWorldType::Game);
    Context.SetCurrentWorld(World);
    AActor* Cover = World->SpawnActor<AActor>();
    auto* Box = NewObject<UBoxComponent>(Cover);
    Cover->SetRootComponent(Box);
    Box->SetBoxExtent(FVector(20));
    Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Box->SetCollisionResponseToAllChannels(ECR_Block);
    Box->RegisterComponent();
    Cover->SetActorLocation(FVector(300,0,0));
    for (const auto Kind : {JaegerWeapons::Kind::Missile, JaegerWeapons::Kind::Plasma})
    {
        int32 Hits = 0;
        AActor* HitActor = nullptr;
        APacificEffect::WeaponShot(World, FVector::ZeroVector, FVector(1000,0,0), FVector::UpVector,
            false, Kind, nullptr, [&Hits, &HitActor](AActor* Actor) { ++Hits; HitActor = Actor; });
        APacificEffect* Projectile = nullptr;
        for (TActorIterator<APacificEffect> It(World); It; ++It)
            if (!It->IsActorBeingDestroyed()) Projectile = *It;
        if (!TestNotNull(TEXT("Weapon effect spawned"), Projectile)) continue;
        TestEqual(TEXT("No damage at launch"), Hits, 0);
        for (int32 Frame=0; Frame<60 && !Projectile->IsActorBeingDestroyed(); ++Frame)
            Projectile->Tick(.01f);
        TestEqual(TEXT("Exactly one contact"), Hits, 1);
        TestTrue(TEXT("Cover intercepts moving projectile"), HitActor == Cover);
    }
    GEngine->DestroyWorldContext(World);
    World->DestroyWorld(false);
    return true;
}
#endif
