#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/GameModeBase.h"
#include "PacificArena.generated.h"

class USoundBase;

UCLASS()
class PACI1_API APacificTarget : public AActor
{
    GENERATED_BODY()
public:
    APacificTarget();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual float TakeDamage(float Amount, const FDamageEvent& Event, AController* Instigator, AActor* Causer) override;
    float GetHealthFraction() const { return Health / 240.f; }
    bool IsAlive() const { return Health > 0; }
private:
    void Respawn();
    float Health = 240;
    FTimerHandle RespawnTimer;
    UPROPERTY() TObjectPtr<USoundBase> ImpactSound;
    UPROPERTY() TObjectPtr<USoundBase> ExplosionSound;
};

UCLASS()
class PACI1_API APacificGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    APacificGameMode();
    virtual void BeginPlay() override;
};
