#if WITH_DEV_AUTOMATION_TESTS
#include "../PacificCharacter.h"
#include "../JaegerVisualComponent.h"
#include "../JaegerDynamics.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerInput.h"
#include "HAL/IConsoleManager.h"
#include "HAL/FileManager.h"
#include "InputCoreTypes.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "TimerManager.h"
#include "UnrealClient.h"

namespace
{
// Opt-in deterministic visual evidence. Normal play never executes this harness.
// -UseFixedTimeStep -FPS=24 -ExecCmds=HeavyLocomotionAudit -Jaeger=0
void StartHeavyAudit(UWorld* World)
{
    APlayerController* PC = World && World->IsGameWorld() ? World->GetFirstPlayerController() : nullptr;
    APacificCharacter* Robot = PC ? Cast<APacificCharacter>(PC->GetPawn()) : nullptr;
    if (!Robot) return;
    Robot->SetVerificationInputLocked(true);
    const bool bRunAudit = FParse::Param(FCommandLine::Get(), TEXT("RunLocomotionAudit"));
    struct FRecording
    {
        int32 Frame = 0;
        int32 Shot = 0;
        int32 Segment = -1;
        FTimerHandle Timer;
        FString Csv = TEXT("seconds,x_cm,y_cm,speed_cm_s,yaw_deg,run_requested,walk_cm_s\n");
        TWeakObjectPtr<APacificCharacter> Pawn;
        TWeakObjectPtr<APlayerController> Controller;
        TWeakObjectPtr<ACameraActor> Camera;
    };
    const auto State = MakeShared<FRecording>();
    State->Pawn = Robot;
    State->Controller = PC;
    State->Camera = World->SpawnActor<ACameraActor>();
    if (!State->Camera.IsValid()) return;
    State->Camera->GetCameraComponent()->FieldOfView = 48;
    State->Camera->GetCameraComponent()->bConstrainAspectRatio = false;
    PC->SetViewTarget(State->Camera.Get());
    if (PC->GetHUD()) PC->GetHUD()->bShowHUD = false;
    Robot->TeleportTo(FVector(-1500, 0, 280), FRotator::ZeroRotator);
    PC->SetControlRotation(FRotator::ZeroRotator);
    Robot->GetCharacterMovement()->StopMovementImmediately();
    FString Output = FPaths::ProjectSavedDir() / TEXT("Verification/HeavyLocomotion/Final");
    FParse::Value(FCommandLine::Get(), TEXT("LocomotionOutput="), Output);
    const FString Directory = FPaths::ConvertRelativePathToFull(Output /
        UJaegerVisualComponent::ModelId(Robot->GetJaegerVisual()->GetModelIndex()));
    IFileManager::Get().MakeDirectory(*Directory, true);
    World->GetTimerManager().SetTimer(State->Timer, [State, Directory, bRunAudit]()
    {
        APacificCharacter* Pawn = State->Pawn.Get();
        APlayerController* Controller = State->Controller.Get();
        ACameraActor* Camera = State->Camera.Get();
        if (!Pawn || !Controller || !Camera) return;
        const float Time = State->Frame/24.f;
        const int32 Segment = bRunAudit
            ? (Time < 2 ? 0 : Time < 5 ? 1 : Time < 13 ? 2 : Time < 17 ? 3 : Time < 21 ? 4 : Time < 25 ? 5 : 6)
            : (Time < 2 ? 0 : Time < 7 ? 1 : Time < 10 ? 2 : Time < 14 ? 3
                : Time < 17 ? 4 : Time < 21 ? 5 : Time < 24 ? 6 : 7);
        if (Segment != State->Segment)
        {
            // Synthetic OS key state can be flushed by unrelated desktop focus.
            // Inject only locomotion intent; the actual movement physics still runs.
            if (bRunAudit)
            {
                Pawn->SetVerificationDrive(Segment != 0 && Segment != 5 ? FVector2D(0,1) : FVector2D::ZeroVector);
                Pawn->SetVerificationRun(Segment == 2 || Segment == 3 || Segment == 6);
                if (Segment == 3) Controller->SetControlRotation(FRotator(0, 35, 0));
            }
            else
            {
                Pawn->SetVerificationDrive(Segment == 1 ? FVector2D(0,1) : Segment == 3 ? FVector2D(-1,0)
                    : Segment == 5 ? FVector2D(0,-1) : FVector2D::ZeroVector);
                if (Segment == 7) Controller->SetControlRotation(FRotator(0, 110, 0));
            }
            UE_LOG(LogTemp, Display, TEXT("HEAVY_AUDIT_SEGMENT %d time=%.2f"), Segment, Time);
            State->Segment = Segment;
        }
        const FVector Location = Pawn->GetActorLocation();
        const FVector Offset = Time < 14 ? FVector(950,-1150,180) : FVector(1300,-300,160);
        Camera->SetActorLocation(Location+Offset);
        Camera->SetActorRotation((Location+FVector(0,0,0)-Camera->GetActorLocation()).Rotation());
        State->Csv += FString::Printf(TEXT("%.4f,%.4f,%.4f,%.4f,%.4f,%d,%.4f\n"), Time, Location.X, Location.Y,
            Pawn->GetVelocity().Size2D(), Pawn->GetActorRotation().Yaw, Pawn->IsRunningRequested() ? 1 : 0,
            JaegerDynamics::ModelProfile(Pawn->GetJaegerVisual()->GetModelIndex()).maxSpeed);
        if ((State->Frame % 2) == 0)
        {
            const FString Path = Directory / FString::Printf(TEXT("frame-%05d.png"), State->Shot++);
            FScreenshotRequest::RequestScreenshot(Path, false, false);
        }
        if (++State->Frame >= 28*24)
        {
            FFileHelper::SaveStringToFile(State->Csv, *(Directory/TEXT("telemetry.csv")));
            UE_LOG(LogTemp, Display, TEXT("HEAVY_AUDIT_COMPLETE frames=%d path=%s"), State->Shot, *Directory);
            // Clearing a running timer may destroy its captured State/Directory.
            // Consume captures first, then use only locals after ClearTimer.
            FTimerHandle Handle = State->Timer;
            Pawn->GetWorld()->GetTimerManager().ClearTimer(Handle);
            Controller->ConsoleCommand(TEXT("quit"));
        }
    }, 1.f/24, true, 3.f);
}
FAutoConsoleCommandWithWorld HeavyCommand(TEXT("HeavyLocomotionAudit"),
    TEXT("Record weighted start/walk/brake/strafe/reverse/turn, then quit. Development only."),
    FConsoleCommandWithWorldDelegate::CreateStatic(&StartHeavyAudit));
}
#endif
