#if WITH_DEV_AUTOMATION_TESTS
#include "../PacificCharacter.h"
#include "../JaegerVisualComponent.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "HAL/FileManager.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "UnrealClient.h"

namespace
{
void StartWeaponVisualAudit(UWorld* World)
{
    if (!World || !World->IsGameWorld() || !FApp::CanEverRender() || FParse::Param(FCommandLine::Get(), TEXT("nullrhi")))
    {
        UE_LOG(LogTemp, Error, TEXT("WEAPON_AUDIT_REQUIRES_REAL_VIEWPORT"));
        return;
    }
    auto* PC = World->GetFirstPlayerController();
    auto* Robot = PC ? Cast<APacificCharacter>(PC->GetPawn()) : nullptr;
    if (!Robot) return;
    int32 Model=0;
    FParse::Value(FCommandLine::Get(), TEXT("WeaponAuditModel="), Model);
    if (Model<0 || Model>=UJaegerVisualComponent::ModelCount) return;
    Robot->SelectJaeger(Model);
    Robot->SetCombatMode(true);
    Robot->SetDrive(FVector2D::ZeroVector);
    Robot->SetTrigger(false);
    PC->SetControlRotation(FRotator::ZeroRotator);
    auto* Camera = World->SpawnActor<ACameraActor>();
    if (!Camera) return;
    Camera->GetCameraComponent()->FieldOfView=48.f;
    PC->SetViewTarget(Camera);
    FString Output=FPaths::ProjectSavedDir()/TEXT("Verification/WeaponSwitch");
    FParse::Value(FCommandLine::Get(), TEXT("WeaponAuditOutput="), Output);
    const FString Directory=FPaths::ConvertRelativePathToFull(Output/UJaegerVisualComponent::ModelId(Model));
    IFileManager::Get().MakeDirectory(*Directory,true);
    struct FState
    {
        int32 Frame=0;
        FString Rows=TEXT("frame,time_s,active_ranged,requested_melee,deployment,retracting,switching,can_attack,phase,visible_parts,x,y,z\n");
        FTimerHandle Timer;
        TWeakObjectPtr<APacificCharacter> Pawn;
        TWeakObjectPtr<APlayerController> Controller;
        TWeakObjectPtr<ACameraActor> Camera;
    };
    const auto State=MakeShared<FState>();
    State->Pawn=Robot; State->Controller=PC; State->Camera=Camera;
    World->GetTimerManager().SetTimer(State->Timer,[State,Directory]()
    {
        auto* Pawn=State->Pawn.Get(); auto* Controller=State->Controller.Get(); auto* View=State->Camera.Get();
        if (!Pawn || !Controller || !View) return;
        if (State->Frame>=120)
        {
            FFileHelper::SaveStringToFile(State->Rows,*(Directory/TEXT("telemetry.csv")));
            Pawn->GetWorld()->GetTimerManager().ClearTimer(State->Timer);
            UE_LOG(LogTemp,Display,TEXT("WEAPON_AUDIT_COMPLETE %s 120 REAL_VIEWPORT"),*Directory);
            Controller->ConsoleCommand(TEXT("quit"));
            return;
        }
        if (State->Frame==24 || State->Frame==96) Pawn->SetCombatMode(false);
        if (State->Frame==60) Pawn->SetCombatMode(true);
        Pawn->SetDrive(FVector2D::ZeroVector);
        Pawn->SetTrigger(false);
        auto* Visual=Pawn->GetJaegerVisual();
        const FBox Box=Visual->Bounds.GetBox();
        const FVector Center=Box.GetCenter();
        const float HalfHeight=FMath::Max(240.f,Box.GetExtent().Z);
        const float Angle=FMath::DegreesToRadians(45.f+30.f*State->Frame/119.f);
        const FVector CameraLocation=Center+FVector(FMath::Cos(Angle),FMath::Sin(Angle),.15f)*HalfHeight*3.3f;
        View->SetActorLocationAndRotation(CameraLocation,(Center-CameraLocation).Rotation());
        Controller->SetViewTarget(View);
        TArray<UStaticMeshComponent*> Parts; Pawn->GetComponents(Parts);
        int32 Visible=0;
        for (const auto* Part:Parts) if (Part && Part->IsVisible()) ++Visible;
        const FVector Position=Pawn->GetActorLocation();
        State->Rows+=FString::Printf(TEXT("%d,%.4f,%d,%d,%.5f,%d,%d,%d,%d,%d,%.3f,%.3f,%.3f\n"),
            State->Frame,State->Frame/12.f,Visual->IsRanged(),Visual->IsMeleeRequested(),Visual->GetWeaponDeployment(),
            Visual->IsRetractingWeapon(),Visual->IsSwitchingWeapon(),Visual->CanAttack(),int32(Visual->GetWeaponPhase()),Visible,
            Position.X,Position.Y,Position.Z);
        FScreenshotRequest::RequestScreenshot(Directory/FString::Printf(TEXT("frame-%05d.png"),State->Frame),false,false);
        ++State->Frame;
    },1.f/12.f,true,4.f);
}
FAutoConsoleCommandWithWorld WeaponAuditCommand(TEXT("WeaponVisualAudit"),
    TEXT("Capture ten seconds of real viewport weapon mode changes (WeaponAuditModel=0..6) and quit."),
    FConsoleCommandWithWorldDelegate::CreateStatic(&StartWeaponVisualAudit));
}
#endif
