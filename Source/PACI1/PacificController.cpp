#include "PacificController.h"
#include "PacificCharacter.h"
#include "JaegerMotion.h"
#include "Components/InputComponent.h"
#include "GameFramework/PlayerInput.h"
#include "InputCoreTypes.h"
#include "Misc/CoreDelegates.h"

void APacificController::BeginPlay()
{
    Super::BeginPlay();
    bShowMouseCursor = false;
    bEnableTouchEvents = true;
    SetInputMode(FInputModeGameOnly());
    DeactivateHandle = FCoreDelegates::ApplicationWillDeactivateDelegate.AddUObject(this, &APacificController::ClearControls);
    BackgroundHandle = FCoreDelegates::ApplicationWillEnterBackgroundDelegate.AddUObject(this, &APacificController::ClearControls);
    SetControlRotation(FRotator(-4, 0, 0));
}
void APacificController::EndPlay(const EEndPlayReason::Type Reason)
{
    FCoreDelegates::ApplicationWillDeactivateDelegate.Remove(DeactivateHandle);
    FCoreDelegates::ApplicationWillEnterBackgroundDelegate.Remove(BackgroundHandle);
    Super::EndPlay(Reason);
}
void APacificController::SetupInputComponent()
{
    Super::SetupInputComponent();
    InputComponent->BindTouch(IE_Pressed, this, &APacificController::TouchBegin);
    InputComponent->BindTouch(IE_Repeat, this, &APacificController::TouchMove);
    InputComponent->BindTouch(IE_Released, this, &APacificController::TouchEnd);
}
void APacificController::TouchBegin(ETouchIndex::Type Finger, FVector Position)
{
#if WITH_DEV_AUTOMATION_TESTS
    if (const auto* Robot = Cast<APacificCharacter>(GetPawn()); Robot && Robot->IsVerificationInputLocked()) return;
#endif
    int32 Width, Height;
    GetViewportSize(Width, Height);
    if (Position.X >= Width*.035f && Position.X <= Width*.40f &&
        Position.Y >= Height*.245f && Position.Y <= Height*.355f)
    {
        if (auto* Robot = Cast<APacificCharacter>(GetPawn())) Robot->ToggleWeaponMode();
        return;
    }
    const int32 Direction = JaegerMotion::SelectionDirection(Position.X, Position.Y, Width, Height);
    if (Direction != 0)
    {
        if (auto* Robot = Cast<APacificCharacter>(GetPawn())) Robot->CycleJaeger(Direction);
        return;
    }
    Touch.Begin(static_cast<int>(Finger), {Position.X, Position.Y}, Width, Height);
}
void APacificController::TouchMove(ETouchIndex::Type Finger, FVector Position)
{
    int32 Width, Height;
    GetViewportSize(Width, Height);
    Touch.Move(static_cast<int>(Finger), {Position.X, Position.Y}, Height);
}
void APacificController::TouchEnd(ETouchIndex::Type Finger, FVector Position)
{
    Touch.End(static_cast<int>(Finger));
}
void APacificController::ClearControls()
{
    FlushPressedKeys();
}
void APacificController::FlushPressedKeys()
{
    Super::FlushPressedKeys();
    Touch.Reset();
    if (auto* Robot = Cast<APacificCharacter>(GetPawn()))
    {
        Robot->SetDrive(FVector2D::ZeroVector);
        Robot->SetTrigger(false);
        Robot->SetRunning(false);
    }
}
void APacificController::PlayerTick(float DeltaTime)
{
    Super::PlayerTick(DeltaTime);
    auto* Robot = Cast<APacificCharacter>(GetPawn());
    if (!Robot) return;
#if WITH_DEV_AUTOMATION_TESTS
    if (Robot->IsVerificationInputLocked()) return;
#endif
    if (WasInputKeyJustPressed(EKeys::V)) Robot->ToggleWeaponMode();
    if (WasInputKeyJustPressed(EKeys::Z)) Robot->SetCombatMode(false);
    if (WasInputKeyJustPressed(EKeys::X)) Robot->SetCombatMode(true);
    if (WasInputKeyJustPressed(EKeys::Q)) Robot->CycleJaeger(-1);
    if (WasInputKeyJustPressed(EKeys::E)) Robot->CycleJaeger(1);
    const FKey NumberKeys[] = {EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four,
        EKeys::Five, EKeys::Six};
    for (int32 Index = 0; Index < 6; ++Index)
        if (WasInputKeyJustPressed(NumberKeys[Index])) Robot->SelectJaeger(Index);
    FVector2D Movement(Touch.Stick.x, -Touch.Stick.y);
    Movement.X += static_cast<float>(IsInputKeyDown(EKeys::D)) - static_cast<float>(IsInputKeyDown(EKeys::A));
    Movement.Y += static_cast<float>(IsInputKeyDown(EKeys::W)) - static_cast<float>(IsInputKeyDown(EKeys::S));
    Robot->SetDrive((Movement.SizeSquared() > 1 ? Movement.GetSafeNormal() : Movement));
    Robot->SetRunning(Touch.IsRunning() || IsInputKeyDown(EKeys::LeftShift) || IsInputKeyDown(EKeys::RightShift));
    Robot->SetTrigger(Touch.IsFiring() || IsInputKeyDown(EKeys::LeftMouseButton));

    const auto Look = Touch.ConsumeLook();
    float MouseX = 0, MouseY = 0;
    GetInputMouseDelta(MouseX, MouseY);
    FRotator Rotation = GetControlRotation();
    Rotation.Yaw += Look.x + MouseX * .13f;
    Rotation.Pitch = FMath::Clamp(FRotator::NormalizeAxis(Rotation.Pitch) - Look.y + MouseY * .11f, -35.f, 24.f);
    Rotation.Roll = 0;
    SetControlRotation(Rotation);
    if (WasInputKeyJustPressed(EKeys::Escape)) ConsoleCommand(TEXT("quit"));
}
