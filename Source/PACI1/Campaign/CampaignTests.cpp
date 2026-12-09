#if WITH_DEV_AUTOMATION_TESTS
#include "CampaignGameMode.h"
#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "EngineUtils.h"
#include "GameFramework/WorldSettings.h"
#include "Kismet/GameplayStatics.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCampaignRuntimeTest,"PACI1.Campaign.RuntimeProgression",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCampaignRuntimeTest::RunTest(const FString& Parameters)
{
    const FString TestSlot=TEXT("CampaignVerification");
    UGameplayStatics::DeleteGameInSlot(TestSlot,0);
    UWorld* World=nullptr;
    ACampaignGameMode* Mode=nullptr;
    APawn* Pawn=nullptr;
    auto Close=[&]()
    {
        if(!World) return;
        World->BeginTearingDown();
        GEngine->DestroyWorldContext(World);
        World->DestroyWorld(false);
        World=nullptr;
    };
    auto Start=[&](const TCHAR* Name,bool Resume)
    {
        Close();
        World=UWorld::CreateWorld(EWorldType::Game,false,NAME_None,nullptr,true,ERHIFeatureLevel::SM5,
            &UWorld::InitializationValues().AllowAudioPlayback(false).RequiresHitProxies(false)
            .CreatePhysicsScene(true).CreateNavigation(false).CreateAISystem(false).SetTransactional(false));
        if(!TestNotNull(TEXT("Gameplay world"),World)) return false;
        auto& Context=GEngine->CreateNewWorldContext(EWorldType::Game);
        Context.SetCurrentWorld(World);
        World->SetGameInstance(NewObject<UGameInstance>(GEngine));
        World->GetWorldSettings()->DefaultGameMode=ACampaignGameMode::StaticClass();
        FURL URL;
        URL.Map=Name;
        URL.AddOption(TEXT("campaignverify"));
        if(Resume) URL.AddOption(TEXT("resume"));
        if(!TestTrue(TEXT("Campaign game mode created"),World->SetGameMode(URL))) return false;
        World->InitializeActorsForPlay(URL);
        Mode=World->GetAuthGameMode<ACampaignGameMode>();
        if(!TestNotNull(TEXT("Campaign mode"),Mode)) return false;
        auto* Controller=World->SpawnActor<ACampaignController>();
        Pawn=World->SpawnActor<APawn>(Mode->DefaultPawnClass,FVector(0,0,1000),FRotator::ZeroRotator);
        if(!TestNotNull(TEXT("Player pawn"),Pawn) || !TestNotNull(TEXT("Controller"),Controller)) return false;
        Controller->Possess(Pawn);
        World->BeginPlay();
        TestTrue(TEXT("Player discoverable by gameplay"),UGameplayStatics::GetPlayerPawn(World,0)==Pawn);
        return true;
    };
    using namespace CampaignRules;
    if(Start(TEXT("LisbonBridge"),false))
    {
        TestTrue(TEXT("Prologue uses human pawn"),Pawn->IsA<ACampaignCivilian>());
        for(int32 Step=0;Step<3;++Step) { Pawn->SetActorLocation(Mode->Destination()); Mode->Tick(.016f); }
        TestTrue(TEXT("Evacuation requires three beacons and completes"),Mode->IsComplete());
        Mode->Hurt(100);
        TestFalse(TEXT("Completion cannot become failure"),Mode->IsFailed());
    }
    if(Start(TEXT("LisbonBridge"),true))
        TestTrue(TEXT("Completed human checkpoint restores completion"),Mode->IsComplete());
    if(Start(TEXT("TidegateTrench"),false))
    {
        TestTrue(TEXT("Tidegate uses mech pawn"),Pawn->IsA<ACampaignMech>());
        Pawn->SetActorLocation(Mode->Destination()); Mode->Tick(.016f);
        TestTrue(TEXT("Arrival spawns defenders"),Mode->MissionState.stage==Stage::Defenders);
        ACampaignEnemy* Sparkjaw=nullptr;
        ACampaignEnemy* Tuskhound=nullptr;
        for(TActorIterator<ACampaignEnemy> It(World);It;++It)
        { if(It->Species==TEXT("Sparkjaw")) Sparkjaw=*It; if(It->Species==TEXT("Tuskhound")) Tuskhound=*It; }
        if(TestNotNull(TEXT("Sparkjaw actor"),Sparkjaw)) UGameplayStatics::ApplyDamage(Sparkjaw,10000,nullptr,Pawn,nullptr);
        TestTrue(TEXT("Defender fight advances to Matriarch"),Mode->MissionState.stage==Stage::Matriarch);
        TestTrue(TEXT("Tuskhound survives until Anvil overload"),IsValid(Tuskhound) && !Tuskhound->IsActorBeingDestroyed());
        if(!Start(TEXT("TidegateTrench"),true)) { Close(); return false; }
        Tuskhound=nullptr;
        for(TActorIterator<ACampaignEnemy> It(World);It;++It) if(It->Species==TEXT("Tuskhound")) Tuskhound=*It;
        TestNotNull(TEXT("Matriarch checkpoint reconstructs Tuskhound"),Tuskhound);
        Pawn->SetActorLocation(Mode->Destination()); Mode->Interact();
        TestTrue(TEXT("Matriarch warning precedes sacrifice"),Mode->MissionState.stage==Stage::Sacrifice);
        if(!Start(TEXT("TidegateTrench"),true)) { Close(); return false; }
        Tuskhound=nullptr;
        for(TActorIterator<ACampaignEnemy> It(World);It;++It) if(It->Species==TEXT("Tuskhound")) Tuskhound=*It;
        TestNotNull(TEXT("Sacrifice checkpoint reconstructs Tuskhound"),Tuskhound);
        Pawn->SetActorLocation(Mode->Destination()); Mode->Interact();
        TestTrue(TEXT("Sacrifice leaves living gate objective"),Mode->MissionState.stage==Stage::LivingGate);
        TestTrue(TEXT("Tuskhound destroyed by overload"),!IsValid(Tuskhound) || Tuskhound->IsActorBeingDestroyed());
        Mode->Interact();
        TestEqual(TEXT("Gate denies player lacking core sample"),Mode->MissionIndex,7);
        ACampaignEnemy* Thornmother=nullptr;
        for(TActorIterator<ACampaignEnemy> It(World);It;++It)
            if(It->Species==TEXT("Thornmother") && !It->IsActorBeingDestroyed()) Thornmother=*It;
        if(TestNotNull(TEXT("Wounded Thornmother"),Thornmother)) UGameplayStatics::ApplyDamage(Thornmother,10000,nullptr,Pawn,nullptr);
        TestTrue(TEXT("Defeating Thornmother gives core sample"),Mode->MissionState.hasCoreSample);
        if(Thornmother) TestTrue(TEXT("Thornmother body carried through gate"),Thornmother->GetAttachParentActor()==Pawn);
        Mode->Interact();
        TestEqual(TEXT("Tidegate changes destination to Undervault"),Mode->MissionIndex,8);
    }
    if(Start(TEXT("Undervault"),true))
    {
        TestTrue(TEXT("Map handoff restores Undervault"),Mode->MissionState.stage==Stage::Undervault);
        Pawn->SetActorLocation(Mode->Destination()); Mode->Interact();
        TestTrue(TEXT("Navigator evacuated before priming"),Mode->MissionState.navigatorSafe);
        Mode->Interact();
        TestTrue(TEXT("Primed reactor enters escape"),Mode->MissionState.stage==Stage::Escape);
        Mode->Hurt(100);
        TestTrue(TEXT("Fatal damage fails mission"),Mode->IsFailed());
        Mode->Interact();
        TestFalse(TEXT("Failed mission cannot finish"),Mode->IsComplete());
    }
    if(Start(TEXT("Undervault"),true))
    {
        TestTrue(TEXT("Retry restores primed reactor and navigator"),Mode->MissionState.stage==Stage::Escape && Mode->MissionState.navigatorSafe);
        Pawn->SetActorLocation(Mode->Destination()); Mode->Interact();
        TestTrue(TEXT("Pilot ejection seals Tidegate"),Mode->IsComplete() && Mode->MissionState.stage==Stage::Complete);
    }
    if(Start(TEXT("Undervault"),true))
        TestTrue(TEXT("Completed checkpoint restores completion state"),Mode->IsComplete());
    Close();
    UGameplayStatics::DeleteGameInSlot(TestSlot,0);
    return true;
}
#endif
