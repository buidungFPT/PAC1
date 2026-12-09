#if WITH_DEV_AUTOMATION_TESTS
#include "../PacificCharacter.h"
#include "../JaegerVisualComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerInput.h"
#include "HAL/IConsoleManager.h"
#include "HAL/FileManager.h"
#include "InputCoreTypes.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "UnrealClient.h"

namespace
{
// Run with -game -ExecCmds=JaegerVisualAudit. Screenshots come from the game
// viewport, so desktop focus and other applications cannot contaminate evidence.
// Actions go through the character/visual API, never through injected mouse or
// key events: an injected click becomes a touch at the real cursor position and
// can hit the HUD model-cycle arrows, which silently swapped mechas mid-audit.
enum class EAuditAction { Select, Capture, Walk, Run, WalkMode, Stop, Ranged, Melee, TriggerOn, TriggerOff, HitChest, HitHead, Death };
struct FAuditStep { EAuditAction Action; float Wait; const TCHAR* Label; };

TArray<FAuditStep> StepsFor(bool bRanged)
{
    TArray<FAuditStep> Steps = {
        {EAuditAction::Select, 2.5f, nullptr},
        {EAuditAction::Capture, .5f, TEXT("idle")},
        {EAuditAction::Walk, 1.5f, nullptr},
        {EAuditAction::Capture, .3f, TEXT("walk")}};
    // The requested six states/model plus two fire shots total 38. Two run
    // shots exercise the new locomotion and make the audit exactly 40 captures.
    if (bRanged)
        Steps.Append({
            {EAuditAction::Run, 3.f, nullptr},
            {EAuditAction::Capture, .3f, TEXT("run")},
            {EAuditAction::WalkMode, .1f, nullptr}});
    Steps.Add({EAuditAction::Stop, 2.f, nullptr});
    if (bRanged)
        Steps.Append({
            {EAuditAction::Ranged, 1.2f, nullptr},
            {EAuditAction::TriggerOn, .9f, nullptr},
            {EAuditAction::Capture, .3f, TEXT("fire")},
            {EAuditAction::TriggerOff, 1.f, nullptr}});
    Steps.Append({
        {EAuditAction::Melee, 1.2f, nullptr},
        {EAuditAction::TriggerOn, .1f, nullptr},
        {EAuditAction::TriggerOff, .3f, nullptr},
        {EAuditAction::Capture, 1.4f, TEXT("melee")},
        {EAuditAction::HitChest, .35f, nullptr},
        {EAuditAction::Capture, 1.2f, TEXT("hitchest")},
        {EAuditAction::HitHead, .35f, nullptr},
        {EAuditAction::Capture, 1.2f, TEXT("hithead")},
        {EAuditAction::Death, 3.5f, nullptr},
        {EAuditAction::Capture, .5f, TEXT("death")}});
    return Steps;
}

struct FAuditState
{
    int32 Index = 0;
    int32 Step = 0;
    int32 Captures = 0;
    int32 Mismatches = 0;
    TArray<FAuditStep> Steps;
    FTimerHandle Timer;
    FVector Start;
    FString Directory;
    TWeakObjectPtr<APacificCharacter> Robot;
    TWeakObjectPtr<APlayerController> Controller;
};

void RunAuditStep(TSharedRef<FAuditState> State)
{
    APacificCharacter* Pawn = State->Robot.Get();
    APlayerController* PC = State->Controller.Get();
    if (!Pawn || !PC) return;
    UWorld* World = Pawn->GetWorld();
    UJaegerVisualComponent* Visual = Pawn->GetJaegerVisual();
    if (State->Step == 0)
        State->Steps = StepsFor(JaegerWeapons::SupportsCombatModes(State->Index));
    const FAuditStep Step = State->Steps[State->Step];
    switch (Step.Action)
    {
    case EAuditAction::Select:
        Pawn->SetVerificationDrive(FVector2D::ZeroVector);
        Pawn->SetVerificationRun(false);
        Pawn->SetVerificationTrigger(false);
        Pawn->TeleportTo(State->Start, FRotator::ZeroRotator);
        PC->SetControlRotation(FRotator(-4, 0, 0));
        Pawn->SelectJaeger(State->Index);
        break;
    case EAuditAction::Capture:
    {
        // Evidence must show the mecha it is named after; re-select instead of saving a wrong frame.
        if (Visual->GetModelIndex() != State->Index)
        {
            ++State->Mismatches;
            UE_LOG(LogTemp, Warning, TEXT("JAEGER_VISUAL_MISMATCH expected=%s actual=%s step=%s"),
                UJaegerVisualComponent::ModelId(State->Index), *Visual->GetModelName(), Step.Label);
            Pawn->SelectJaeger(State->Index);
            break;
        }
        const FString Path = State->Directory / FString::Printf(TEXT("%s-%s.png"), UJaegerVisualComponent::ModelId(State->Index), Step.Label);
        FScreenshotRequest::RequestScreenshot(Path, true, false);
        ++State->Captures;
        UE_LOG(LogTemp, Display, TEXT("JAEGER_VISUAL_CAPTURE %s model=%s clip=%d"), *Path, *Visual->GetModelName(), Visual->IsClipPlaying() ? 1 : 0);
        break;
    }
    case EAuditAction::Walk: Pawn->SetVerificationDrive(FVector2D(0, 1)); break;
    case EAuditAction::Run: Pawn->SetVerificationRun(true); break;
    case EAuditAction::WalkMode: Pawn->SetVerificationRun(false); break;
    case EAuditAction::Stop: Pawn->SetVerificationDrive(FVector2D::ZeroVector); break;
    case EAuditAction::Ranged: Pawn->SetCombatMode(true); break;
    case EAuditAction::Melee: Pawn->SetCombatMode(false); break;
    case EAuditAction::TriggerOn: Pawn->SetVerificationTrigger(true); break;
    case EAuditAction::TriggerOff: Pawn->SetVerificationTrigger(false); break;
    case EAuditAction::HitChest: Visual->PlayClip(EJaegerClip::HitChest); break;
    case EAuditAction::HitHead: Visual->PlayClip(EJaegerClip::HitHead); break;
    case EAuditAction::Death: Visual->PlayClip(EJaegerClip::Death); break;
    }
    if (++State->Step == State->Steps.Num())
    {
        State->Step = 0;
        if (++State->Index == UJaegerVisualComponent::ModelCount)
        {
            UE_LOG(LogTemp, Display, TEXT("JAEGER_VISUAL_AUDIT_COMPLETE models=%d captures=%d mismatches=%d"),
                UJaegerVisualComponent::ModelCount, State->Captures, State->Mismatches);
            PC->ConsoleCommand(TEXT("quit"));
            return;
        }
    }
    World->GetTimerManager().SetTimer(State->Timer, [State]() { RunAuditStep(State); }, Step.Wait, false);
}

void StartJaegerAudit(UWorld* World)
{
    if (!World || !World->IsGameWorld()) return;
    APlayerController* Controller = World->GetFirstPlayerController();
    APacificCharacter* Robot = Controller ? Cast<APacificCharacter>(Controller->GetPawn()) : nullptr;
    if (!Robot) return;
    Robot->SetVerificationInputLocked(true);
    const auto State = MakeShared<FAuditState>();
    State->Start = Robot->GetActorLocation();
    State->Robot = Robot;
    State->Controller = Controller;
    State->Directory = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Verification/Mechs"));
    IFileManager::Get().MakeDirectory(*State->Directory, true);
    World->GetTimerManager().SetTimer(State->Timer, [State]() { RunAuditStep(State); }, 4.f, false);
}
FAutoConsoleCommandWithWorld AuditCommand(TEXT("JaegerVisualAudit"),
    TEXT("Capture every mecha idle, walking, firing (ranged mechas), melee, hit and death, then quit."),
    FConsoleCommandWithWorldDelegate::CreateStatic(&StartJaegerAudit));
}
#endif
