#pragma once
#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "DuelPlayerController.generated.h"
UCLASS()
class PACI1_API ADuelPlayerController : public APlayerController
{
    GENERATED_BODY()
public:
    virtual void PlayerTick(float DeltaTime) override;
protected:
    virtual void BeginPlay() override;
    virtual void SetupInputComponent() override;
private:
    void Attack();
    void Restart();
    void PointerPressed();
    bool TouchWasDown[10] = {};
};
