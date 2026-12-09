#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "../KaijuDuel/DuelGameMode.h"
#include "../KaijuDuel/DuelFighter.h"
#include "../KaijuDuel/DuelPlayerController.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKaijuDuelTest, "PACI1.KaijuDuel.MatchLifecycle",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FKaijuDuelTest::RunTest(const FString& Parameters)
{
    UGameInstance* GameInstance = NewObject<UGameInstance>(GEngine);
    GameInstance->InitializeStandalone();
    UWorld* World = GameInstance->GetWorld();
    FURL URL; URL.AddOption(TEXT("game=/Script/PACI1.DuelGameMode"));
    World->SetGameMode(URL);
    World->InitializeActorsForPlay(URL);
    World->BeginPlay();
    auto* Mode = World->GetAuthGameMode<ADuelGameMode>();
    if (TestNotNull(TEXT("Native duel game mode"), Mode) && TestNotNull(TEXT("Mech spawned"), Mode->Jaeger.Get())
        && TestNotNull(TEXT("Monster spawned"), Mode->Monster.Get()))
    {
        // Monster is procedural: no imported skeletal mesh, blade head and body from basic shapes.
        TestNull(TEXT("Monster has no imported skeletal mesh"), Mode->Monster->FindComponentByClass<USkeletalMeshComponent>());
        TArray<UStaticMeshComponent*> Parts;
        Mode->Monster->GetComponents(Parts);
        auto HasPart = [&Parts](const TCHAR* Name) { return Parts.ContainsByPredicate([Name](const UStaticMeshComponent* P) { return P->GetName() == Name && P->IsVisible(); }); };
        TestTrue(TEXT("Monster procedural body visible"), HasPart(TEXT("Body")));
        TestTrue(TEXT("Monster blade head visible"), HasPart(TEXT("HeadBlade")));
        auto* PC = World->SpawnActor<ADuelPlayerController>();
        PC->Possess(Mode->Jaeger);
        TestEqual(TEXT("Player can possess mech"), PC->GetPawn(), static_cast<APawn*>(Mode->Jaeger));
        auto* Player = Mode->Jaeger.Get(); auto* Enemy = Mode->Monster.Get();
        // Tick the actual world so attack deadlines and movement use real game time.
        auto Advance = [World](float Seconds) { for (int32 I=0; I<FMath::CeilToInt(Seconds*60); ++I) { ++GFrameCounter; World->Tick(LEVELTICK_All, 1.f/60.f); } };
        const float StartY = Player->GetActorLocation().Y;
        for (int32 I=0; I<30; ++I) { Player->AddMovementInput(FVector(0,1,0)); Advance(1.f/60.f); }
        TestTrue(TEXT("Possessed mech moves"), Player->GetActorLocation().Y > StartY+100.f);
        Mode->ResetDuel();
        const float InitialDistance = FVector::Dist2D(Player->GetActorLocation(), Enemy->GetActorLocation());
        Advance(2.f);
        TestTrue(TEXT("Monster chases the player"), FVector::Dist2D(Player->GetActorLocation(), Enemy->GetActorLocation()) < InitialDistance-300.f);
        Mode->ResetDuel();
        Player->TryStrike(); Advance(.3f);
        TestEqual(TEXT("Out-of-range punch misses"), Enemy->GetVitals().Health, 300.f);
        Mode->ResetDuel();
        Player->SetActorLocation(FVector(0,0,225)); Enemy->SetActorLocation(FVector(300,0,225));
        Player->TryStrike(); Player->TryStrike(); Advance(.3f);
        TestEqual(TEXT("One punch, no cooldown bypass"), Enemy->GetVitals().Health, 272.f);
        TestTrue(TEXT("Monster telegraphs close attack"), Enemy->IsWindingUp());
        Player->SetActorLocation(FVector(-900,0,225)); Advance(.7f);
        TestEqual(TEXT("Retreat avoids the head strike"), Player->GetVitals().Health, 250.f);
        Mode->ResetDuel();
        Player->SetActorLocation(FVector(0,0,225)); Enemy->SetActorLocation(FVector(300,0,225));
        Advance(1.1f);
        TestEqual(TEXT("Monster AI deals damage"), Player->GetVitals().Health, 216.f);
        Enemy->ReceiveStrike(1000.f);
        TestTrue(TEXT("Enemy death means victory"), Mode->GetResult() == EDuelResult::Victory);
        Player->ReceiveStrike(100.f); Advance(3.f);
        TestEqual(TEXT("Terminal match blocks further damage"), Player->GetVitals().Health, 216.f);
        Mode->ResetDuel();
        TestEqual(TEXT("Restart restores mech"), Player->GetVitals().Health, 250.f);
        TestEqual(TEXT("Restart restores Monster"), Enemy->GetVitals().Health, 300.f);
        Player->SetActorLocation(FVector(0,0,225)); Enemy->SetActorLocation(FVector(300,0,225));
        Enemy->TryStrike();
        TestTrue(TEXT("Strike pending before reset"), Enemy->IsWindingUp());
        Mode->ResetDuel(); Advance(1.f);
        TestEqual(TEXT("Restart cancels old strike damage"), Player->GetVitals().Health, 250.f);
        Player->ReceiveStrike(1000.f);
        TestTrue(TEXT("Player death means defeat"), Mode->GetResult() == EDuelResult::Defeat);
        Mode->ResetDuel();
        TestFalse(TEXT("Restart clears pending strike"), Enemy->IsWindingUp());
        TestTrue(TEXT("Restart starts a fresh fight"), Mode->GetResult() == EDuelResult::Fighting);
    }
    GameInstance->Shutdown();
    GEngine->DestroyWorldContext(World);
    World->DestroyWorld(false);
    return true;
}
#endif
