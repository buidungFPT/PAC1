#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../JaegerVisualComponent.h"
#include "../JaegerDynamics.h"
#include "../JaegerMovementComponent.h"
#include "../PacificCharacter.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/SkinnedAssetCommon.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FJaegerAssetTest, "PACI1.Jaegers.ImportedRigsAndSelection",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FJaegerAssetTest::RunTest(const FString& Parameters)
{
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, false, TEXT("JaegerVerificationWorld"),
        nullptr, true, ERHIFeatureLevel::SM5, &UWorld::InitializationValues()
            .AllowAudioPlayback(false).RequiresHitProxies(false).CreatePhysicsScene(false)
            .CreateNavigation(false).CreateAISystem(false).ShouldSimulatePhysics(false).SetTransactional(false));
    if (!TestNotNull(TEXT("Test world"), World)) return false;
    FWorldContext& Context = GEngine->CreateNewWorldContext(EWorldType::Game);
    Context.SetCurrentWorld(World);
    AActor* Owner = World->SpawnActor<AActor>();
    UJaegerVisualComponent* Visual = NewObject<UJaegerVisualComponent>(Owner);
    Owner->SetRootComponent(Visual);
    Visual->RegisterComponent();
    for (int32 Index = 0; Index < UJaegerVisualComponent::ModelCount; ++Index)
    {
        const FString Id = UJaegerVisualComponent::ModelId(Index);
        if (!TestTrue(Id + TEXT(" original skeletal mesh loads"), Visual->SelectModel(Index))) continue;
        TestTrue(Id + TEXT(" locomotion joints exist"), Visual->HasLocomotionRig());
        const FReferenceSkeleton& Skeleton = CastChecked<USkeletalMesh>(Visual->GetSkinnedAsset())->GetRefSkeleton();
        for (const TCHAR* Side : {TEXT("l"), TEXT("r")})
        {
            const int32 Hip = Visual->GetBoneIndex(FName(*FString::Printf(TEXT("thigh_%s"), Side)));
            const int32 Knee = Visual->GetBoneIndex(FName(*FString::Printf(TEXT("calf_%s"), Side)));
            const int32 Foot = Visual->GetBoneIndex(FName(*FString::Printf(TEXT("foot_%s"), Side)));
            if (Hip >= 0 && Knee >= 0 && Foot >= 0)
            {
                TestTrue(Id + TEXT(" knee follows hip"), Skeleton.BoneIsChildOf(Knee, Hip));
                TestTrue(Id + TEXT(" ankle follows knee"), Skeleton.BoneIsChildOf(Foot, Knee));
            }
        }
        TestEqual(Id + TEXT(" selected index"), Visual->GetModelIndex(), Index);
        TestTrue(Id + TEXT(" material slots"), Visual->GetNumMaterials() > 0);
        for (int32 Slot = 0; Slot < Visual->GetNumMaterials(); ++Slot)
        {
            UMaterialInterface* Material = Visual->GetMaterial(Slot);
            if (TestNotNull(Id + TEXT(" material is assigned"), Material))
                TestTrue(Id + TEXT(" original material is assigned"), Material->GetPathName().StartsWith(TEXT("/Game/Mechs/")));
        }
        const auto* SelectedMesh = CastChecked<USkeletalMesh>(Visual->GetSkinnedAsset());
        for (int32 Slot = 0; Slot < SelectedMesh->GetMaterials().Num(); ++Slot)
            for (int32 LOD = 0; LOD < SelectedMesh->GetLODNum(); ++LOD)
                TestTrue(Id + TEXT(" every material section is shown"), Visual->IsMaterialSectionShown(Slot, LOD));
        for (const TCHAR* Bone : {TEXT("spine"), TEXT("head"), TEXT("upperarm_l"), TEXT("lowerarm_l"), TEXT("hand_l"),
                TEXT("upperarm_r"), TEXT("lowerarm_r"), TEXT("hand_r")})
            TestTrue(Id + TEXT(" has clip/IK bone ") + Bone, Visual->GetBoneIndex(Bone) != INDEX_NONE);
        // Imported animation must preserve the rig geometry across walk/run/turn,
        // combat, teleports and unsupported motion. No procedural targets remain.
        float MaxLengthError = 0;
        int32 Contacts = 0;
        for (int32 Frame = 0; Frame < 720; ++Frame)
        {
            const float Speed = Frame < 120 || Frame >= 600 ? 0.f
                : float(JaegerDynamics::ModelProfile(Index).maxSpeed) * (Frame < 360 ? 1.f : 2.2f);
            const float Dt = Frame % 90 == 0 ? .25f : 1.f/60;
            if (Frame == 300) Owner->AddActorWorldOffset(FVector(1000, 1000, 0));
            if (Frame > 600) Owner->AddActorWorldRotation(FRotator(0, .3f, 0));
            Visual->SetFacingIntent(Owner->GetActorRotation().Yaw + (Frame > 600 ? 30.f : 0.f));
            const FVector Velocity = Owner->GetActorForwardVector()*Speed;
            Owner->AddActorWorldOffset(Velocity*Dt);
            const bool bGrounded = Frame < 540 || Frame >= 570;
            Visual->UpdatePose(Dt, Velocity, FRotator(5, 20, 0), Frame >= 420 && Frame < 480, bGrounded);
            Contacts += Visual->HadFootContact() ? 1 : 0;
            if (!bGrounded) TestFalse(Id + TEXT(" airborne has no ground contacts"), Visual->HadFootContact());
            for (const FTransform& Transform : Visual->GetBoneSpaceTransforms())
                if (Transform.ContainsNaN() || !Transform.IsRotationNormalized())
                {
                    AddError(Id + TEXT(" invalid imported transform"));
                    break;
                }
            for (const TCHAR* Side : {TEXT("l"), TEXT("r")})
            {
                const int32 Hip = Visual->Joint(*FString::Printf(TEXT("thigh_%s"), Side));
                const int32 Knee = Visual->Joint(*FString::Printf(TEXT("calf_%s"), Side));
                const int32 Foot = Visual->Joint(*FString::Printf(TEXT("foot_%s"), Side));
                for (const auto Pair : {TPair<int32,int32>(Hip, Knee), TPair<int32,int32>(Knee, Foot)})
                    MaxLengthError = FMath::Max(MaxLengthError, float(FMath::Abs(
                        FVector::Distance(Visual->PoseComponent[Pair.Key].GetLocation(), Visual->PoseComponent[Pair.Value].GetLocation())
                        - FVector::Distance(Visual->ReferenceComponent[Pair.Key].GetLocation(), Visual->ReferenceComponent[Pair.Value].GetLocation()))));
            }
        }
        TestTrue(Id + TEXT(" leg segment lengths remain rigid"), MaxLengthError < .01f);
        TestTrue(Id + TEXT(" imported steps emit contacts"), Contacts > 0);
        TestEqual(Id + TEXT(" turn motor independent of old contact planner"), Visual->GetTurnDriveScale(), 1.f);
        TestFalse(Id + TEXT(" valid muzzle"), Visual->GetMuzzleLocation(true).ContainsNaN());
        TestFalse(Id + TEXT(" rejects invalid selection"), Visual->SelectModel(99));
        TestEqual(Id + TEXT(" invalid selection preserves current model"), Visual->GetModelIndex(), Index);
    }
    TestTrue(TEXT("Selection wraps to first model"), Visual->CycleModel(1));
    TestEqual(TEXT("Wrapped to the first mecha"), Visual->GetModelIndex(), 0);
    World->BeginTearingDown();
    GEngine->DestroyWorldContext(World);
    World->DestroyWorld(false);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FJaegerRunSteeringTest, "PACI1.Jaegers.RunningSteering",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FJaegerRunSteeringTest::RunTest(const FString& Parameters)
{
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestNotNull(TEXT("Steering world"), World)) return false;
    auto* Pawn = World->SpawnActor<APacificCharacter>();
    auto* Controller = World->SpawnActor<APlayerController>();
    if (TestNotNull(TEXT("Running pawn"), Pawn) && TestNotNull(TEXT("Running controller"), Controller))
    {
        Controller->Possess(Pawn);
        Pawn->SetDrive(FVector2D(0,1));
        Controller->SetControlRotation(FRotator(0,90,0));
        Pawn->SetRunning(false);
        Pawn->Tick(1.f/60);
        TestTrue(TEXT("Walking turns toward camera-relative request before translating"), Pawn->ConsumeMovementInputVector().IsNearlyZero());
        Pawn->SetRunning(true);
        Controller->SetControlRotation(FRotator(0,45,0));
        Pawn->Tick(1.f/60);
        const FVector TurningDrive = Pawn->ConsumeMovementInputVector();
        TestTrue(TEXT("Turning drive ramps with heading alignment and never strafes"), TurningDrive.X > 0 && TurningDrive.X < 1 && FMath::Abs(TurningDrive.Y) < .001f);
        Controller->SetControlRotation(FRotator(0,180,0));
        Pawn->GetCharacterMovement()->Velocity = FVector(200,0,0);
        Pawn->Tick(1.f/60);
        TestTrue(TEXT("Fast running reversal brakes before pivot"), Pawn->ConsumeMovementInputVector().IsNearlyZero());
        Pawn->SetRunning(false);
        Pawn->Tick(1.f/60);
        TestTrue(TEXT("Run coast cannot become backward sprint on release"), Pawn->ConsumeMovementInputVector().IsNearlyZero());
        Pawn->SetRunning(true);
        Pawn->GetCharacterMovement()->Velocity = FVector::ZeroVector;
        Pawn->Tick(1.f/60);
        TestTrue(TEXT("Sharp run pivot does not pulse drive after braking"), Pawn->ConsumeMovementInputVector().IsNearlyZero());
        Pawn->SetRunning(false);
        Pawn->GetCharacterMovement()->Velocity = FVector::ZeroVector;
        Pawn->Tick(1.f/60);
        TestTrue(TEXT("Walking reversal also requires a pivot"), Pawn->ConsumeMovementInputVector().IsNearlyZero());
        Pawn->SetActorRotation(FRotator(0,180,0));
        Pawn->Tick(1.f/60);
        TestTrue(TEXT("Aligned walking advances along new heading"), Pawn->ConsumeMovementInputVector().Equals(FVector(-1,0,0), .001f));
        Pawn->SetDrive(FVector2D(1,1));
        Controller->SetControlRotation(FRotator(0,135,0));
        Pawn->Tick(1.f/60);
        TestTrue(TEXT("Diagonal input cannot exceed full drive"), Pawn->ConsumeMovementInputVector().Size() <= 1.001f);
        Pawn->SetDrive(FVector2D::ZeroVector);
        Pawn->Tick(1.f/60);
        TestTrue(TEXT("Release requests braking without residual movement input"), Pawn->ConsumeMovementInputVector().IsNearlyZero());
        // The motor turns independently; animation follows actual angular speed.
        auto* Motor=CastChecked<UJaegerMovementComponent>(Pawn->GetCharacterMovement());
        auto* Visual=Pawn->GetJaegerVisual();
        Pawn->SetActorRotation(FRotator::ZeroRotator);
        Motor->Velocity=FVector::ZeroVector;
        Motor->SetMovementMode(MOVE_Walking);
        Visual->SelectModel(0);
        Visual->UpdatePose(1.f/60,FVector::ZeroVector,FRotator::ZeroRotator,false);
        Motor->SetFacingTarget(90);
        Motor->PhysicsRotation(1.f/60);
        TestTrue(TEXT("Imported animation does not lock capsule pivot"),FMath::Abs(Pawn->GetActorRotation().Yaw)>.001f);
        bool bTurnAnimationAdvanced=false;
        for(int32 Frame=0;Frame<1200;++Frame)
        {
            Motor->PhysicsRotation(1.f/60);
            Visual->UpdatePose(1.f/60,FVector::ZeroVector,FRotator::ZeroRotator,false);
            bTurnAnimationAdvanced |= Visual->GetLocomotionPhase()>.001f;
        }
        TestTrue(TEXT("Supported stationary turn reaches requested heading"),FMath::Abs(
            FMath::FindDeltaAngleDegrees(Pawn->GetActorRotation().Yaw,90.f))<2.1f);
        TestTrue(TEXT("Stationary turn advances imported animation"),bTurnAnimationAdvanced);
        Motor->SetFacingTarget(91.f);
        for(int32 Frame=0;Frame<600;++Frame)
        {
            const FVector Velocity=Pawn->GetActorForwardVector()*80.f;
            Pawn->AddActorWorldOffset(Velocity/60.f);
            Motor->PhysicsRotation(1.f/60);
            Visual->UpdatePose(1.f/60,Velocity,FRotator::ZeroRotator,false);
        }
        TestTrue(TEXT("Natural walking step can finish a one degree steering correction"),FMath::Abs(
            FMath::FindDeltaAngleDegrees(Pawn->GetActorRotation().Yaw,91.f))<.6f);
    }
    World->DestroyWorld(false);
    return true;
}
#endif
