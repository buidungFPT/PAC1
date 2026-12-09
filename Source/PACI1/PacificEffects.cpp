#include "PacificEffects.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"

APacificEffect::APacificEffect()
{
    PrimaryActorTick.bCanEverTick = true;
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}
UStaticMeshComponent* APacificEffect::AddMesh(FVector Position, FVector Size, const TCHAR* Material, bool bSphere)
{
    auto* Mesh = NewObject<UStaticMeshComponent>(this);
    AddInstanceComponent(Mesh);
    Mesh->SetupAttachment(RootComponent);
    Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, bSphere ? TEXT("/Engine/BasicShapes/Sphere.Sphere") : TEXT("/Engine/BasicShapes/Cube.Cube")));
    Mesh->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Materials/%s.%s"),Material,Material)));
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetCastShadow(false);
    Mesh->RegisterComponent();
    Mesh->SetWorldLocation(Position);
    Mesh->SetWorldScale3D(Size);
    return Mesh;
}
void APacificEffect::AddSparks(int32 Count, float Speed)
{
    for (int32 Index=0; Index<Count; ++Index)
    {
        Sparks.Add(AddMesh(GetActorLocation(), FVector(bExplosion ? .2 : .045), TEXT("M_Tracer")));
        Velocities.Add(FMath::VRand()*Speed+FVector(0,0,Speed*.5));
    }
}
void APacificEffect::Shot(UWorld* World, FVector Start, FVector End, FVector Normal, bool bHit)
{
    auto* Effect = World->SpawnActor<APacificEffect>(End+Normal*5, FRotator::ZeroRotator);
    Effect->Beam = Effect->AddMesh((Start+End)*.5, FVector(FVector::Distance(Start,End)/100,.035,.035), TEXT("M_Tracer"));
    Effect->Beam->SetWorldRotation((End-Start).Rotation());
    Effect->Flash = Effect->AddMesh(Start, FVector(.65,.34,.34), TEXT("M_Tracer"), true);
    if (bHit) Effect->AddSparks(5, 460);
    Effect->SetLifeSpan(.45f);
}
// Procedural preview effects reuse project materials; authored film VFX are unavailable.
void APacificEffect::WeaponShot(UWorld* World, FVector Start, FVector End, FVector Normal,
    bool bHit, JaegerWeapons::Kind Kind, AActor* Source, TFunction<void(AActor*)> OnImpact)
{
    if (!World || Kind == JaegerWeapons::Kind::None) return;
    auto* Effect = World->SpawnActor<APacificEffect>(Start, FRotator::ZeroRotator);
    if (!Effect) return;
    Effect->DamageSource = Source;
    Effect->ImpactCallback = MoveTemp(OnImpact);
    Effect->WeaponKind = Kind;
    Effect->TravelStart = Start;
    Effect->TravelEnd = End;
    const float Distance = FVector::Distance(Start, End);
    if (Kind == JaegerWeapons::Kind::Flame)
    {
        // A thick expanding heat stream, never the legacy bullet tracer.
        for (int32 Index = 0; Index < 8; ++Index)
        {
            const float T = (Index+1)/8.f;
            auto* Puff = Effect->AddMesh(FMath::Lerp(Start, End, T),
                FVector(.2f + T*.65f), TEXT("M_Tracer"), true);
            Effect->Sparks.Add(Puff);
            Effect->Velocities.Add((End-Start).GetSafeNormal()*220.f);
        }
        Effect->SetLifeSpan(.35f);
    }
    else
    {
        const bool bMissile = Kind == JaegerWeapons::Kind::Missile;
        Effect->TravelDuration = FMath::Clamp(Distance/(bMissile ? 4200.f : 9000.f), .04f, 2.f);
        Effect->Flash = Effect->AddMesh(Start, bMissile ? FVector(.45,.12,.12) : FVector(.42),
            bMissile ? TEXT("M_Tracer") : TEXT("M_Teal"), !bMissile);
        Effect->Flash->SetWorldRotation((End-Start).Rotation());
        Effect->SetLifeSpan(Effect->TravelDuration+.15f);
    }
    // Contact response is separate from the muzzle and uses the blocking hit.
    if (bHit && Kind == JaegerWeapons::Kind::Flame)
        WeaponContact(World, End+Normal*3, Kind);
}

void APacificEffect::WeaponContact(UWorld* World, FVector Position, JaegerWeapons::Kind Kind)
{
    if (!World) return;
    auto* Effect = World->SpawnActor<APacificEffect>(Position, FRotator::ZeroRotator);
    if (!Effect) return;
    Effect->WeaponKind = Kind;
    if (Kind == JaegerWeapons::Kind::Tesla)
    {
        // Short jagged contact arcs; no electrical projectile away from a fist.
        for (int32 Index=0; Index<6; ++Index)
        {
            const FVector End = Position + FMath::VRand()*FMath::FRandRange(12.f,38.f);
            const FVector Mid = (Position+End)*.5f + FMath::VRand()*6.f;
            for (int32 Half=0; Half<2; ++Half)
            {
                const FVector A = Half ? Mid : Position;
                const FVector B = Half ? End : Mid;
                auto* Arc = Effect->AddMesh((A+B)*.5f,
                    FVector(FVector::Distance(A,B)/100.f,.018f,.018f), TEXT("M_Teal"));
                Arc->SetWorldRotation((B-A).Rotation());
            }
        }
    }
    else Effect->AddSparks(Kind == JaegerWeapons::Kind::Saw ? 10 : 5, 300.f);
    Effect->SetLifeSpan(.16f);
}

APacificEffect* APacificEffect::WeaponTransform(UWorld* World, USceneComponent* Mount, FName Bone,
    FVector Position, FVector Direction, JaegerWeapons::Kind Kind, bool bDeploying)
{
    if (!World || !Mount) return nullptr;
    auto* Effect=World->SpawnActor<APacificEffect>(Position,Direction.Rotation());
    if (!Effect) return nullptr;
    Effect->bWeaponTransform=true;
    Effect->Tags.Add(TEXT("WeaponTransform"));
    Effect->bTransformDeploying=bDeploying;
    Effect->WeaponKind=Kind;
    Effect->AttachToComponent(Mount,FAttachmentTransformRules::KeepWorldTransform,Bone);
    Effect->SetLifeSpan(.55f);
    // Short mounted activation seams: no projectile, hit spark or explosion on switching.
    const bool bEnergy=Kind==JaegerWeapons::Kind::Plasma || Kind==JaegerWeapons::Kind::Tesla;
    for (int32 Index=0;Index<4;++Index)
    {
        const float Angle=Index*PI*.5f;
        const FVector Local(0,FMath::Cos(Angle)*11.f,FMath::Sin(Angle)*11.f);
        auto* Seam=Effect->AddMesh(Position+Direction.Rotation().RotateVector(Local),
            FVector(.12,.025,.025),bEnergy ? TEXT("M_Teal") : TEXT("M_Amber"));
        Seam->SetWorldRotation(Direction.Rotation());
        Effect->Sparks.Add(Seam);
        Effect->TransformOffsets.Add(Local);
    }
    return Effect;
}

void APacificEffect::Explosion(UWorld* World, FVector Position)
{
    auto* Effect = World->SpawnActor<APacificEffect>(Position, FRotator::ZeroRotator);
    Effect->bExplosion = true;
    Effect->Flash = Effect->AddMesh(Position, FVector(1), TEXT("M_Tracer"), true);
    Effect->AddSparks(16, 1100);
    Effect->SetLifeSpan(1.1f);
}
void APacificEffect::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    Age += DeltaTime;
    if (bWeaponTransform)
    {
        const float T=FMath::Clamp(Age/.55f,0.f,1.f);
        const float Pulse=FMath::Sin(T*PI);
        for (int32 Index=0;Index<Sparks.Num();++Index)
        {
            FVector Offset=TransformOffsets[Index];
            Offset.X=(bTransformDeploying ? 1.f : -1.f)*T*16.f;
            Sparks[Index]->SetWorldLocation(GetActorLocation()+GetActorQuat().RotateVector(Offset));
            Sparks[Index]->SetWorldRotation(GetActorRotation());
            Sparks[Index]->SetWorldScale3D(FVector(.06f+.10f*Pulse,.012f+.024f*Pulse,.012f+.024f*Pulse));
            Sparks[Index]->SetVisibility(T<1.f);
        }
        return;
    }
    if (Beam && Age > .055f) Beam->SetVisibility(false);
    if (TravelDuration > 0 && Flash)
    {
        const FVector Previous = Flash->GetComponentLocation();
        const FVector Next = FMath::Lerp(TravelStart, TravelEnd, FMath::Clamp(Age/TravelDuration,0.f,1.f));
        FHitResult Hit;
        FCollisionQueryParams Query(SCENE_QUERY_STAT(JaegerWeaponTravel), false, DamageSource.Get());
        Query.AddIgnoredActor(this);
        const bool bContact = GetWorld()->SweepSingleByChannel(Hit, Previous, Next,
            FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(3.f), Query);
        Flash->SetWorldLocation(bContact ? FVector(Hit.ImpactPoint) : Next);
        if (bContact || Age >= TravelDuration)
        {
            if (bContact)
            {
                WeaponContact(GetWorld(), Hit.ImpactPoint, WeaponKind);
                if (ImpactCallback && Hit.GetActor()) ImpactCallback(Hit.GetActor());
            }
            Destroy();
            return;
        }
    }
    if (Flash && TravelDuration <= 0)
    {
        if (bExplosion) Flash->SetWorldScale3D(FVector(FMath::Max(.01f, FMath::Sin(FMath::Min(Age/.5f,1.f)*PI)*5)));
        else if (Age > .045f) Flash->SetVisibility(false);
    }
    for (int32 Index=0; Index<Sparks.Num(); ++Index)
    {
        Velocities[Index].Z -= DeltaTime*1500;
        Sparks[Index]->AddWorldOffset(Velocities[Index]*DeltaTime);
        Sparks[Index]->SetWorldScale3D(FVector(FMath::Max(.005f,(bExplosion ? .2f:.045f)*(1.f-Age/(bExplosion ? 1.1f:.45f)))));
    }
}
