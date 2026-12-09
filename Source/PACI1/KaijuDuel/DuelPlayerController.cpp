#include "DuelPlayerController.h"
#include "DuelFighter.h"
#include "DuelGameMode.h"
#include "DuelHUD.h"
#include "Engine/World.h"
#include "Components/InputComponent.h"
#include "InputCoreTypes.h"

void ADuelPlayerController::BeginPlay()
{
    Super::BeginPlay();
    bShowMouseCursor = true;
    FInputModeGameAndUI Mode;
    Mode.SetHideCursorDuringCapture(false);
    SetInputMode(Mode);
}
void ADuelPlayerController::SetupInputComponent()
{
    Super::SetupInputComponent();
    InputComponent->BindKey(EKeys::SpaceBar, IE_Pressed, this, &ADuelPlayerController::Attack);
    InputComponent->BindKey(EKeys::LeftMouseButton, IE_Pressed, this, &ADuelPlayerController::PointerPressed);
    InputComponent->BindKey(EKeys::Gamepad_FaceButton_Bottom, IE_Pressed, this, &ADuelPlayerController::Attack);
    InputComponent->BindKey(EKeys::R, IE_Pressed, this, &ADuelPlayerController::Restart);
}
void ADuelPlayerController::Attack() { if (auto* Fighter = Cast<ADuelFighter>(GetPawn())) Fighter->TryStrike(); }
void ADuelPlayerController::Restart() { if (auto* Mode = GetWorld()->GetAuthGameMode<ADuelGameMode>()) Mode->ResetDuel(); }
void ADuelPlayerController::PointerPressed()
{
    float X=0, Y=0; GetMousePosition(X,Y);
    auto* HUD = Cast<ADuelHUD>(GetHUD());
    const int32 Control = HUD ? HUD->GetControlAt({X,Y}) : 0;
    if (Control == 6) Restart();
    else if (Control == 0 || Control == 5) Attack();
}
void ADuelPlayerController::PlayerTick(float DeltaTime)
{
    Super::PlayerTick(DeltaTime);
    auto* Fighter = Cast<ADuelFighter>(GetPawn());
    if (!Fighter) return;
    FVector2D Direction = FVector2D::ZeroVector;
    Direction.X = float(IsInputKeyDown(EKeys::D) || IsInputKeyDown(EKeys::Right)) - float(IsInputKeyDown(EKeys::A) || IsInputKeyDown(EKeys::Left));
    Direction.Y = float(IsInputKeyDown(EKeys::W) || IsInputKeyDown(EKeys::Up)) - float(IsInputKeyDown(EKeys::S) || IsInputKeyDown(EKeys::Down));
    Direction.X += GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
    Direction.Y += GetInputAnalogKeyState(EKeys::Gamepad_LeftY);
    auto* HUD = Cast<ADuelHUD>(GetHUD());
    auto ApplyControl = [&](int32 Control, bool bNewPress)
    {
        if (Control == 1) Direction.Y += 1;
        if (Control == 2) Direction.Y -= 1;
        if (Control == 3) Direction.X -= 1;
        if (Control == 4) Direction.X += 1;
        if (bNewPress && Control == 5) Attack();
        if (bNewPress && Control == 6) Restart();
    };
    if (HUD)
    {
        for (int32 I=0; I<10; ++I)
        {
            float X=0,Y=0; bool bDown=false;
            GetInputTouchState(static_cast<ETouchIndex::Type>(I), X,Y,bDown);
            if (bDown) ApplyControl(HUD->GetControlAt({X,Y}), !TouchWasDown[I]);
            TouchWasDown[I] = bDown;
        }
        if (IsInputKeyDown(EKeys::LeftMouseButton))
        {
            float X=0,Y=0; GetMousePosition(X,Y);
            ApplyControl(HUD->GetControlAt({X,Y}), false);
        }
    }
    if (!Fighter->IsDuelActive()) return;
    if (Direction.SizeSquared() > 1.f) Direction.Normalize();
    const FRotator CameraYaw(0,-35,0);
    Fighter->AddMovementInput(CameraYaw.Vector(), Direction.Y);
    Fighter->AddMovementInput(FRotationMatrix(CameraYaw).GetUnitAxis(EAxis::Y), Direction.X);
    if (Fighter->Opponent && !Fighter->IsWindingUp())
        Fighter->SetActorRotation((Fighter->Opponent->GetActorLocation()-Fighter->GetActorLocation()).GetSafeNormal2D().Rotation());
}
