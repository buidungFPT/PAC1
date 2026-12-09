#include "DuelHUD.h"
#include "DuelFighter.h"
#include "DuelGameMode.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"

namespace
{
    const FLinearColor Ink(.025f,.045f,.065f,.94f), Cyan(.25f,.9f,1.f), White(.86f,.94f,.97f), Muted(.45f,.60f,.66f), Amber(1.f,.60f,.18f);
    const FVector4 Controls[] = {
        FVector4(140,650,80,70), FVector4(140,800,80,70), FVector4(50,725,80,70), FVector4(230,725,80,70), FVector4(1310,720,230,120), FVector4(1400,155,140,42)
    };
}
void ADuelHUD::Box(float X,float Y,float W,float H,FLinearColor Color)
{
    DrawRect(Color,Offset.X+X*Scale,Offset.Y+Y*Scale,W*Scale,H*Scale);
}
void ADuelHUD::Text(const FString& Value,float X,float Y,float Size,FLinearColor Color)
{
    DrawText(Value,Color,Offset.X+X*Scale,Offset.Y+Y*Scale,GEngine->GetMediumFont(),Size*Scale,false);
}
void ADuelHUD::HealthBar(const FString& Name,float Health,float MaxHealth,float X,FLinearColor Color)
{
    Box(X,88,600,58,Ink);
    Text(Name,X+16,96,1.1f,White);
    Text(FString::Printf(TEXT("%03.0f / %03.0f"),Health,MaxHealth),X+450,98,.85f,Color);
    Box(X,142,600,5,FLinearColor(.14f,.2f,.24f));
    Box(X,142,600*FMath::Clamp(Health/MaxHealth,0.f,1.f),5,Color);
}
int32 ADuelHUD::GetControlAt(FVector2D Position) const
{
    Position = (Position-Offset)/Scale;
    for (int32 I=0; I<6; ++I)
    {
        const FVector4& R = Controls[I];
        if (Position.X>=R.X && Position.X<=R.X+R.Z && Position.Y>=R.Y && Position.Y<=R.Y+R.W) return I+1;
    }
    return 0;
}
void ADuelHUD::DrawHUD()
{
    Super::DrawHUD();
    if (!Canvas) return;
    Scale = FMath::Min(Canvas->SizeX/1600.f,Canvas->SizeY/900.f);
    Offset = FVector2D((Canvas->SizeX-1600*Scale)*.5f,(Canvas->SizeY-900*Scale)*.5f);
    auto* Mode = GetWorld()->GetAuthGameMode<ADuelGameMode>();
    if (!Mode || !Mode->Jaeger || !Mode->Monster) return;
    const auto& Player = Mode->Jaeger->GetVitals(); const auto& Enemy = Mode->Monster->GetVitals();
    Box(60,38,6,31,Cyan);
    Text(TEXT("IRONTIDE"),80,33,1.65f,White);
    Text(TEXT("BULWARK CORPS  /  COMBAT SIMULATION"),345,45,.8f,Muted);
    Text(TEXT("01  /  HARBOR ARENA"),1250,45,.85f,Cyan);
    HealthBar(TEXT("MECH  /  PILOT ONLINE"),Player.Health,Player.MaxHealth,60,Cyan);
    HealthBar(TEXT("SPEARBACK  /  CLASS III"),Enemy.Health,Enemy.MaxHealth,940,Amber);
    const auto Result = Mode->GetResult();
    if (Result == EDuelResult::Fighting)
    {
        if (Mode->Monster->IsWindingUp())
        {
            Box(500,182,600,68,Ink); Box(500,182,5,68,Amber);
            Text(TEXT("HEAD STRIKE INCOMING"),525,192,1.25f,Amber);
            Text(TEXT("MOVE BACK OR SIDESTEP"),525,225,.75f,White);
            Box(500,248,600*Mode->Monster->GetStrikeProgress(),3,Amber);
        }
        else
        {
            Text(TEXT("CLOSE IN. STRIKE. RETREAT."),575,190,.9f,White);
        }
        Box(550,775,500,62,Ink);
        const float Remaining = FMath::Max(0.f,float(Player.NextAttackTime-GetWorld()->GetTimeSeconds()));
        Text(Remaining>0 ? TEXT("PUNCH  /  RECOVERING") : TEXT("PUNCH  /  READY"),575,785,1.f,Remaining>0?Muted:Cyan);
        Text(TEXT("WASD / ARROWS    +    LMB / SPACE"),575,816,.7f,White);
    }
    else
    {
        Box(430,320,740,225,Ink); Box(430,320,740,5,Result==EDuelResult::Victory?Cyan:Amber);
        Text(Result==EDuelResult::Victory?TEXT("CREATURE DOWN"):TEXT("MECH DOWN"),480,360,2.f,White);
        Text(Result==EDuelResult::Victory?TEXT("The harbor holds. Good work, pilot."):TEXT("Watch the warning. Retreat before the head strike."),480,425,.95f,Muted);
        Text(TEXT("PRESS R OR TAP RESTART TO FIGHT AGAIN"),480,485,.95f,Cyan);
    }
    const TCHAR* Labels[] = {TEXT("W"),TEXT("S"),TEXT("A"),TEXT("D"),TEXT("PUNCH"),TEXT("RESTART")};
    for (int32 I=0; I<6; ++I)
    {
        const FVector4& R = Controls[I];
        Box(R.X,R.Y,R.Z,R.W,Ink);
        Box(R.X,R.Y,R.Z,2,I==4?Cyan:Muted);
        Text(Labels[I],R.X+(I==4?55: I==5?16:30),R.Y+(I==4?35: I==5?10:22),I==4?1.45f:.95f,I==4?Cyan:White);
    }
    Text(TEXT("MOVE"),140,740,.72f,Muted);
    Text(TEXT("TAP TO STRIKE"),1357,811,.65f,Muted);
    Text(TEXT("PROTOTYPE  /  ORIGINAL GAME BALANCING  /  PLACEHOLDER MODELS"),530,870,.62f,Muted);
}
