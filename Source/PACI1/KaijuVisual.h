#pragma once
#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TimerManager.h"

// Procedural creature visuals built from engine basic shapes and the generated M_Creature
// material (tinted per part). No imported meshes: each species reads by silhouette.
// Built on a 1000 cm reference body facing +X with the feet on z=0, then scaled to Height.
// Species ids: Spearback, Thornmother, Skyrender, Tuskhound, Mudhide, Gloomcrawler, Sparkjaw
// (unknown ids get the generic body).
namespace CreatureVisual
{
struct FBuilder
{
    AActor* Owner;
    USceneComponent* Root;
    UMaterialInterface* Base = nullptr;
    TArray<TPair<FLinearColor, UMaterialInstanceDynamic*>> Materials;
    int32 Count = 0;

    UMaterialInterface* Tint(const FLinearColor& Color)
    {
        if (!Base) return nullptr;
        for (const auto& Entry : Materials) if (Entry.Key.Equals(Color, 0.001f)) return Entry.Value;
        auto* Material = UMaterialInstanceDynamic::Create(Base, Owner);
        Material->SetVectorParameterValue(TEXT("Tint"), Color);
        Materials.Emplace(Color, Material);
        return Material;
    }
    void Add(const TCHAR* Shape, FVector Position, FVector Scale, const FLinearColor& Color, FRotator Rotation = FRotator::ZeroRotator)
    {
        auto* Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"), Shape, Shape));
        if (!Mesh) return;
        auto* Part = NewObject<UStaticMeshComponent>(Owner, FName(*FString::Printf(TEXT("CreaturePart%d"), Count++)));
        Part->SetupAttachment(Root);
        Part->SetStaticMesh(Mesh);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetRelativeLocation(Position);
        Part->SetRelativeScale3D(Scale);
        Part->SetRelativeRotation(Rotation);
        if (auto* Material = Tint(Color)) Part->SetMaterial(0, Material);
        Part->RegisterComponent();
    }
    // Mirrored left/right pair along Y.
    void Pair(const TCHAR* Shape, FVector Position, FVector Scale, const FLinearColor& Color, FRotator Rotation = FRotator::ZeroRotator)
    {
        for (int32 Side : {-1, 1})
            Add(Shape, FVector(Position.X, Position.Y * Side, Position.Z), Scale, Color,
                FRotator(Rotation.Pitch, Rotation.Yaw * Side, Rotation.Roll * Side));
    }
};

inline void Build(FBuilder& B, const FString& Species)
{
    const FLinearColor Glow(.015f, 1.8f, 2.7f), Spark(2.4f, 1.6f, .1f);
    FLinearColor Skin(.055f, .085f, .095f), Bone(.32f, .28f, .17f);
    if (Species == TEXT("Thornmother")) { Skin = FLinearColor(.09f, .045f, .07f); Bone = FLinearColor(.4f, .3f, .22f); }
    else if (Species == TEXT("Skyrender")) { Skin = FLinearColor(.07f, .09f, .05f); Bone = FLinearColor(.45f, .4f, .2f); }
    else if (Species == TEXT("Tuskhound")) { Skin = FLinearColor(.11f, .07f, .045f); Bone = FLinearColor(.55f, .5f, .38f); }
    else if (Species == TEXT("Mudhide")) { Skin = FLinearColor(.09f, .08f, .055f); Bone = FLinearColor(.2f, .17f, .12f); }
    else if (Species == TEXT("Gloomcrawler")) { Skin = FLinearColor(.035f, .04f, .07f); Bone = FLinearColor(.25f, .2f, .3f); }
    else if (Species == TEXT("Sparkjaw")) { Skin = FLinearColor(.04f, .07f, .1f); Bone = FLinearColor(.2f, .35f, .4f); }

    if (Species == TEXT("Tuskhound")) // low four-legged brute with forward tusks
    {
        B.Add(TEXT("Sphere"), FVector(0, 0, 420), FVector(5.4f, 3.4f, 3.2f), Skin);
        B.Add(TEXT("Sphere"), FVector(330, 0, 470), FVector(2.4f, 2.6f, 2.f), Skin);
        B.Pair(TEXT("Cone"), FVector(520, 90, 330), FVector(.35f, .35f, 2.4f), Bone, FRotator(-110, 0, 0));
        B.Pair(TEXT("Sphere"), FVector(420, 100, 540), FVector(.25f, .2f, .2f), Glow);
        for (float X : {-190.f, 200.f})
            B.Pair(TEXT("Cylinder"), FVector(X, 150, 150), FVector(.9f, .9f, 3.f), Skin);
        for (int32 I = 0; I < 5; ++I)
            B.Add(TEXT("Cone"), FVector(-200.f + I * 110.f, 0, 600.f), FVector(.4f, .4f, 1.f), Bone);
        B.Add(TEXT("Sphere"), FVector(-420, 0, 330), FVector(2.4f, .6f, .6f), Skin);
    }
    else if (Species == TEXT("Mudhide")) // squat armoured dome with a club tail
    {
        B.Add(TEXT("Sphere"), FVector(0, 0, 360), FVector(6.2f, 6.f, 4.2f), Skin);
        B.Add(TEXT("Sphere"), FVector(-30, 0, 480), FVector(5.2f, 5.f, 3.2f), Bone);
        B.Add(TEXT("Sphere"), FVector(330, 0, 320), FVector(1.8f, 1.8f, 1.5f), Skin);
        B.Pair(TEXT("Sphere"), FVector(420, 60, 370), FVector(.22f, .2f, .2f), Glow);
        B.Pair(TEXT("Cylinder"), FVector(120, 230, 130), FVector(1.5f, 1.5f, 2.6f), Skin);
        B.Pair(TEXT("Cylinder"), FVector(-160, 230, 130), FVector(1.5f, 1.5f, 2.6f), Skin);
        for (int32 I = 0; I < 3; ++I)
            B.Add(TEXT("Sphere"), FVector(-320.f - I * 160.f, 0, 260.f - I * 30.f), FVector(1.8f - I * .3f, .8f, .8f), Skin);
        B.Add(TEXT("Sphere"), FVector(-840, 0, 190), FVector(1.5f, 1.5f, 1.5f), Bone);
    }
    else if (Species == TEXT("Gloomcrawler")) // low many-legged crawler with pincers
    {
        B.Add(TEXT("Sphere"), FVector(0, 0, 260), FVector(4.2f, 3.2f, 2.f), Skin);
        B.Add(TEXT("Sphere"), FVector(280, 0, 280), FVector(1.8f, 2.f, 1.4f), Skin);
        for (int32 I = 0; I < 4; ++I)
            B.Pair(TEXT("Sphere"), FVector(360, 40.f + I * 40.f, 340.f + (I % 2) * 40.f), FVector(.16f, .16f, .16f), Glow);
        B.Pair(TEXT("Cone"), FVector(430, 140, 180), FVector(.5f, .5f, 2.4f), Bone, FRotator(-80, 12, 0));
        for (int32 I = 0; I < 3; ++I)
            B.Pair(TEXT("Cylinder"), FVector(-150.f + I * 150.f, 230, 140), FVector(.35f, .35f, 4.2f), Skin, FRotator(0, 0, 45));
        for (int32 I = 0; I < 4; ++I)
            B.Add(TEXT("Cone"), FVector(-100.f + I * 80.f, 0, 400.f), FVector(.35f, .35f, .9f), Bone);
    }
    else if (Species == TEXT("Sparkjaw")) // long eel body, wide jaw, glowing dorsal fins
    {
        B.Add(TEXT("Sphere"), FVector(0, 0, 520), FVector(6.f, 2.2f, 2.2f), Skin);
        B.Add(TEXT("Sphere"), FVector(360, 0, 560), FVector(2.2f, 2.4f, 1.6f), Skin);
        B.Add(TEXT("Cube"), FVector(520, 0, 620), FVector(1.2f, 1.7f, .22f), Bone, FRotator(-12, 0, 0));
        B.Add(TEXT("Cube"), FVector(520, 0, 470), FVector(1.2f, 1.7f, .22f), Bone, FRotator(14, 0, 0));
        B.Pair(TEXT("Sphere"), FVector(420, 90, 640), FVector(.24f, .24f, .24f), Spark);
        for (int32 I = 0; I < 6; ++I)
            B.Add(TEXT("Cone"), FVector(-220.f + I * 100.f, 0, 690.f), FVector(.25f, .8f, 1.2f), Spark);
        for (int32 I = 0; I < 4; ++I)
            B.Add(TEXT("Sphere"), FVector(-330.f - I * 150.f, 0, 520.f - I * 90.f), FVector(1.7f - I * .3f, .7f, .7f), Skin);
        B.Pair(TEXT("Cylinder"), FVector(120, 130, 250), FVector(.9f, .9f, 5.f), Skin);
    }
    else if (Species == TEXT("Skyrender")) // slim winged hunter with a hooked beak
    {
        B.Add(TEXT("Sphere"), FVector(0, 0, 560), FVector(3.2f, 2.4f, 4.f), Skin);
        B.Add(TEXT("Sphere"), FVector(170, 0, 840), FVector(1.6f, 1.2f, 1.2f), Skin);
        B.Add(TEXT("Cone"), FVector(330, 0, 830), FVector(.5f, .5f, 2.f), Bone, FRotator(-80, 0, 0));
        B.Pair(TEXT("Sphere"), FVector(250, 60, 880), FVector(.2f, .2f, .2f), Glow);
        B.Pair(TEXT("Cube"), FVector(-60, 720, 720), FVector(4.f, 7.f, .12f), Skin, FRotator(0, 22, 18));
        B.Pair(TEXT("Cylinder"), FVector(0, 80, 190), FVector(.7f, .7f, 3.8f), Skin);
        B.Pair(TEXT("Cone"), FVector(-60, 1250, 820), FVector(.3f, .3f, 1.2f), Bone, FRotator(0, 0, -80));
        for (int32 I = 0; I < 4; ++I)
            B.Add(TEXT("Sphere"), FVector(-210.f - I * 120.f, 0, 520.f - I * 40.f), FVector(1.4f - I * .25f, .6f, .6f), Skin);
    }
    else // Spearback, Thornmother and the generic body: upright biped
    {
        const bool bMother = Species == TEXT("Thornmother");
        B.Add(TEXT("Sphere"), FVector(0, 0, 560), FVector(4.1f, 3.5f, 5.f), Skin);
        B.Add(TEXT("Sphere"), FVector(190, 0, 790), FVector(2.8f, 2.2f, 1.7f), Skin);
        B.Pair(TEXT("Sphere"), FVector(315, 70, 820), FVector(.27f, .27f, .27f), Glow);
        B.Pair(TEXT("Cylinder"), FVector(0, 130, 190), FVector(1.5f, 1.5f, 3.8f), Skin);
        B.Pair(TEXT("Sphere"), FVector(110, 235, 590), FVector(1.4f, 1.4f, 4.f), Skin, FRotator(25, 0, 25));
        for (int32 I = 0; I < 6; ++I)
            B.Add(TEXT("Cone"), FVector(-100, 0, 800.f - I * 70.f), FVector(.9f, .9f, 2.f), Bone, FRotator(-45, 0, 0));
        const int32 Tails = bMother ? 3 : 1;
        for (int32 Tail = 0; Tail < Tails; ++Tail)
            for (int32 Segment = 0; Segment < 5; ++Segment)
                B.Add(TEXT("Sphere"), FVector(-230.f - Segment * 110.f, (Tail - (Tails - 1) * .5f) * (80.f + Segment * 45.f), 250.f - Segment * 18.f),
                    FVector(2.1f - Segment * .25f, .85f - Segment * .1f, .85f - Segment * .1f), Skin);
        if (Species == TEXT("Spearback")) // blade-shaped head
            B.Add(TEXT("Cone"), FVector(420, 0, 790), FVector(1.1f, 1.1f, 4.6f), Bone, FRotator(-90, 0, 0));
        else if (bMother) // paired horns and a crest
        {
            B.Pair(TEXT("Cone"), FVector(260, 80, 920), FVector(.6f, .6f, 2.6f), Bone, FRotator(-35, 0, 0));
            B.Add(TEXT("Cone"), FVector(180, 0, 980), FVector(.8f, .8f, 2.f), Bone);
        }
    }
}

// Idle bob and sway, animated on a light timer so it costs nothing per tick in the actor.
inline void Animate(AActor* Owner, USceneComponent* Root, float Floor, float Phase)
{
    if (!Owner->GetWorld()) return;
    const FRotator BaseRotation = Root->GetRelativeRotation();
    const float Scale = Root->GetRelativeScale3D().X;
    TWeakObjectPtr<USceneComponent> Weak(Root);
    FTimerHandle Handle;
    Owner->GetWorldTimerManager().SetTimer(Handle, FTimerDelegate::CreateWeakLambda(Owner, [Weak, Floor, Phase, Scale, BaseRotation]()
    {
        if (!Weak.IsValid() || !Weak->GetWorld()) return;
        const float Time = Weak->GetWorld()->GetTimeSeconds() * 2.1f + Phase;
        Weak->SetRelativeLocation(FVector(0, 0, Floor + FMath::Sin(Time) * 14.f * Scale));
        Weak->SetRelativeRotation(BaseRotation + FRotator(0, 0, FMath::Sin(Time * .5f) * 2.5f));
    }), 1.f / 30.f, true);
}
}

// Attaches the procedural creature as "KaijuVisual" (feet at Floor in the owner's local space,
// total height Height cm) and hides the owner's earlier static-mesh placeholders.
inline bool AttachKaijuVisual(AActor* Owner, const FString& Species, float Height, float Floor, float Yaw = 0)
{
    if (!Owner || !Owner->GetRootComponent()) return false;
    TInlineComponentArray<UStaticMeshComponent*> Placeholders(Owner);
    for (auto* Part : Placeholders) Part->SetVisibility(false);
    auto* Root = NewObject<USceneComponent>(Owner, TEXT("KaijuVisual"));
    Owner->AddInstanceComponent(Root);
    Root->SetupAttachment(Owner->GetRootComponent());
    Root->SetRelativeScale3D(FVector(Height / 1000.f));
    Root->SetRelativeLocation(FVector(0, 0, Floor));
    Root->SetRelativeRotation(FRotator(0, Yaw, 0));
    Root->RegisterComponent();
    CreatureVisual::FBuilder Builder{Owner, Root};
    Builder.Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Campaign/Materials/M_Creature.M_Creature"));
    if (!Builder.Base) UE_LOG(LogTemp, Warning, TEXT("M_Creature missing; creature parts use the default material"));
    CreatureVisual::Build(Builder, Species);
    if (Builder.Count == 0) { UE_LOG(LogTemp, Error, TEXT("Creature visual built no parts: %s"), *Species); return false; }
    CreatureVisual::Animate(Owner, Root, Floor, GetTypeHash(Species) % 628 * .01f);
    return true;
}
