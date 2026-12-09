#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/Controller.h"
#include "CombatRules.h"
#include "DuelFighter.generated.h"

class UCapsuleComponent;
class UFloatingPawnMovement;
class UStaticMeshComponent;
class UMaterialInterface;
class UStaticMesh;

// FloatingPawnMovement requires a controller even when steering is handled by the pawn.
UCLASS()
class PACI1_API ADuelEnemyController : public AController
{
    GENERATED_BODY()
};

UCLASS()
class PACI1_API ADuelFighter : public APawn
{
    GENERATED_BODY()
public:
    ADuelFighter();
    virtual void Tick(float DeltaSeconds) override;
    virtual UPawnMovementComponent* GetMovementComponent() const override;
    void Configure(bool bAsMonster);
    void TryStrike();
    void ResetFighter(const FVector& Position);
    bool IsDuelActive() const;
    bool IsMonster() const { return bMonster; }
    bool IsWindingUp() const { return StrikeTime >= 0.; }
    float GetStrikeProgress() const;
    const FDuelVitals& GetVitals() const { return Vitals; }
    void ReceiveStrike(float Amount);
    UPROPERTY() TObjectPtr<ADuelFighter> Opponent;
protected:
    virtual void BeginPlay() override;
private:
    UPROPERTY() TObjectPtr<UCapsuleComponent> Capsule;
    UPROPERTY() TObjectPtr<UFloatingPawnMovement> Movement;
    UPROPERTY() TObjectPtr<USceneComponent> Model;
    UPROPERTY() TObjectPtr<USceneComponent> StrikePivot;
    UPROPERTY() TObjectPtr<UStaticMesh> Cube;
    UPROPERTY() TObjectPtr<UStaticMesh> Sphere;
    UPROPERTY() TObjectPtr<UStaticMesh> Cone;
    UPROPERTY() TObjectPtr<UMaterialInterface> BaseMaterial;
    UStaticMeshComponent* AddPart(const TCHAR* Name, UStaticMesh* Mesh, FVector Location, FVector Scale,
        FLinearColor Color, USceneComponent* Parent = nullptr, FRotator Rotation = FRotator::ZeroRotator);
    FDuelVitals Vitals;
    bool bMonster = false;
    bool bConfigured = false;
    double StrikeTime = -1.;
    double StrikeStarted = 0.;
    float HitFlash = 0.f;
};
