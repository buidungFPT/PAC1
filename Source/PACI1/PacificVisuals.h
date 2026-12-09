#pragma once
#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"

inline UStaticMeshComponent* MechPart(AActor* Owner, const TCHAR* Name, USceneComponent* Parent,
    FVector Position, FVector Size, const TCHAR* Material = TEXT("M_Dark"), const TCHAR* Shape = TEXT("Cube"))
{
    auto* Part = Owner->CreateDefaultSubobject<UStaticMeshComponent>(FName(Name));
    Part->SetupAttachment(Parent);
    Part->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"), Shape, Shape)));
    Part->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Materials/%s.%s"), Material, Material)));
    Part->SetRelativeLocation(Position);
    Part->SetRelativeScale3D(Size);
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    return Part;
}
