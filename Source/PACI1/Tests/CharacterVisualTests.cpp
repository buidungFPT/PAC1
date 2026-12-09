#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../JaegerVisualComponent.h"
#include "../KaijuVisual.h"
#include "Engine/SkinnedAssetCommon.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCharacterVisualTest, "PACI1.Visuals.MechaAndCreatureVisuals",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCharacterVisualTest::RunTest(const FString& Parameters)
{
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestNotNull(TEXT("World"), World)) return false;
    AActor* Owner = World->SpawnActor<AActor>();
    auto* Mecha = NewObject<UJaegerVisualComponent>(Owner);
    Owner->SetRootComponent(Mecha);
    Mecha->RegisterComponent();
    if (TestTrue(TEXT("First mecha loads"), Mecha->SelectModel(0)))
    {
        const auto* Mesh = CastChecked<USkeletalMesh>(Mecha->GetSkinnedAsset());
        for (int32 Slot = 0; Slot < Mesh->GetMaterials().Num(); ++Slot)
            for (int32 LOD = 0; LOD < Mesh->GetLODNum(); ++LOD)
                TestTrue(Mesh->GetMaterials()[Slot].ImportedMaterialSlotName.ToString() + TEXT(" visible"),
                    Mecha->IsMaterialSectionShown(Slot, LOD));
    }
    auto* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Campaign/Materials/M_Creature.M_Creature"));
    TestNotNull(TEXT("M_Creature material"), Base);
    TArray<FVector> Extents;
    for (const TCHAR* Name : {TEXT("Spearback"), TEXT("Thornmother"), TEXT("Skyrender"), TEXT("Tuskhound"),
            TEXT("Mudhide"), TEXT("Gloomcrawler"), TEXT("Sparkjaw")})
    {
        auto* Actor = World->SpawnActor<AActor>();
        Actor->SetRootComponent(NewObject<USceneComponent>(Actor));
        Actor->GetRootComponent()->RegisterComponent();
        TestTrue(FString(Name) + TEXT(" visual builds"), AttachKaijuVisual(Actor, Name, 520, -260));
        TestNull(FString(Name) + TEXT(" has no imported skeletal mesh"), Actor->FindComponentByClass<USkeletalMeshComponent>());
        TArray<UStaticMeshComponent*> Parts;
        Actor->GetComponents(Parts);
        TestTrue(FString(Name) + TEXT(" has enough parts"), Parts.Num() >= 10);
        FBox Bounds(ForceInit);
        for (auto* Part : Parts)
        {
            TestNotNull(FString(Name) + TEXT(" part material"), Part->GetMaterial(0));
            Bounds += Part->Bounds.GetBox();
        }
        // Distinct silhouettes: no two species share the same overall extents.
        const FVector Size = Bounds.GetSize();
        for (const FVector& Other : Extents) TestFalse(FString(Name) + TEXT(" silhouette is distinct"), Size.Equals(Other, 5.f));
        Extents.Add(Size);
    }
    World->DestroyWorld(false);
    return true;
}
#endif
