#include "../Source/PACI1/JaegerClip.h"
#include "../Source/PACI1/JaegerAttack.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <string>
int main()
{
    using namespace JaegerClip;
    constexpr unsigned All = 7, OnlyA = 1, AAndC = 5, OnlyB = 2, None = 0;
    // Chain: cycles over the melee clips that exist, in A -> B -> C order.
    {
        Chain chain;
        const Id expected[] = {Id::MeleeA, Id::MeleeB, Id::MeleeC, Id::MeleeA, Id::MeleeB, Id::MeleeC, Id::MeleeA};
        for (Id want : expected) assert(chain.NextMelee(All) == want);
        Chain single;
        for (int i = 0; i < 5; ++i) assert(single.NextMelee(OnlyA) == Id::MeleeA);
        Chain gap;
        const Id gapped[] = {Id::MeleeA, Id::MeleeC, Id::MeleeA, Id::MeleeC};
        for (Id want : gapped) assert(gap.NextMelee(AAndC) == want);
        Chain middle;
        for (int i = 0; i < 3; ++i) assert(middle.NextMelee(OnlyB) == Id::MeleeB);
        Chain empty;
        assert(empty.NextMelee(None) == Id::Count && empty.NextMelee(None) == Id::Count);
        assert(empty.NextMelee(OnlyA) == Id::MeleeA);   // clips appearing later are picked up
        // Hit/death bits never leak into the melee chain.
        Chain hits;
        assert(hits.NextMelee(Bit(Id::HitChest) | Bit(Id::Death)) == Id::Count);
        assert(chain.NextHit() == Id::HitChest && chain.NextHit() == Id::HitHead && chain.NextHit() == Id::HitChest);
    }
    assert(std::string(Name(Id::MeleeA)) == "Melee_A" && std::string(Name(Id::MeleeB)) == "Melee_B"
        && std::string(Name(Id::MeleeC)) == "Melee_C");
    assert(std::string(Name(Id::HitChest)) == "HitChest" && std::string(Name(Id::HitHead)) == "HitHead"
        && std::string(Name(Id::Death)) == "Death");
    assert(IsMelee(Id::MeleeC) && !IsMelee(Id::HitHead) && !IsMelee(Id::Death));
    assert(IsFullBody(Id::Death) && !IsFullBody(Id::MeleeA) && HoldsLastFrame(Id::Death) && !HoldsLastFrame(Id::HitChest));

    // Time warp: every contract clip (impact at 35% of its duration) maps attack t=.35 onto its impact.
    for (double duration : {0.4, 0.8, 1.0, 1.6, 2.5})
    {
        const double impact = AttackImpact * duration;
        assert(std::fabs(WarpAttackToClip(AttackImpact, duration) - impact) < 1e-9);
        assert(WarpAttackToClip(0, duration) == 0);
        assert(std::fabs(WarpAttackToClip(1, duration) - duration) < 1e-9);
        // 1:1 stretch of the 1.0 s attack onto the clip.
        assert(std::fabs(WarpAttackToClip(.5, duration) - .5 * duration) < 1e-9);
        double previous = -1;
        for (int i = 0; i <= 100; ++i)
        {
            const double v = WarpAttackToClip(i / 100., duration);
            assert(v >= previous);
            previous = v;
        }
    }
    // A clip whose impact is off 35% is piecewise-warped so its impact still lands at t=.35.
    assert(std::fabs(WarpAttackToClip(AttackImpact, .5, 1.2) - .5) < 1e-9);
    assert(std::fabs(WarpAttackToClip(1, .5, 1.2) - 1.2) < 1e-9);
    // Same frame the JaegerAttack cycle reports impact, the warped clip is at its impact pose.
    for (double duration : {0.6, 1.4})
    {
        JaegerAttack::Cycle cycle;
        cycle.Advance(.01, true);
        bool seen = false;
        for (int i = 0; i < 200 && cycle.Active; ++i)
        {
            const bool impact = cycle.Advance(.01, false);
            if (impact)
            {
                seen = true;
                assert(std::fabs(WarpAttackToClip(cycle.Time, duration) - AttackImpact * duration) < duration * .02);
            }
        }
        assert(seen);
    }
    // No impact: linear stretch over the attack; degenerate inputs are safe.
    assert(std::fabs(WarpAttackToClip(.5, -1, 2.0) - 1.0) < 1e-9);
    assert(WarpAttackToClip(.5, .3, 0) == 0 && WarpAttackToClip(-1, .3, 1) == 0 && WarpAttackToClip(.5, 0) == 0);
    assert(std::fabs(WarpAttackToClip(5, .3, 1) - 1) < 1e-9);

    // Blend weights: 0 at the ends, 1 in the middle, hold keeps 1 after the end.
    assert(Weight(0, 1, .12, .15, false) == 0 && Weight(1, 1, .12, .15, false) == 0);
    assert(Weight(.5, 1, .12, .15, false) == 1);
    assert(Weight(.06, 1, .12, .15, false) > 0 && Weight(.06, 1, .12, .15, false) < 1);
    assert(Weight(.95, 1, .12, .15, false) > 0 && Weight(.95, 1, .12, .15, false) < 1);
    assert(Weight(10, 2.5, DeathBlendIn, 0, true) == 1 && Weight(0, 2.5, DeathBlendIn, 0, true) == 0);
    assert(Weight(1, 0, .1, .1, false) == 0 && Weight(-1, 1, .1, .1, false) == 0);
    double previous = 0;
    for (int i = 0; i <= 12; ++i) { const double w = Weight(i * .01, 1, .12, .15, false); assert(w >= previous); previous = w; }

    // Masks: upper body never includes legs; death adds pelvis + legs; root is never driven.
    for (const char* bone : {"spine", "head", "clavicle_l", "upperarm_l", "hand_r", "lowerarm_r"})
        assert(BoneDriven(Id::MeleeA, bone) && BoneDriven(Id::Death, bone));
    for (const char* bone : {"pelvis", "thigh_l", "foot_r", "calf_r"})
        assert(!BoneDriven(Id::HitChest, bone) && !BoneDriven(Id::MeleeC, bone) && BoneDriven(Id::Death, bone));
    assert(!BoneDriven(Id::Death, "root") && !BoneDriven(Id::MeleeA, "pinky") && !BoneDriven(Id::Death, "sword_r"));

    // Locomotion loops: own ids after Death (melee ids stay 0..2), drive the whole body, never in the melee chain.
    assert(int(Id::MeleeA) == 0 && int(Id::MeleeC) == 2 && int(Id::Walk) > int(Id::Death) && int(Id::Run) > int(Id::Death));
    assert(std::string(Name(Id::Walk)) == "Walk" && std::string(Name(Id::Run)) == "Run");
    assert(IsLocomotion(Id::Walk) && IsLocomotion(Id::Run) && !IsLocomotion(Id::Death) && !IsMelee(Id::Walk));
    for (const char* bone : {"pelvis", "thigh_l", "foot_r", "spine", "hand_l"})
        assert(BoneDriven(Id::Walk, bone) && BoneDriven(Id::Run, bone));
    {
        Chain loco;
        assert(loco.NextMelee(Bit(Id::Walk) | Bit(Id::Run)) == Id::Count);
    }
    // Phase: wraps into [0,1), runs backwards for negative speed, ignores bad input.
    assert(Wrap01(1.25) == .25 && Wrap01(-.25) == .75 && Wrap01(1.0) == 0 && Wrap01(NAN) == 0);
    assert(std::abs(AdvancePhase(.9, 100, 200, .5) - .15) < 1e-12);    // 100 cm/s over a 200 cm cycle: +.25
    assert(std::abs(AdvancePhase(.1, -100, 200, .5) - .85) < 1e-12);
    assert(AdvancePhase(.3, 100, 0, .5) == .3 && AdvancePhase(.3, NAN, 200, .5) == .3);
    // Ground speed: stance sweeps back 120 cm in half the cycle (200 cm/s), then the swing returns it; a slow
    // backward drift (lifting foot) is not the stance.
    {
        constexpr int N = 40;
        constexpr double Period = 1.2;
        double X[N];
        for (int i = 0; i < N; ++i)
            X[i] = i < N / 2 ? 60 - 120.0 * i / (N / 2) : -60 + 120.0 * (i - N / 2) / (N / 2);
        assert(std::abs(GroundSpeed(X, N, Period) - 200) < 1e-6);
        assert(GroundSpeed(X, 3, Period) == 0 && GroundSpeed(X, N, 0) == 0);
        double drift[N];
        for (int i = 0; i < N; ++i) drift[i] = X[i];
        for (int i = N / 2; i < N / 2 + 6; ++i) drift[i] = -60 - 2.0 * (i - N / 2);   // creeps back 2 cm/sample
        for (int i = N / 2 + 6; i < N; ++i) drift[i] = -72 + 132.0 * (i - N / 2 - 6) / (N / 2 - 6);
        assert(std::abs(GroundSpeed(drift, N, Period) - 200) < 1e-6);
        // Lands at its furthest-forward sample (0 here), shifted loops shift the contact phase.
        assert(ContactPhase(X, N) == 0);
        double shifted[N];
        for (int i = 0; i < N; ++i) shifted[i] = X[(i + N - 10) % N];
        assert(std::abs(ContactPhase(shifted, N) - 10.0 / N) < 1e-12);
        assert(std::abs(GroundSpeed(shifted, N, Period) - 200) < 1e-6);
        assert(ContactPhase(X, 1) == -1);
    }
    // Stride warping: fast travel plays at travel speed with a full stride; slow travel keeps MinRate cadence
    // with a proportionally shorter stride (planted sole speed = cadence * stride = travel speed).
    assert(CadenceSpeed(300, 200, .5, 1) == 300 && StrideScale(300, 300) == 1);
    assert(CadenceSpeed(40, 200, .5, 1) == 100 && std::abs(StrideScale(40, 100) - .4) < 1e-12);
    assert(std::abs(CadenceSpeed(40, 200, .5, 1) * StrideScale(40, CadenceSpeed(40, 200, .5, 1)) - 40) < 1e-12);
    assert(CadenceSpeed(0, 200, .5, 0) == 0 && StrideScale(0, 0) == 1);   // faded out: no marching on the spot
    assert(CadenceSpeed(-40, 200, .5, 1) == 100);                          // direction comes from the caller
    assert(CadenceSpeed(10, 200, .5, .5) == 50);
    // Crossing a contact mark, including across the wrap.
    assert(Crossed(.1, .3, .2) && !Crossed(.1, .3, .4) && Crossed(.9, .05, .95) && Crossed(.9, .05, .02)
        && !Crossed(.9, .05, .5) && !Crossed(.1, .3, -1));
    std::cout << "Jaeger clip tests passed\n";
}
