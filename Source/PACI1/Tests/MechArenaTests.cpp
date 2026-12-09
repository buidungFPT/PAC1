#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../PacificArena.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "Materials/MaterialInterface.h"
#include "TimerManager.h"

// Timers become active at the end of their first tick; check expiry on a later engine frame.
class FMechRespawnCheck : public IAutomationLatentCommand
{
public:
    FMechRespawnCheck(FAutomationTestBase* InTest, UWorld* InWorld, APacificTarget* InTarget)
        : Test(InTest), World(InWorld), Target(InTarget) {}
    bool Update() override
    {
        if (World->GetTimerManager().HasBeenTickedThisFrame()) return false;
        World->GetTimerManager().Tick(5.1f);
        Test->TestTrue(TEXT("Respawn restores life"), Target->IsAlive());
        Test->TestEqual(TEXT("Respawn restores full health"), Target->GetHealthFraction(), 1.f);
        Test->TestTrue(TEXT("Respawn restores collision"), Target->GetActorEnableCollision());
        Test->TestFalse(TEXT("Respawn restores visibility"), Target->IsHidden());
        World->BeginTearingDown();
        GEngine->DestroyWorldContext(World);
        World->DestroyWorld(false);
        return true;
    }
private:
    FAutomationTestBase* Test;
    UWorld* World;
    APacificTarget* Target;
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMechTargetLifecycle, "PACI1.Mech.TargetLifecycleAndCover",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FMechTargetLifecycle::RunTest(const FString& Parameters)
{
    const UWorld::InitializationValues Values = UWorld::InitializationValues().AllowAudioPlayback(false)
        .RequiresHitProxies(false).CreatePhysicsScene(true).CreateNavigation(false)
        .CreateAISystem(false).ShouldSimulatePhysics(false).SetTransactional(false);
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true,
        ERHIFeatureLevel::Num, &Values);
    FWorldContext& Context = GEngine->CreateNewWorldContext(EWorldType::Game);
    Context.SetCurrentWorld(World);
    World->InitializeActorsForPlay(FURL());
    World->BeginPlay();
    auto* Target = World->SpawnActor<APacificTarget>(FVector(1000,0,260), FRotator::ZeroRotator);
    TestNotNull(TEXT("Target spawns"), Target);
    if (Target)
    {
        FHitResult Hit;
        World->LineTraceSingleByChannel(Hit, FVector(0,0,260), FVector(2000,0,260), ECC_Visibility);
        TestTrue(TEXT("Camera/muzzle visibility channel hits target"), Hit.GetActor() == Target);
        auto* Cover = World->SpawnActor<AActor>();
        auto* Box = NewObject<UBoxComponent>(Cover);
        Cover->SetRootComponent(Box);
        Box->InitBoxExtent(FVector(50,300,300));
        Box->SetCollisionProfileName(TEXT("BlockAll"));
        Box->RegisterComponent();
        Cover->SetActorLocation(FVector(500,0,260));
        World->LineTraceSingleByChannel(Hit, FVector(0,0,260), FVector(2000,0,260), ECC_Visibility);
        TestTrue(TEXT("Cover blocks target visibility"), Hit.GetActor() == Cover);
        FDamageEvent Damage;
        TestEqual(TEXT("Single shot applies 24 damage"), Target->TakeDamage(24,Damage,nullptr,nullptr),24.f);
        TestEqual(TEXT("Health updates"),Target->GetHealthFraction(),.9f);
        TestEqual(TEXT("Negative damage rejected"),Target->TakeDamage(-24,Damage,nullptr,nullptr),0.f);
        Target->TakeDamage(1000,Damage,nullptr,nullptr);
        TestFalse(TEXT("Lethal damage kills"),Target->IsAlive());
        TestFalse(TEXT("Dead target collision disabled"),Target->GetActorEnableCollision());
        TestTrue(TEXT("Dead target hidden"),Target->IsHidden());
        TestEqual(TEXT("Dead target rejects damage"),Target->TakeDamage(24,Damage,nullptr,nullptr),0.f);
        World->GetTimerManager().Tick(0.f);
        ADD_LATENT_AUTOMATION_COMMAND(FMechRespawnCheck(this, World, Target));
        return true;
    }
    World->BeginTearingDown();
    GEngine->DestroyWorldContext(World);
    World->DestroyWorld(false);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMechCityEnvironment, "PACI1.Mech.CityEnvironment",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FMechCityEnvironment::RunTest(const FString& Parameters)
{
    const auto Values=UWorld::InitializationValues().AllowAudioPlayback(false)
        .RequiresHitProxies(false).CreatePhysicsScene(true).CreateNavigation(false)
        .CreateAISystem(false).ShouldSimulatePhysics(false).SetTransactional(false);
    UWorld* World=UWorld::CreateWorld(EWorldType::Game,false,NAME_None,nullptr,true,ERHIFeatureLevel::Num,&Values);
    FWorldContext& Context=GEngine->CreateNewWorldContext(EWorldType::Game);
    Context.SetCurrentWorld(World);
    World->InitializeActorsForPlay(FURL());
    World->BeginPlay();
    auto* Mode=World->SpawnActor<APacificGameMode>();
    if(TestNotNull(TEXT("City game mode starts"),Mode) && !Mode->HasActorBegunPlay())
        Mode->DispatchBeginPlay();
    int32 DecorativeInstances=0;
    for(TActorIterator<AActor> It(World);It;++It)
    {
        TInlineComponentArray<UInstancedStaticMeshComponent*> Batches(*It);
        for(auto* Batch:Batches)
        {
            DecorativeInstances+=Batch->GetInstanceCount();
            const auto* Material=Batch->GetMaterial(0);
            TestTrue(TEXT("Generated city facade material loads without default fallback"),
                Material && Material->GetPathName().StartsWith(TEXT("/Game/Materials/M_City")));
            TestTrue(TEXT("Decorative facades do not change cover collision"),
                Batch->GetCollisionEnabled()==ECollisionEnabled::NoCollision);
        }
    }
    TestTrue(TEXT("City facades are present in actual runtime scene"),DecorativeInstances>0);
    FHitResult Hit;
    World->LineTraceSingleByChannel(Hit,FVector(1000,-1700,270),FVector(2400,-1700,270),ECC_Visibility);
    TestTrue(TEXT("Original cover building still blocks shots"),Hit.bBlockingHit);
    World->BeginTearingDown();
    GEngine->DestroyWorldContext(World);
    World->DestroyWorld(false);
    return true;
}
#endif
