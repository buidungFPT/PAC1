#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../JaegerVisualComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FJaegerWeaponTest, "PACI1.Jaegers.WeaponDeploymentAndMounts",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FJaegerWeaponTest::RunTest(const FString& Parameters)
{
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, false, TEXT("WeaponVerificationWorld"),
        nullptr, true, ERHIFeatureLevel::SM5, &UWorld::InitializationValues()
        .AllowAudioPlayback(false).RequiresHitProxies(false).CreatePhysicsScene(false)
        .CreateNavigation(false).CreateAISystem(false).ShouldSimulatePhysics(false).SetTransactional(false));
    if (!TestNotNull(TEXT("World"), World)) return false;
    FWorldContext& Context = GEngine->CreateNewWorldContext(EWorldType::Game);
    Context.SetCurrentWorld(World);
    AActor* Owner = World->SpawnActor<AActor>();
    auto* Visual = NewObject<UJaegerVisualComponent>(Owner);
    Owner->SetRootComponent(Visual);
    Visual->RegisterComponent();
    auto Step = [Visual](bool Held) {
        Visual->UpdatePose(1.f/60, FVector::ZeroVector, FRotator::ZeroRotator, Held);
    };
    // Atlas09 (0) pulse cannon, Titan06 (5) chest beam; the rest are melee-only.
    auto HasRanged=[](int32 Model){ return Model==0 || Model==5; };
    for (int32 Model = 0; Model < UJaegerVisualComponent::ModelCount; ++Model)
    {
        if (!TestTrue(TEXT("Mecha mesh loads"), Visual->SelectModel(Model))) continue;
        TestEqual(TEXT("Only mechas with a ranged weapon support switching"), Visual->SupportsCombatModes(), HasRanged(Model));
        TestEqual(TEXT("Ranged mechas start in ranged mode"), Visual->IsRanged(), HasRanged(Model));
        TestEqual(TEXT("Ranged weapon availability"), Visual->HasRangedWeapon(), HasRanged(Model));
        int32 Shots=0, Impacts=0;
        for (int32 Frame=0; Frame<150; ++Frame)
        {
            Step(true);
            if (HasRanged(Model) && Frame<30) TestFalse(TEXT("Weapon deploys before firing"), Visual->HadWeaponShot());
            Shots += Visual->HadWeaponShot();
            Impacts += Visual->HadMeleeImpact();
        }
        TestTrue(TEXT("Only available ranged weapons emit shots"), HasRanged(Model) ? Shots>0 && Impacts==0 : Shots==0 && Impacts>0);
        if (!HasRanged(Model))
        {
            Visual->SetMeleeMode(false);
            Visual->ToggleWeaponMode();
            TestFalse(TEXT("Melee-only mecha cannot acquire a ranged mode"), Visual->IsRanged());
            TestFalse(TEXT("Melee-only mecha has no transform delay"), Visual->IsSwitchingWeapon());
            TestFalse(TEXT("Melee-only mecha cannot fire"), Visual->CanFireWeapon());
            TestTrue(TEXT("Melee-only mecha keeps a melee weapon kind"), Visual->GetWeaponKind()==JaegerWeapons::Melee(Model));
            continue;
        }
        {
            const FVector Muzzle=Visual->GetMuzzleLocation(true);
            Owner->AddActorWorldOffset(FVector(120,-70,0));
            TestTrue(TEXT("Emitter follows actor transform"), Visual->GetMuzzleLocation(true).Equals(Muzzle+FVector(120,-70,0), .1));
            TestTrue(TEXT("Muzzle is clear of the feet"), Muzzle.Z > Visual->GetComponentLocation().Z - 100.f);
        }
        Visual->SetMeleeMode(true);
        Impacts=0;
        for (int32 Frame=0; Frame<180; ++Frame)
        {
            Step(true);
            TestFalse(TEXT("Selecting melee never emits ranged shot"), Visual->HadWeaponShot());
            Impacts += Visual->HadMeleeImpact();
        }
        TestTrue(TEXT("Every armed mecha has melee attacks"), Impacts>0);
        Step(false);
        TestTrue(TEXT("Melee remains equipped after releasing trigger"), Visual->IsMeleeRequested() && Visual->CanAttack());
        TestFalse(TEXT("A ready fist never counts as a firearm"), Visual->CanFireWeapon());
        TestEqual(TEXT("Equipped melee stays fully deployed"), Visual->GetWeaponDeployment(), 1.f);

        Visual->ToggleWeaponMode();
        TestTrue(TEXT("Switch starts by retracting old weapon"), Visual->IsRetractingWeapon());
        TestFalse(TEXT("Both attack paths blocked during switch"), Visual->CanAttack());
        int32 RetractingFrames=0;
        while (Visual->IsRetractingWeapon() && RetractingFrames++<100)
        {
            Step(true);
            TestFalse(TEXT("Held trigger cannot fire during retraction"), Visual->HadWeaponShot());
            TestFalse(TEXT("Switch cancels outstanding melee impacts"), Visual->HadMeleeImpact());
        }
        TestTrue(TEXT("Retraction is animated across frames"), RetractingFrames>10 && RetractingFrames<100);
        TestTrue(TEXT("Selected ranged mode still must deploy after retraction"), Visual->IsRanged() && Visual->IsSwitchingWeapon());
        TestFalse(TEXT("A stowed gun cannot fire"), Visual->CanFireWeapon());
        int32 DeployingFrames=0;
        while (Visual->IsSwitchingWeapon() && DeployingFrames++<100)
        {
            Step(true);
            TestFalse(TEXT("Held trigger cannot fire before new weapon is ready"), Visual->HadWeaponShot());
            TestFalse(TEXT("No melee impacts while deploying gun"), Visual->HadMeleeImpact());
        }
        TestTrue(TEXT("Deployment completes across frames"), DeployingFrames>10 && DeployingFrames<100);
        TestTrue(TEXT("Fully deployed weapon is ready"), Visual->CanFireWeapon());
        Shots=0;
        for (int32 Frame=0;Frame<120;++Frame)
        {
            Step(true);
            Shots+=Visual->HadWeaponShot();
            TestFalse(TEXT("Ranged mode never produces melee impacts"), Visual->HadMeleeImpact());
        }
        TestTrue(TEXT("All ranged loadouts fire"), Shots>0);
        // Reverse a switch before completion: remain locked until redeployed.
        Visual->SetMeleeMode(true);
        Step(true);
        Visual->SetMeleeMode(false);
        TestTrue(TEXT("Rapid reversal keeps partially stowed weapon locked"), Visual->IsSwitchingWeapon());
        TestFalse(TEXT("Rapid reversal cannot bypass deployment"), Visual->CanFireWeapon());
        Visual->SetMeleeMode(true);
        for (int32 Frame=0;Frame<150;++Frame)
        {
            Step(true);
            TestFalse(TEXT("Returning to melee clears ranged firing events"), Visual->HadWeaponShot());
        }
    }
    Visual->SelectModel(0);
    TestTrue(TEXT("Model selection resets to its valid default ranged loadout"), Visual->IsRanged());
    TestTrue(TEXT("New model must deploy before attacking"), Visual->IsSwitchingWeapon());
    TestFalse(TEXT("Model change clears stale shot"), Visual->HadWeaponShot());
    for (int32 Frame=0;Frame<90;++Frame) Step(false);
    Step(true);
    Visual->UpdatePose(.16f,FVector::ZeroVector,FRotator::ZeroRotator,true);
    TestEqual(TEXT("Plasma is partially charged before immediate reversal"),
        Visual->GetWeaponPhase(),JaegerWeapons::Phase::Charging);
    Visual->SetMeleeMode(true);
    Visual->SetMeleeMode(false);
    for (int32 Frame=0;Frame<2;++Frame)
    {
        Step(true);
        TestFalse(TEXT("Same-frame mode reversal discards previous plasma charge"),Visual->HadWeaponShot());
    }
    World->DestroyWorld(false);
    GEngine->DestroyWorldContext(World);
    return true;
}
#endif
