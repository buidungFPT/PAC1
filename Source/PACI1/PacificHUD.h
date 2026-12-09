#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "PacificHUD.generated.h"

UCLASS()
class PACI1_API APacificHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
private:
    void Ring(FVector2D Center, float Radius, FLinearColor Color, float Thickness = 2);
};
