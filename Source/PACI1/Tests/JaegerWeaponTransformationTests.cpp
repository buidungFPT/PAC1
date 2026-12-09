#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../JaegerVisualComponent.h"
#include "../PacificEffects.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"

// Weapon changes emit mounted activation effects without restoring procedural arm poses.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FJaegerWeaponTransformationTest, "PACI1.Weapons.VisibleTransformation",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FJaegerWeaponTransformationTest::RunTest(const FString& Parameters)
{
    UWorld* World=UWorld::CreateWorld(EWorldType::Game,false,TEXT("WeaponTransformationWorld"),nullptr,true,
        ERHIFeatureLevel::SM5,&UWorld::InitializationValues().AllowAudioPlayback(false)
        .CreatePhysicsScene(false).CreateNavigation(false).CreateAISystem(false).ShouldSimulatePhysics(false));
    if (!TestNotNull(TEXT("World"),World)) return false;
    auto& Context=GEngine->CreateNewWorldContext(EWorldType::Game);
    Context.SetCurrentWorld(World);
    auto* Owner=World->SpawnActor<AActor>();
    auto* Visual=NewObject<UJaegerVisualComponent>(Owner);
    Owner->SetRootComponent(Visual);
    Visual->RegisterComponent();
    auto Step=[Visual](int32 Frames) {
        for (int32 Index=0;Index<Frames;++Index)
            Visual->UpdatePose(1.f/60,FVector::ZeroVector,FRotator::ZeroRotator,false);
    };
    auto CountEffects=[World]() {
        int32 Count=0;
        for (TActorIterator<APacificEffect> It(World);It;++It)
            if (!It->IsActorBeingDestroyed() && It->ActorHasTag(TEXT("WeaponTransform"))) ++Count;
        return Count;
    };
    // Atlas09 pulse cannon (right arm), Titan06 chest beam (spine).
    for (const int32 Model : {0,5})
    {
        if (!TestTrue(TEXT("Mesh loads"),Visual->SelectModel(Model))) continue;
        Step(120);
        TestTrue(TEXT("Ranged mecha starts ranged"),Visual->IsRanged());
        const FVector RangedMuzzle=Visual->GetMuzzleLocation(false);
        const int32 EffectsBefore=CountEffects();
        Visual->SetMeleeMode(true);
        Step(8);
        TestTrue(TEXT("Weapon change emits mounted stage effects"),CountEffects()>EffectsBefore);
        for (int32 Index=0;Index<100 && Visual->IsRetractingWeapon();++Index) Step(1);
        Step(150);
        TestTrue(TEXT("Melee stance is deployed"),Visual->IsMeleeRequested() && Visual->GetWeaponDeployment()==1.f);
        TestTrue(TEXT("Weapon switch keeps the imported stance active"),
            Visual->GetLocomotionWeight()==1.f && !Visual->IsClipPlaying());
        TestFalse(TEXT("Transformation preview never emits combat shots"),Visual->HadWeaponShot());
        Visual->SetMeleeMode(false);
        Step(150);
        TestTrue(TEXT("Returning to ranged restores the muzzle"),
            FVector::Distance(RangedMuzzle,Visual->GetMuzzleLocation(false))<20.f);
    }
    Visual->SelectModel(0);
    Step(100);
    auto* Effect=APacificEffect::WeaponTransform(World,Visual,TEXT("lowerarm_l"),
        Visual->GetBoneLocation(TEXT("hand_l")),FVector::ForwardVector,JaegerWeapons::Kind::Plasma,true);
    if (TestNotNull(TEXT("Mounted transform effect created"),Effect))
    {
        TestTrue(TEXT("Effect attaches to rig, not world origin"),Effect->GetAttachParentActor()==Owner);
        const FVector Before=Effect->GetActorLocation();
        Owner->AddActorWorldOffset(FVector(100,-30,10));
        TestTrue(TEXT("Activation follows mecha movement"),Effect->GetActorLocation().Equals(Before+FVector(100,-30,10),.1f));
        Effect->Tick(.2f);
        TestTrue(TEXT("Mounted effect has finite lifetime"),Effect->GetLifeSpan()>0 && Effect->GetLifeSpan()<1.f);
        TestFalse(TEXT("Switch effects do not count as ranged shots"),Visual->HadWeaponShot());
    }
    // Titan's chest beam effect is mounted on the chest, not on a punching arm.
    Visual->SelectModel(5);
    Step(100);
    Visual->SetMeleeMode(true);
    Step(1);
    bool bChestEffect=false;
    for (TActorIterator<APacificEffect> It(World);It;++It)
        if (It->ActorHasTag(TEXT("WeaponTransform")) && !It->IsActorBeingDestroyed())
            bChestEffect |= It->GetRootComponent()->GetAttachSocketName()==TEXT("spine");
    TestTrue(TEXT("Titan chest beam activation follows the chest bone"),bChestEffect);
    GEngine->DestroyWorldContext(World);
    World->DestroyWorld(false);
    return true;
}
#endif
