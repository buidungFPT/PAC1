#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "DuelHUD.generated.h"
UCLASS()
class PACI1_API ADuelHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
    // Logical 1600x900 layout, letterboxed to preserve touch target placement.
    int32 GetControlAt(FVector2D ScreenPosition) const;
private:
    float Scale = 1.f;
    FVector2D Offset = FVector2D::ZeroVector;
    void Box(float X, float Y, float W, float H, FLinearColor Color);
    void Text(const FString& Value, float X, float Y, float Size, FLinearColor Color);
    void HealthBar(const FString& Name, float Health, float MaxHealth, float X, FLinearColor Color);
};
