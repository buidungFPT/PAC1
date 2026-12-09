#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "CombatRules.h"
#include "DuelGameMode.generated.h"
class ADuelFighter;
class UStaticMesh;
class UMaterialInterface;
UCLASS()
class PACI1_API ADuelGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ADuelGameMode();
    virtual void StartPlay() override;
    void ResetDuel();
    EDuelResult GetResult() const;
    UPROPERTY() TObjectPtr<ADuelFighter> Jaeger;
    UPROPERTY() TObjectPtr<ADuelFighter> Monster;
private:
    void BuildArena();
    UPROPERTY() TObjectPtr<UStaticMesh> ArenaCube;
    UPROPERTY() TObjectPtr<UMaterialInterface> ArenaMaterial;
};
