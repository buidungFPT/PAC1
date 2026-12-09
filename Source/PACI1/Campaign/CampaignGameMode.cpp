#include "CampaignGameMode.h"
#include "../KaijuVisual.h"
#include "../PacificEffects.h"
#include "../JaegerVisualComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/TargetPoint.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "InputCoreTypes.h"
#include "Misc/PackageName.h"
#include "Misc/CoreDelegates.h"
#include "Components/InputComponent.h"

namespace
{
const TCHAR* Maps[] = {TEXT("LisbonBridge"), TEXT("LagosStreets"), TEXT("BusanArchive"), TEXT("TromsoCoast"),
    TEXT("ValparaisoBarrier"), TEXT("SingaporePort"), TEXT("SingaporeCity"), TEXT("TidegateTrench"), TEXT("Undervault")};
const TCHAR* Titles[] = {TEXT("FIRST TIDE // LISBON"), TEXT("AFTERMATH // LAGOS"), TEXT("THE ARCHIVE // BUSAN"),
    TEXT("TROMSO // SPEARBACK"), TEXT("SEAWALL // VALPARAISO"), TEXT("SINGAPORE // PORT"),
    TEXT("SINGAPORE // CITY"), TEXT("OPERATION LANTERN // THE TIDEGATE"), TEXT("OPERATION LANTERN // UNDERVAULT")};

}

float ACampaignMech::TakeDamage(float Amount, const FDamageEvent&, AController*, AActor*)
{
    if (Amount <= 0 || !FMath::IsFinite(Amount)) return 0;
    if (auto* Mode = GetWorld()->GetAuthGameMode<ACampaignGameMode>())
    {
        Mode->Hurt(Amount);
        if (!Mode->IsFailed() && GetJaegerVisual())
        {
            auto* Visual = GetJaegerVisual();
            if (!Visual->PlayClip((HitCount++ & 1) ? EJaegerClip::HitHead : EJaegerClip::HitChest)) Visual->PlayHitReaction();
        }
    }
    return Amount;
}
ACampaignCivilian::ACampaignCivilian()
{
    GetCapsuleComponent()->InitCapsuleSize(36, 88);
    auto* Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("EyeCamera"));
    Camera->SetupAttachment(GetCapsuleComponent());
    Camera->SetRelativeLocation(FVector(0, 0, 65));
    Camera->bUsePawnControlRotation = true;
    GetCharacterMovement()->MaxWalkSpeed = 500;
    bUseControllerRotationYaw = true;
}
float ACampaignCivilian::TakeDamage(float Amount, const FDamageEvent&, AController*, AActor*)
{
    if (Amount <= 0 || !FMath::IsFinite(Amount)) return 0;
    if (auto* Mode = GetWorld()->GetAuthGameMode<ACampaignGameMode>()) Mode->Hurt(Amount);
    return Amount;
}

ACampaignEnemy::ACampaignEnemy()
{
    PrimaryActorTick.bCanEverTick = true;
    Collision = CreateDefaultSubobject<UCapsuleComponent>(TEXT("BodyCollision"));
    Collision->InitCapsuleSize(190, 340);
    Collision->SetCollisionProfileName(TEXT("BlockAllDynamic"));
    RootComponent = Collision;
}
void ACampaignEnemy::Configure(FName Kind, bool bCanDie)
{
    Species = Kind;
    bVulnerable = bCanDie;
    Health = Kind == TEXT("Thornmother") ? 720.f : 240.f;
    if (Kind == TEXT("Thornmother")) SetActorScale3D(FVector(1.35f));
    // Procedural silhouette per species (KaijuVisual.h); the capsule stays the gameplay collision.
    AttachKaijuVisual(this, Kind.ToString(), 680.f, -340.f);
}
void ACampaignEnemy::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    auto* Mode = GetWorld()->GetAuthGameMode<ACampaignGameMode>();
    auto* Player = UGameplayStatics::GetPlayerPawn(this,0);
    if (!Mode || !Player || Mode->IsFailed() || Mode->IsComplete() || Health<=0) return;
    FVector Direction = Player->GetActorLocation()-GetActorLocation();
    Direction.Z=0;
    const float Distance=Direction.Size();
    SetActorRotation(FMath::RInterpTo(GetActorRotation(),Direction.Rotation(),DeltaSeconds,1.5));
    if (Distance>650 && Distance<10000)
        AddActorWorldOffset(Direction.GetSafeNormal()*DeltaSeconds*180, true);
    AttackClock+=DeltaSeconds;
    if (Distance<800 && AttackClock>=2.0f)
    {
        AttackClock=0;
        UGameplayStatics::ApplyDamage(Player,12,nullptr,this,nullptr);
        APacificEffect::Explosion(GetWorld(), Player->GetActorLocation()+FVector(0,0,100));
    }
}
float ACampaignEnemy::TakeDamage(float Amount,const FDamageEvent&,AController*,AActor*)
{
    auto* Mode=GetWorld()->GetAuthGameMode<ACampaignGameMode>();
    if (!Mode || Mode->IsFailed() || Mode->IsComplete() || !bVulnerable || Health<=0 || Amount<=0 || !FMath::IsFinite(Amount)) return 0;
    const float Damage=FMath::Min(Health,Amount);
    Health-=Damage;
    if (Health<=0)
    {
        SetActorEnableCollision(false);
        APacificEffect::Explosion(GetWorld(),GetActorLocation());
        Mode->EnemyDefeated(this);
        if(Species==TEXT("Thornmother") && Mode->MissionState.hasCoreSample)
        {
            SetActorRotation(FRotator(0,GetActorRotation().Yaw,85));
            if(auto* Player=UGameplayStatics::GetPlayerPawn(this,0)) AttachToActor(Player,FAttachmentTransformRules::KeepWorldTransform);
        }
        else Destroy();
    }
    return Damage;
}

const TCHAR* ACampaignGameMode::MapId(int32 Index) { return Index>=0 && Index<MissionCount ? Maps[Index] : Maps[7]; }
ACampaignGameMode::ACampaignGameMode()
{
    PrimaryActorTick.bCanEverTick=true;
    DefaultPawnClass=ACampaignMech::StaticClass();
    PlayerControllerClass=ACampaignController::StaticClass();
    HUDClass=ACampaignHUD::StaticClass();
}
void ACampaignGameMode::InitGame(const FString& MapName,const FString& Options,FString& ErrorMessage)
{
    Super::InitGame(MapName,Options,ErrorMessage);
    const FString ShortName=FPackageName::GetShortName(MapName);
    for(int32 Index=0;Index<MissionCount;++Index)
        if(ShortName.EndsWith(Maps[Index])) MissionIndex=Index;
    if(UGameplayStatics::HasOption(Options,TEXT("campaignverify"))) CheckpointSlot=TEXT("CampaignVerification");
    bResumeRequested=UGameplayStatics::HasOption(Options,TEXT("resume"));
    DefaultPawnClass=IsHuman()?ACampaignCivilian::StaticClass():ACampaignMech::StaticClass();
}
bool ACampaignGameMode::IsHuman() const { return MissionIndex<=2; }
bool ACampaignGameMode::IsFinal() const { return MissionIndex>=7; }
FVector ACampaignGameMode::Marker(const TCHAR* Label,FVector Fallback) const
{
    // Editor actor labels are stripped in packaged games; importer also sets a stable actor tag.
    for(TActorIterator<ATargetPoint> It(GetWorld());It;++It)
        if(It->ActorHasTag(FName(Label))) return It->GetActorLocation();
    return Fallback;
}
void ACampaignGameMode::BeginPlay()
{
    Super::BeginPlay();
    if(auto* Save=Cast<UCampaignSave>(UGameplayStatics::LoadGameFromSlot(CheckpointSlot,0)))
    {
        CompletedMask=Save->Completed;
        if(bResumeRequested && Save->Mission==Maps[MissionIndex])
        {
            if(IsFinal()) MissionState.Restore(static_cast<CampaignRules::Stage>(Save->Stage));
            else LocalStage=FMath::Clamp(Save->Stage,0,3);
        }
    }
    if(MissionIndex==8 && MissionState.stage<CampaignRules::Stage::Undervault)
        MissionState.Restore(CampaignRules::Stage::Undervault);
    if(auto* Robot=Cast<APacificCharacter>(UGameplayStatics::GetPlayerPawn(this,0)))
        if(MissionIndex==4) Robot->SelectJaeger(1);
    bComplete=IsFinal()?MissionState.stage==CampaignRules::Stage::Complete:LocalStage>=3;
    SetUpStage(true);
    SaveCheckpoint();
    UE_LOG(LogTemp,Display,TEXT("CAMPAIGN_READY %s stage=%d"),Maps[MissionIndex],IsFinal()?int32(MissionState.stage):LocalStage);
}
void ACampaignGameMode::SpawnEnemy(FName Species,FVector Position,bool bVulnerable)
{
    auto* Enemy=GetWorld()->SpawnActor<ACampaignEnemy>(Position,FRotator(0,180,0));
    if(Enemy) { Enemy->Configure(Species,bVulnerable); Enemies.Add(Enemy); }
}
void ACampaignGameMode::SetUpStage(bool bRestorePlayer)
{
    TArray<TObjectPtr<ACampaignEnemy>> Survivors;
    for(const auto& Enemy:Enemies)
    {
        if(!IsValid(Enemy) || Enemy->Health<=0) continue;
        const bool Keep=!bRestorePlayer && IsFinal() &&
            ((MissionState.stage==CampaignRules::Stage::Matriarch && Enemy->Species==TEXT("Tuskhound")) ||
             MissionState.stage==CampaignRules::Stage::Sacrifice);
        if(Keep) Survivors.Add(Enemy); else Enemy->Destroy();
    }
    Enemies=MoveTemp(Survivors);
    const FVector Approach=Marker(TEXT("CP_Approach"),FVector(1200,0,300));
    auto* Player=UGameplayStatics::GetPlayerPawn(this,0);
    FVector Spawn(-1000,0,IsHuman()?100:320);
    if(IsFinal())
    {
        using namespace CampaignRules;
        if(MissionState.stage>=Stage::Defenders) Spawn=Approach-FVector(700,0,-50);
        if(MissionState.stage>=Stage::LivingGate) Spawn=Marker(TEXT("CP_Gate"),FVector(7000,0,300))-FVector(2200,0,-50);
        if(MissionIndex==8) Spawn=FVector(-1000,0,320);
        if(MissionState.stage==Stage::Defenders)
        {
            SpawnEnemy(TEXT("Sparkjaw"),Approach+FVector(2100,-1000,40));
            SpawnEnemy(TEXT("Tuskhound"),Approach+FVector(3000,1500,40),false);
        }
        if(bRestorePlayer && (MissionState.stage==Stage::Matriarch || MissionState.stage==Stage::Sacrifice))
            SpawnEnemy(TEXT("Tuskhound"),Approach+FVector(3000,1500,40),false);
        if(MissionState.stage==Stage::Matriarch || (bRestorePlayer && MissionState.stage==Stage::Sacrifice))
            SpawnEnemy(TEXT("Thornmother"),Marker(TEXT("CP_Gate"),FVector(7000,0,300))+FVector(0,1900,40),false);
        if(MissionState.stage==Stage::LivingGate && !MissionState.hasCoreSample)
            SpawnEnemy(TEXT("Thornmother"),Marker(TEXT("CP_Gate"),FVector(7000,0,300))-FVector(500,-1400,-40));
        if(MissionIndex==7 && !IsValid(Anvil))
        {
            Anvil=GetWorld()->SpawnActor<APacificCharacter>(FVector(3500,1800,320),FRotator::ZeroRotator);
            if(Anvil) Anvil->SelectJaeger(1);
        }
        if(IsValid(Anvil) && MissionState.stage>=Stage::LivingGate) { Anvil->Destroy(); Anvil=nullptr; }
    }
    else if(!IsHuman() && LocalStage==1)
    {
        const TCHAR* Species[]={TEXT("Spearback"),TEXT("Gloomcrawler"),TEXT("Mudhide"),TEXT("Skyrender")};
        SpawnEnemy(FName(Species[MissionIndex-3]),Approach+FVector(2000,700,40));
        Spawn=Approach-FVector(700,0,-50);
    }
    else if(LocalStage==2) Spawn=Approach;
    if(Player && bRestorePlayer) Player->SetActorLocation(Spawn,false,nullptr,ETeleportType::TeleportPhysics);
}
FVector ACampaignGameMode::Destination() const
{
    if(IsFinal())
    {
        using namespace CampaignRules;
        if(MissionState.stage==Stage::Approach) return Marker(TEXT("CP_Approach"),FVector(1200,0,300));
        if(MissionState.stage>=Stage::Undervault) return Marker(TEXT("CP_Escape"),FVector(11000,0,300));
        return Marker(TEXT("CP_Gate"),FVector(7000,0,300));
    }
    return Marker(LocalStage==0?TEXT("CP_Approach"):LocalStage==1?TEXT("CP_Gate"):TEXT("CP_Escape"),
        FVector(LocalStage==0?1200:LocalStage==1?7000:11000,0,300));
}
void ACampaignGameMode::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    MeleeCooldown=FMath::Max(0.f,MeleeCooldown-DeltaSeconds);
    auto* Player=UGameplayStatics::GetPlayerPawn(this,0);
    if(!Player || bFailed || bComplete) return;
    if(Player->GetActorLocation().Z < -1500) { Hurt(100); return; }
    if(FVector::Dist2D(Player->GetActorLocation(),Destination())>650) return;
    if(IsFinal())
    {
        if(MissionState.stage==CampaignRules::Stage::Approach) Advance(CampaignRules::Event::Arrive);
    }
    else if(IsHuman() || LocalStage!=1)
    {
        ++LocalStage;
        if(LocalStage>=3) Finish(); else { SaveCheckpoint(); if(!IsHuman() && LocalStage==1) SetUpStage(); }
    }
}
void ACampaignGameMode::Advance(CampaignRules::Event Event)
{
    const auto Before=MissionState.stage;
    if(!MissionState.Apply(Event)) return;
    SaveCheckpoint();
    if(MissionState.stage!=Before) SetUpStage();
}
void ACampaignGameMode::EnemyDefeated(ACampaignEnemy* Enemy)
{
    if(!Enemy || bFailed || bComplete) return;
    using namespace CampaignRules;
    if(IsFinal())
    {
        if(Enemy->Species==TEXT("Sparkjaw") && MissionState.stage==Stage::Defenders) Advance(Event::DefendersDefeated);
        else if(Enemy->Species==TEXT("Thornmother") && MissionState.stage==Stage::LivingGate)
            Advance(Event::MatriarchDefeated);
    }
    else
    {
        LocalStage=2;
        SaveCheckpoint();
    }
}
void ACampaignGameMode::Interact()
{
    auto* Player=UGameplayStatics::GetPlayerPawn(this,0);
    if(!Player || bFailed || bComplete || !IsFinal()) return;
    using namespace CampaignRules;
    if(FVector::Dist2D(Player->GetActorLocation(),Destination())>850) return;
    switch(MissionState.stage)
    {
    case Stage::Matriarch: Advance(Event::MatriarchArrived); break;
    case Stage::Sacrifice:
        APacificEffect::Explosion(GetWorld(),FVector(3500,1800,320));
        Advance(Event::AnvilOverloaded); break;
    case Stage::LivingGate:
        if(MissionState.Apply(Event::EnterGate))
        {
            MissionIndex=8;
            SaveCheckpoint();
            UGameplayStatics::OpenLevel(this,FName(TEXT("/Game/Campaign/Maps/Undervault")),true,CheckpointSlot==TEXT("CampaignVerification")?TEXT("resume?campaignverify"):TEXT("resume"));
        }
        break;
    case Stage::Undervault:
        if(!MissionState.navigatorSafe) Advance(Event::EvacuateNavigator);
        else Advance(Event::ArmReactor);
        break;
    case Stage::Escape:
        if(MissionState.Apply(Event::EjectPilot)) { APacificEffect::Explosion(GetWorld(),Player->GetActorLocation()); Finish(); }
        break;
    default: break;
    }
}
void ACampaignGameMode::Melee()
{
    auto* Player=UGameplayStatics::GetPlayerPawn(this,0);
    if(!Player || IsHuman() || bFailed || bComplete || MeleeCooldown>0) return;
    if(auto* Robot=Cast<APacificCharacter>(Player))
        if(Robot->IsRangedAttack() || !Robot->GetJaegerVisual()->CanAttack()) return;
    MeleeCooldown=.9f;
    const auto Targets=Enemies;
    for(const auto& Enemy:Targets)
    {
        if(!IsValid(Enemy) || Enemy->Health<=0 || FVector::Dist2D(Player->GetActorLocation(),Enemy->GetActorLocation())>1100) continue;
        const FVector Toward=(Enemy->GetActorLocation()-Player->GetActorLocation()).GetSafeNormal2D();
        if(FVector::DotProduct(Player->GetActorForwardVector(),Toward)<.1) continue;
        UGameplayStatics::ApplyDamage(Enemy,90,Player->GetController(),Player,nullptr);
        APacificEffect::Explosion(GetWorld(),Enemy->GetActorLocation());
        break;
    }
}
void ACampaignGameMode::Hurt(float Amount)
{
    if(bFailed || bComplete || Amount<=0 || !FMath::IsFinite(Amount)) return;
    Health=FMath::Max(0.f,Health-Amount);
    if(Health<=0)
    {
        bFailed=true; MissionState.Fail();
        if(auto* Mech=Cast<ACampaignMech>(UGameplayStatics::GetPlayerPawn(this,0)))
            if(auto* Visual=Mech->GetJaegerVisual()) Visual->PlayClip(EJaegerClip::Death);
    }
}
void ACampaignGameMode::SaveCheckpoint()
{
    auto* Save=Cast<UCampaignSave>(UGameplayStatics::CreateSaveGameObject(UCampaignSave::StaticClass()));
    if(!Save) return;
    Save->Mission=Maps[MissionIndex];
    Save->Stage=IsFinal()?int32(MissionState.stage):LocalStage;
    Save->Completed=CompletedMask;
    if(!UGameplayStatics::SaveGameToSlot(Save,CheckpointSlot,0)) UE_LOG(LogTemp,Warning,TEXT("Campaign checkpoint save failed"));
}
void ACampaignGameMode::Finish()
{
    bComplete=true;
    CompletedMask|=1<<MissionIndex;
    if(MissionIndex==8) CompletedMask|=1<<7;
    SaveCheckpoint();
}
void ACampaignGameMode::OpenMission(int32 Index,bool bResume)
{
    FString Options=bResume?TEXT("resume"):TEXT("");
    if(CheckpointSlot==TEXT("CampaignVerification")) Options+=TEXT("?campaignverify");
    UGameplayStatics::OpenLevel(this,FName(*FString::Printf(TEXT("/Game/Campaign/Maps/%s"),MapId(Index))),true,Options);
}
void ACampaignGameMode::Retry()
{
    if(bComplete) { OpenMission(MissionIndex,false); return; }
    OpenMission(MissionIndex,true);
}
void ACampaignGameMode::SelectMission(int32 Direction)
{
    OpenMission((MissionIndex+Direction+MissionCount)%MissionCount,false);
}
FString ACampaignGameMode::Title() const { return Titles[MissionIndex]; }
FString ACampaignGameMode::Objective() const
{
    if(bFailed) return TEXT("MISSION FAILED // RETRY CHECKPOINT");
    if(bComplete) return TEXT("MISSION COMPLETE // SELECT NEXT STAGE");
    if(IsFinal())
    {
        using namespace CampaignRules;
        switch(MissionState.stage)
        {
        case Stage::Approach:return TEXT("Descend to the Tidegate approach beacon");
        case Stage::Defenders:return TEXT("Defeat Sparkjaw; Tuskhound is holding the flank");
        case Stage::Matriarch:return TEXT("Thornmother detected: reach the Tidegate beacon, then INTERACT");
        case Stage::Sacrifice:return TEXT("Anvil is pinned: INTERACT at beacon to overload its reactor");
        case Stage::LivingGate:return MissionState.hasCoreSample?TEXT("Core sample acquired: INTERACT at the Tidegate to cross"):TEXT("Defeat the wounded Thornmother to obtain a core sample");
        case Stage::Undervault:return MissionState.navigatorSafe?TEXT("Navigator Okoye is safe: INTERACT to prime the reactor"):TEXT("Reach the escape beacon: INTERACT to evacuate Navigator Okoye");
        case Stage::Escape:return TEXT("Reactor primed: INTERACT to eject Pilot Whitlock and seal the Tidegate");
        case Stage::Complete:return TEXT("THE TIDEGATE IS SEALED");
        }
    }
    if(IsHuman()) return LocalStage==0?TEXT("Reach the evacuation route"):LocalStage==1?TEXT("Follow the route through the ruined district"):TEXT("Reach the rescue beacon");
    return LocalStage==0?TEXT("Approach the combat zone"):LocalStage==1?TEXT("Defeat the creature blocking your route"):TEXT("Reach the extraction beacon");
}

void ACampaignController::BeginPlay()
{
    Super::BeginPlay();
    bEnableTouchEvents=true;
    SetInputMode(FInputModeGameOnly());
    SetControlRotation(FRotator(-4,0,0));
    DeactivateHandle=FCoreDelegates::ApplicationWillDeactivateDelegate.AddUObject(this,&ACampaignController::FlushPressedKeys);
    BackgroundHandle=FCoreDelegates::ApplicationWillEnterBackgroundDelegate.AddUObject(this,&ACampaignController::FlushPressedKeys);
}
void ACampaignController::EndPlay(const EEndPlayReason::Type Reason)
{
    FCoreDelegates::ApplicationWillDeactivateDelegate.Remove(DeactivateHandle);
    FCoreDelegates::ApplicationWillEnterBackgroundDelegate.Remove(BackgroundHandle);
    Super::EndPlay(Reason);
}
void ACampaignController::SetupInputComponent()
{
    Super::SetupInputComponent();
    InputComponent->BindTouch(IE_Pressed,this,&ACampaignController::TouchBegin);
    InputComponent->BindTouch(IE_Repeat,this,&ACampaignController::TouchMove);
    InputComponent->BindTouch(IE_Released,this,&ACampaignController::TouchEnd);
}
void ACampaignController::FlushPressedKeys()
{
    Super::FlushPressedKeys();
    CampaignTouch.Reset();
    if(auto* Robot=Cast<APacificCharacter>(GetPawn())) { Robot->SetDrive(FVector2D::ZeroVector); Robot->SetTrigger(false); }
}
void ACampaignController::TouchBegin(ETouchIndex::Type Finger,FVector Position)
{
    int32 W=0,H=0; GetViewportSize(W,H);
    if(Position.X>W*.025f && Position.X<W*.43f && Position.Y>H*.30f && Position.Y<H*.40f)
        if(auto* Robot=Cast<APacificCharacter>(GetPawn()))
            if(Robot->GetJaegerVisual()->SupportsCombatModes()) { Robot->ToggleWeaponMode(); return; }
    if(auto* Mode=GetWorld()->GetAuthGameMode<ACampaignGameMode>())
    {
        if(Position.Y>H*.13f && Position.Y<H*.22f)
        {
            if(Position.X<W*.25f) Mode->SelectMission(-1);
            else if(Position.X<W*.5f) Mode->SelectMission(1);
            else if(Position.X<W*.75f) Mode->Retry();
            else Mode->Interact();
            return;
        }
        if(FVector2D(Position.X-W*.72f,Position.Y-H*.78f).Size()<H*.075f) { Mode->Melee(); return; }
    }
    CampaignTouch.Begin(int(Finger),{Position.X,Position.Y},W,H);
}
void ACampaignController::TouchMove(ETouchIndex::Type Finger,FVector Position)
{
    int32 W=0,H=0; GetViewportSize(W,H);
    CampaignTouch.Move(int(Finger),{Position.X,Position.Y},H);
}
void ACampaignController::TouchEnd(ETouchIndex::Type Finger,FVector Position)
{
    CampaignTouch.End(int(Finger));
}

void ACampaignController::PlayerTick(float DeltaSeconds)
{
    Super::PlayerTick(DeltaSeconds);
    if(auto* Robot=Cast<APacificCharacter>(GetPawn()))
    {
        FVector2D Drive(CampaignTouch.Stick.x,-CampaignTouch.Stick.y);
        Drive.X+=float(IsInputKeyDown(EKeys::D))-float(IsInputKeyDown(EKeys::A));
        Drive.Y+=float(IsInputKeyDown(EKeys::W))-float(IsInputKeyDown(EKeys::S));
        Robot->SetDrive(Drive.SizeSquared()>1?Drive.GetSafeNormal():Drive);
        Robot->SetTrigger(CampaignTouch.IsFiring() || IsInputKeyDown(EKeys::LeftMouseButton));
        if(WasInputKeyJustPressed(EKeys::V)) Robot->ToggleWeaponMode();
        if(WasInputKeyJustPressed(EKeys::Z)) Robot->SetCombatMode(false);
        if(WasInputKeyJustPressed(EKeys::X)) Robot->SetCombatMode(true);
        const auto Look=CampaignTouch.ConsumeLook();
        float X=0,Y=0; GetInputMouseDelta(X,Y);
        auto Rotation=GetControlRotation(); Rotation.Yaw+=X*.13f+Look.x;
        Rotation.Pitch=FMath::Clamp(FRotator::NormalizeAxis(Rotation.Pitch)+Y*.11f-Look.y,-35.f,24.f);
        SetControlRotation(Rotation);
    }
    if(WasInputKeyJustPressed(EKeys::Escape)) ConsoleCommand(TEXT("quit"));
    auto* Mode=GetWorld()->GetAuthGameMode<ACampaignGameMode>();
    if(!Mode) return;
    if(auto* Human=Cast<ACampaignCivilian>(GetPawn()))
    {
        const auto& Touch=CampaignTouch;
        FVector2D Drive(Touch.Stick.x,-Touch.Stick.y);
        Drive.X+=float(IsInputKeyDown(EKeys::D))-float(IsInputKeyDown(EKeys::A));
        Drive.Y+=float(IsInputKeyDown(EKeys::W))-float(IsInputKeyDown(EKeys::S));
        if(Drive.SizeSquared()>1) Drive.Normalize();
        const FRotator Yaw(0,GetControlRotation().Yaw,0);
        if(!Mode->IsFailed() && !Mode->IsComplete())
        {
            Human->AddMovementInput(Yaw.Vector(),Drive.Y);
            Human->AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y),Drive.X);
        }
        float X=0,Y=0; GetInputMouseDelta(X,Y);
        auto Rotation=GetControlRotation(); const auto Look=CampaignTouch.ConsumeLook(); Rotation.Yaw+=X*.13f+Look.x;
        Rotation.Pitch=FMath::Clamp(FRotator::NormalizeAxis(Rotation.Pitch)+Y*.11f-Look.y,-60.f,60.f);
        SetControlRotation(Rotation);
        if(WasInputKeyJustPressed(EKeys::Escape)) ConsoleCommand(TEXT("quit"));
    }
    if(Mode->IsFailed() || Mode->IsComplete())
        if(auto* Robot=Cast<APacificCharacter>(GetPawn())) { Robot->SetDrive(FVector2D::ZeroVector); Robot->SetTrigger(false); }
    if(WasInputKeyJustPressed(EKeys::E)) Mode->Interact();
    if(WasInputKeyJustPressed(EKeys::F)) Mode->Melee();
    if(WasInputKeyJustPressed(EKeys::R)) Mode->Retry();
    if(WasInputKeyJustPressed(EKeys::PageDown)) Mode->SelectMission(1);
    if(WasInputKeyJustPressed(EKeys::PageUp)) Mode->SelectMission(-1);

}
void ACampaignHUD::DrawHUD()
{
    Super::DrawHUD();
    if(!Canvas || !PlayerOwner) return;
    auto* Mode=GetWorld()->GetAuthGameMode<ACampaignGameMode>();
    if(!Mode) return;
    const float W=Canvas->SizeX,H=Canvas->SizeY,S=H/720.f;
    const FLinearColor Cyan(.12f,.88f,.91f),Amber(1.f,.62f,.17f);
    auto Text=[&](const FString& Value,float X,float Y,FLinearColor Color,float Scale=1.f)
    { DrawText(Value,Color,X,Y,GEngine->GetMediumFont(),S*Scale); };
    DrawRect(FLinearColor(.005f,.02f,.035f,.85f),0,0,W,H*.23f);
    Text(Mode->Title(),W*.025f,H*.025f,Cyan,1.2f);
    Text(Mode->Objective(),W*.025f,H*.075f,Amber);
    const TCHAR* Buttons[]={TEXT("< PREV [PgUp]"),TEXT("NEXT [PgDn] >"),TEXT("RETRY [R]"),TEXT("INTERACT [E]")};
    for(int32 Index=0;Index<4;++Index)
    {
        DrawRect(FLinearColor(.04f,.12f,.16f,.9f),W*Index*.25f+3,H*.14f,W*.25f-6,H*.065f);
        Text(Buttons[Index],W*(Index*.25f+.018f),H*.155f,Cyan,.85f);
    }
    Text(FString::Printf(TEXT("INTEGRITY %.0f%%"),Mode->Integrity()*100),W*.025f,H*.245f,Amber,.85f);
    
    if(auto* Player=PlayerOwner->GetPawn())
    {
        FVector2D Screen;
        if(PlayerOwner->ProjectWorldLocationToScreen(Mode->Destination(),Screen))
        {
            DrawLine(Screen.X-9,Screen.Y,Screen.X,Screen.Y-12,Cyan,2*S);
            DrawLine(Screen.X,Screen.Y-12,Screen.X+9,Screen.Y,Cyan,2*S);
        }
        Text(FString::Printf(TEXT("BEACON %.0f m"),FVector::Dist2D(Player->GetActorLocation(),Mode->Destination())/100),W*.76f,H*.245f,Cyan,.85f);
    }
    for(TActorIterator<ACampaignEnemy> It(GetWorld());It;++It)
    {
        if(It->Health<=0 || It->IsActorBeingDestroyed()) continue;
        FVector2D Screen;
        if(PlayerOwner->ProjectWorldLocationToScreen(It->GetActorLocation()+FVector(0,0,540),Screen))
        {
            Text(It->Species.ToString()+(It->bVulnerable?TEXT(""):TEXT(" // ARMOURED")),Screen.X-45*S,Screen.Y,Cyan,.65f);
            if(It->bVulnerable)
            {
                DrawRect(FLinearColor(.02f,.025f,.035f,.8f),Screen.X-45*S,Screen.Y+18*S,90*S,5*S);
                DrawRect(Amber,Screen.X-45*S,Screen.Y+18*S,90*S*It->Health/(It->Species==TEXT("Thornmother")?720.f:240.f),5*S);
            }
        }
    }
    if(!Mode->IsHuman())
    {
        DrawLine(W*.5f-12*S,H*.5f,W*.5f+12*S,H*.5f,Cyan,1.5*S);
        DrawLine(W*.5f,H*.5f-12*S,W*.5f,H*.5f+12*S,Cyan,1.5*S);
        if(auto* Robot=Cast<APacificCharacter>(PlayerOwner->GetPawn()))
        {
            Text(Robot->GetJaegerVisual()->IsSwitchingWeapon()?TEXT("WAIT"):Robot->IsRangedAttack()?TEXT("FIRE"):TEXT("MELEE"),W*.86f,H*.77f,Amber);
            if(Robot->GetJaegerVisual()->SupportsCombatModes())
            {
                DrawRect(FLinearColor(.04f,.12f,.16f,.9f),W*.025f,H*.30f,W*.405f,H*.10f);
                Text(TEXT("V / TAP: SWITCH | Z: MELEE | X: RANGED"),W*.035f,H*.305f,Cyan,.65f);
                Text(Robot->GetWeaponModeLabel(),W*.035f,H*.335f,Amber,.65f);
                Text(Robot->GetWeaponStatusLabel(),W*.035f,H*.37f,Cyan,.65f);
            }
        }
        Text(TEXT("MELEE [F]"),W*.68f,H*.77f,Amber,.75f);
        Text(TEXT("WASD / LEFT STICK: MOVE   MOUSE / RIGHT DRAG: AIM   HOLD: FIRE"),W*.25f,H*.90f,Cyan,.65f);
    }
    auto Circle=[&](float X,float Y,float Radius,FLinearColor Color)
    {
        for(int32 Step=0;Step<48;++Step)
        {
            const float A=Step*2*PI/48,B=(Step+1)*2*PI/48;
            DrawLine(X+FMath::Cos(A)*Radius,Y+FMath::Sin(A)*Radius,X+FMath::Cos(B)*Radius,Y+FMath::Sin(B)*Radius,Color,1.5f*S);
        }
    };
    Circle(W*.14f,H*.78f,H*.12f,Cyan);
    if(!Mode->IsHuman()) { Circle(W*.885f,H*.78f,H*.105f,Amber); Circle(W*.72f,H*.78f,H*.075f,Amber); }
    Text(TEXT("MOVE"),W*.10f,H*.82f,Cyan,.85f);
}
