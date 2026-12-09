#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/SaveGame.h"
#include "GameFramework/Character.h"
#include "GameFramework/Actor.h"
#include "../PacificCharacter.h"
#include "../PacificController.h"
#include "GameFramework/HUD.h"
#include "CampaignRules.h"
#include "CampaignGameMode.generated.h"

UCLASS()
class PACI1_API UCampaignSave : public USaveGame
{
    GENERATED_BODY()
public:
    UPROPERTY() FString Mission;
    UPROPERTY() int32 Stage = 0;
    UPROPERTY() int32 Completed = 0;
};

UCLASS()
class PACI1_API ACampaignMech : public APacificCharacter
{
    GENERATED_BODY()
public:
    virtual float TakeDamage(float Amount, const FDamageEvent& Event, AController* Instigator, AActor* Causer) override;
private:
    int32 HitCount = 0; // alternates chest/head hit clips
};

UCLASS()
class PACI1_API ACampaignCivilian : public ACharacter
{
    GENERATED_BODY()
public:
    ACampaignCivilian();
    virtual float TakeDamage(float Amount, const FDamageEvent& Event, AController* Instigator, AActor* Causer) override;
};

UCLASS()
class PACI1_API ACampaignEnemy : public AActor
{
    GENERATED_BODY()
public:
    ACampaignEnemy();
    virtual void Tick(float DeltaSeconds) override;
    virtual float TakeDamage(float Amount, const FDamageEvent& Event, AController* Instigator, AActor* Causer) override;
    void Configure(FName Kind, bool bCanDie = true);
    FName Species;
    float Health = 240.f;
    bool bVulnerable = true;
private:
    float AttackClock = 0;
    UPROPERTY() TObjectPtr<class UCapsuleComponent> Collision;
};

UCLASS()
class PACI1_API ACampaignController : public APlayerController
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void SetupInputComponent() override;
    virtual void FlushPressedKeys() override;
    virtual void PlayerTick(float DeltaSeconds) override;
private:
    PacificControls::TouchState CampaignTouch;
    FDelegateHandle DeactivateHandle;
    FDelegateHandle BackgroundHandle;
    void TouchBegin(ETouchIndex::Type Finger, FVector Position);
    void TouchMove(ETouchIndex::Type Finger, FVector Position);
    void TouchEnd(ETouchIndex::Type Finger, FVector Position);
};

UCLASS()
class PACI1_API ACampaignHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};

UCLASS()
class PACI1_API ACampaignGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ACampaignGameMode();
    virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    void Interact();
    void Melee();
    void Retry();
    void SelectMission(int32 Direction);
    void EnemyDefeated(ACampaignEnemy* Enemy);
    void Hurt(float Amount);
    void SaveCheckpoint();
    FString Objective() const;
    FString Title() const;
    FVector Destination() const;
    bool IsHuman() const;
    bool IsFinal() const;
    bool IsFailed() const { return bFailed; }
    bool IsComplete() const { return bComplete; }
    float Integrity() const { return Health / 100.f; }
    int32 MissionIndex = 0;
    CampaignRules::State MissionState;
    static constexpr int32 MissionCount = 9;
    static const TCHAR* MapId(int32 Index);
private:
    void SetUpStage(bool bRestorePlayer = false);
    void Advance(CampaignRules::Event Event);
    void Finish();
    void SpawnEnemy(FName Species, FVector Position, bool bVulnerable = true);
    FVector Marker(const TCHAR* Label, FVector Fallback) const;
    void OpenMission(int32 Index, bool bResume);
    int32 LocalStage = 0;
    int32 CompletedMask = 0;
    bool bResumeRequested = false;
    bool bFailed = false;
    bool bComplete = false;
    float Health = 100.f;
    float MeleeCooldown = 0.f;
    FString CheckpointSlot = TEXT("Campaign");
    UPROPERTY() TArray<TObjectPtr<ACampaignEnemy>> Enemies;
    UPROPERTY() TObjectPtr<APacificCharacter> Anvil;
};
