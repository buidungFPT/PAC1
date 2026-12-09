#pragma once
#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "ControlModel.h"
#include "PacificController.generated.h"

UCLASS()
class PACI1_API APacificController : public APlayerController
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void SetupInputComponent() override;
    virtual void PlayerTick(float DeltaTime) override;
    const PacificControls::TouchState& GetTouchControls() const { return Touch; }
    void ClearControls();
    virtual void FlushPressedKeys() override;
private:
    void TouchBegin(ETouchIndex::Type Finger, FVector Position);
    void TouchMove(ETouchIndex::Type Finger, FVector Position);
    void TouchEnd(ETouchIndex::Type Finger, FVector Position);
    PacificControls::TouchState Touch;
    FDelegateHandle DeactivateHandle;
    FDelegateHandle BackgroundHandle;
};
