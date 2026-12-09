#pragma once
#include "CoreMinimal.h"
#include "JaegerWeapons.h"
#include "GameFramework/Actor.h"
#include "PacificEffects.generated.h"

class UStaticMeshComponent;
UCLASS()
class PACI1_API APacificEffect : public AActor
{
    GENERATED_BODY()
public:
    APacificEffect();
    static void Shot(UWorld* World, FVector Start, FVector End, FVector Normal, bool bHit);
    static void WeaponShot(UWorld* World, FVector Start, FVector End, FVector Normal, bool bHit, JaegerWeapons::Kind Kind, AActor* Source = nullptr, TFunction<void(AActor*)> OnImpact = {});
    static void WeaponContact(UWorld* World, FVector Position, JaegerWeapons::Kind Kind);
    static APacificEffect* WeaponTransform(UWorld* World, USceneComponent* Mount, FName Bone,
        FVector Position, FVector Direction, JaegerWeapons::Kind Kind, bool bDeploying);
    static void Explosion(UWorld* World, FVector Position);
    virtual void Tick(float DeltaTime) override;
private:
    UStaticMeshComponent* AddMesh(FVector Position, FVector Size, const TCHAR* Material, bool bSphere = false);
    void AddSparks(int32 Count, float Speed);
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Sparks;
    TArray<FVector> Velocities;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Beam;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Flash;
    JaegerWeapons::Kind WeaponKind = JaegerWeapons::Kind::None;
    FVector TravelStart = FVector::ZeroVector;
    FVector TravelEnd = FVector::ZeroVector;
    float TravelDuration = 0;
    TWeakObjectPtr<AActor> DamageSource;
    TFunction<void(AActor*)> ImpactCallback;
    float Age = 0;
    bool bExplosion = false;
    bool bWeaponTransform = false;
    TArray<FVector> TransformOffsets;
    bool bTransformDeploying = false;
};
