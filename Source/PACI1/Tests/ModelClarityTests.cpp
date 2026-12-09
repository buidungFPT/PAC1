#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Misc/AutomationTest.h"
#include "../JaegerVisualComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/SkinnedAssetCommon.h"
#include "Materials/MaterialInterface.h"
#include "Rendering/SkeletalMeshModel.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FModelDetailInputsTest, "PACI1.Visuals.ModelDetailInputs",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FModelDetailInputsTest::RunTest(const FString& Parameters)
{
    for (int32 Index = 0; Index < UJaegerVisualComponent::ModelCount; ++Index)
    {
        const FString Id = UJaegerVisualComponent::ModelId(Index);
        const FString Path = FString::Printf(TEXT("/Game/Mechs/%s/SK_%s.SK_%s"), *Id, *Id, *Id);
        auto* Mesh = LoadObject<USkeletalMesh>(nullptr, *Path);
        if (!TestNotNull(Id + TEXT(" skeletal mesh"), Mesh)) continue;
        const auto* Imported = Mesh->GetImportedModel();
        if (!TestNotNull(Id + TEXT(" imported mesh data"), Imported) ||
            !TestTrue(Id + TEXT(" LOD0 exists"), Imported->LODModels.Num() > 0)) continue;
        UE_LOG(LogTemp, Display, TEXT("MODEL_DETAIL_UV_CHANNELS %s=%u"), *Id, Imported->LODModels[0].NumTexCoords);
        TestTrue(Id + TEXT(" has UVs"), Imported->LODModels[0].NumTexCoords >= 1);
        TestTrue(Id + TEXT(" has materials"), Mesh->GetMaterials().Num() > 0);
        for (int32 Slot = 0; Slot < Mesh->GetMaterials().Num(); ++Slot)
        {
            UMaterialInterface* Material = Mesh->GetMaterials()[Slot].MaterialInterface;
            if (TestNotNull(Id + TEXT(" material assigned"), Material))
                TestTrue(Id + TEXT(" material lives in its mecha folder"),
                    Material->GetPathName().StartsWith(FString::Printf(TEXT("/Game/Mechs/%s/"), *Id)));
        }
    }
    return true;
}
#endif
