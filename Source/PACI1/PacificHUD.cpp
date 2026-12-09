#include "PacificHUD.h"
#include "PacificArena.h"
#include "PacificCharacter.h"
#include "PacificController.h"
#include "JaegerVisualComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"

void APacificHUD::Ring(FVector2D Center, float Radius, FLinearColor Color, float Thickness)
{
    constexpr int32 Segments = 48;
    for (int32 Index = 0; Index < Segments; ++Index)
    {
        const float A = Index * 2.f * PI / Segments;
        const float B = (Index + 1) * 2.f * PI / Segments;
        DrawLine(Center.X + FMath::Cos(A) * Radius, Center.Y + FMath::Sin(A) * Radius,
            Center.X + FMath::Cos(B) * Radius, Center.Y + FMath::Sin(B) * Radius, Color, Thickness);
    }
}

void APacificHUD::DrawHUD()
{
    Super::DrawHUD();
    if (!Canvas || !PlayerOwner) return;
    auto* Mech = Cast<APacificCharacter>(PlayerOwner->GetPawn());
    auto* MechControls = Cast<APacificController>(PlayerOwner);
    if (!Mech || !MechControls) return;
    const float W = Canvas->SizeX;
    const float H = Canvas->SizeY;
    const float Scale = H / 720.f;
    const FLinearColor Teal(.18f, .9f, .88f, .85f);
    const FLinearColor MechAmber(1.f, .62f, .16f, .95f);
    const FLinearColor MechMuted(.55f, .7f, .74f, .65f);
    const FVector2D Center(W * .5f, H * .5f);
    const FHitResult Hit = Mech->GetAimHit();
    const auto* Target = Cast<APacificTarget>(Hit.GetActor());
    const FLinearColor AimColor = Target && Target->IsAlive() ? MechAmber : Teal;
    const float Gap = 7.f * Scale;
    const float Arm = 16.f * Scale;
    const float Line = FMath::Max(1.f, 1.6f * Scale);
    DrawLine(Center.X - Arm, Center.Y, Center.X - Gap, Center.Y, AimColor, Line);
    DrawLine(Center.X + Gap, Center.Y, Center.X + Arm, Center.Y, AimColor, Line);
    DrawLine(Center.X, Center.Y - Arm, Center.X, Center.Y - Gap, AimColor, Line);
    DrawLine(Center.X, Center.Y + Gap, Center.X, Center.Y + Arm, AimColor, Line);
    if (Mech->GetHitFeedback() > 0)
    {
        for (int32 X : {-1, 1})
            for (int32 Y : {-1, 1})
                DrawLine(Center.X + X * 19 * Scale, Center.Y + Y * 19 * Scale,
                    Center.X + X * 27 * Scale, Center.Y + Y * 27 * Scale, MechAmber, 2 * Scale);
    }
    UFont* Font = GEngine->GetSmallFont();
    auto Label = [this, Font, Scale](const FString& Text, FLinearColor Color, float X, float Y)
    {
        DrawText(Text, Color, X, Y, Font, 1.25f * Scale);
    };
    Label(TEXT("PACIFIC // TRAINING YARD"), Teal, W * .035f, H * .04f);
    Label(FString::Printf(TEXT("TARGETS %02d   SHOTS %04d"), Mech->GetKills(), Mech->GetShotsFired()),
        MechMuted, W * .035f, H * .085f);
    DrawRect(FLinearColor(.015f, .03f, .04f, .8f), W * .025f, H * .125f, W * .3f, H * .065f);
    Label(TEXT("<"), Teal, W * .045f, H * .14f);
    Label(Mech->GetJaegerName(), Teal, W * .09f, H * .14f);
    Label(TEXT(">"), Teal, W * .29f, H * .14f);
    Label(TEXT("Q / E  OR  1 - 7 : SELECT MECHA"), MechMuted, W * .035f, H * .205f);
    if (Mech->GetJaegerVisual()->SupportsCombatModes())
    {
        DrawRect(FLinearColor(.015f, .03f, .04f, .8f), W*.035f, H*.245f, W*.365f, H*.11f);
        Label(TEXT("V / TAP: SWITCH | Z: MELEE | X: RANGED"), Teal, W*.045f, H*.25f);
        Label(Mech->GetWeaponModeLabel(), MechAmber, W*.045f, H*.28f);
        Label(Mech->GetWeaponStatusLabel(), MechMuted, W*.045f, H*.315f);
    }
    const FString Range = Hit.bBlockingHit
        ? FString::Printf(TEXT("%.0f m"), Hit.Distance / 100.f) : TEXT("-- m");
    Label(Range, AimColor, Center.X + 24 * Scale, Center.Y + 22 * Scale);
    if (Target && Target->IsAlive())
    {
        const float BarWidth = 150 * Scale;
        DrawRect(FLinearColor(.015f, .03f, .04f, .8f), Center.X - BarWidth * .5f,
            Center.Y - 48 * Scale, BarWidth, 7 * Scale);
        DrawRect(MechAmber, Center.X - BarWidth * .5f, Center.Y - 48 * Scale,
            BarWidth * Target->GetHealthFraction(), 7 * Scale);
        Label(FString::Printf(TEXT("TARGET  %.0f%%"), Target->GetHealthFraction() * 100.f),
            MechAmber, Center.X - BarWidth * .5f, Center.Y - 76 * Scale);
    }

    const auto& Touch = MechControls->GetTouchControls();
    const auto RestStick = PacificControls::StickCenter(W, H);
    const FVector2D StickCenter = Touch.MoveFinger >= 0
        ? FVector2D(Touch.Origin.x, Touch.Origin.y) : FVector2D(RestStick.x, RestStick.y);
    const float StickRadius = H * .12f;
    Ring(StickCenter, StickRadius, FLinearColor(.2f, .7f, .75f, .3f), Line);
    Ring(StickCenter + FVector2D(Touch.Stick.x, Touch.Stick.y) * StickRadius,
        H * .035f, Teal, Line);
    const auto FirePoint = PacificControls::FireCenter(W, H);
    const FVector2D FireCenter(FirePoint.x, FirePoint.y);
    Ring(FireCenter, H * .105f, Touch.IsFiring() ? MechAmber : Teal, 2 * Scale);
    Ring(FireCenter, H * .085f, FLinearColor(.18f, .9f, .88f, .25f), Line);
    Label(Mech->GetJaegerVisual()->IsSwitchingWeapon() ? TEXT("WAIT") : Mech->IsRangedAttack() ? TEXT("FIRE") : TEXT("MELEE"), Touch.IsFiring() ? MechAmber : Teal, FireCenter.X - 20 * Scale, FireCenter.Y - 10 * Scale);
    const auto RunPoint = PacificControls::RunCenter(W, H);
    const FLinearColor RunColor = Mech->IsRunningRequested() ? MechAmber : Teal;
    Ring(FVector2D(RunPoint.x, RunPoint.y), H * .055f, RunColor, 2 * Scale);
    Label(TEXT("RUN"), RunColor, RunPoint.x - 15 * Scale, RunPoint.y - 10 * Scale);
    Label(TEXT("MOVE"), MechMuted, W * .11f, H * .94f);
    Label(TEXT("DRAG TO AIM"), MechMuted, W * .61f, H * .94f);
    Label(TEXT("WASD  MOVE   |   SHIFT  RUN   |   MOUSE  AIM   |   HOLD LMB  ATTACK"), MechMuted, W * .35f, H * .04f);
}
