#pragma once
#include <algorithm>
#include <cmath>
#include <cstring>

// Pure logic for the mocap clip layer (selection chain, time warp, blend weights, bone masks).
// No Unreal dependency so Tests/jaeger_clip_test.cpp can compile it standalone.
// Assets: /Game/Mechs/<Id>/Anims/A_<Id>_<Name(Role)>, produced by Scripts/MechImport.
namespace JaegerClip
{
// Melee ids must stay 0..MeleeCount-1 (Chain::NextMelee indexes them).
enum class Id : int { MeleeA, MeleeB, MeleeC, HitChest, HitHead, Death, Walk, Run, Idle, Count };
constexpr int ClipCount = int(Id::Count);
constexpr int MeleeCount = 3;

inline const char* Name(Id Clip)
{
    switch (Clip)
    {
        case Id::MeleeA: return "Melee_A";
        case Id::MeleeB: return "Melee_B";
        case Id::MeleeC: return "Melee_C";
        case Id::HitChest: return "HitChest";
        case Id::HitHead: return "HitHead";
        case Id::Death: return "Death";
        case Id::Walk: return "Walk";
        case Id::Run: return "Run";
        case Id::Idle: return "Idle";
        default: return "";
    }
}
inline bool IsMelee(Id Clip) { return Clip == Id::MeleeA || Clip == Id::MeleeB || Clip == Id::MeleeC; }
inline bool IsLocomotion(Id Clip) { return Clip == Id::Walk || Clip == Id::Run || Clip == Id::Idle; }
inline bool IsFullBody(Id Clip) { return Clip == Id::Death || IsLocomotion(Clip); }
inline bool HoldsLastFrame(Id Clip) { return Clip == Id::Death; }
inline unsigned Bit(Id Clip) { return 1u << unsigned(Clip); }

// JaegerAttack::Cycle length and impact time. Every melee clip is trimmed by the asset
// pipeline so its impact sits at AttackImpact of its duration (see context.md contract).
constexpr double AttackLength = 1.0;
constexpr double AttackImpact = 0.35;

// Piecewise-linear warp: attack [0,.35] -> clip [0,Impact], attack [.35,1] -> clip [Impact,Duration].
// Clips without an impact stretch linearly over the whole attack.
inline double WarpAttackToClip(double AttackTime, double Impact, double Duration)
{
    const double T = std::clamp(AttackTime, 0., AttackLength);
    if (!(Duration > 0)) return 0;
    if (!(Impact > 0) || Impact >= Duration) return T / AttackLength * Duration;
    if (T <= AttackImpact) return T / AttackImpact * Impact;
    return Impact + (T - AttackImpact) / (AttackLength - AttackImpact) * (Duration - Impact);
}
// Contract clips: impact at AttackImpact * Duration, so the whole warp is one linear stretch.
inline double WarpAttackToClip(double AttackTime, double Duration)
{
    return WarpAttackToClip(AttackTime, AttackImpact * Duration, Duration);
}

inline double Smooth(double X)
{
    X = std::clamp(X, 0., 1.);
    return X * X * (3. - 2. * X);
}

// Blend weight at Time within a clip of Length: ease in over In, ease out over Out (unless held).
inline double Weight(double Time, double Length, double In, double Out, bool bHold)
{
    if (!(Length > 0) || Time < 0) return 0;
    const double Rise = In > 0 ? Smooth(Time / In) : 1.;
    if (bHold) return Rise;
    const double Fall = Out > 0 ? Smooth((Length - Time) / Out) : (Time <= Length ? 1. : 0.);
    return Rise * Fall;
}
// Playback policy: strikes/reactions play once, death holds its last frame.
enum class Playback { OneShot, Hold };
inline Playback Mode(Id Clip) { return HoldsLastFrame(Clip) ? Playback::Hold : Playback::OneShot; }
inline double SampleTime(double Elapsed, double Length, Playback)
{
    if (!std::isfinite(Elapsed) || !std::isfinite(Length) || Length <= 0) return 0;
    return std::min(std::max(0., Elapsed), Length);
}
inline double PlaybackWeight(double Elapsed, double Length, double In, double Out, Playback Policy)
{
    return Weight(Elapsed, Length, In, Out, Policy == Playback::Hold);
}
constexpr double MeleeBlendIn = 0.12, MeleeBlendOut = 0.15;
constexpr double ReactBlendIn = 0.06, ReactBlendOut = 0.2, DeathBlendIn = 0.15;

// Melee strikes cycle A -> B -> C over the clips a model actually has (bit mask by Id);
// hits alternate chest/head.
struct Chain
{
    int Melee = 0;
    int Hit = 0;
    // Id::Count when the mask holds no melee clip (caller falls back to the procedural strike).
    Id NextMelee(unsigned AvailableMask)
    {
        for (int Offset = 0; Offset < MeleeCount; ++Offset)
        {
            const int Candidate = (Melee + Offset) % MeleeCount;
            if (AvailableMask & Bit(Id(Candidate)))
            {
                Melee = (Candidate + 1) % MeleeCount;
                return Id(Candidate);
            }
        }
        return Id::Count;
    }
    Id NextHit()
    {
        const Id Clip = Hit % 2 == 0 ? Id::HitChest : Id::HitHead;
        Hit = (Hit + 1) % 2;
        return Clip;
    }
};

// Bones driven by clips (runtime names, see asset contract). Upper-body clips never touch
// legs; the death clip adds pelvis + legs. Bones a rig lacks (clavicle on Titan/Vanguard) are skipped.
inline constexpr const char* UpperBodyBones[] = {"spine", "head", "clavicle_l", "upperarm_l", "lowerarm_l", "hand_l",
    "clavicle_r", "upperarm_r", "lowerarm_r", "hand_r"};
inline constexpr const char* LowerBodyBones[] = {"pelvis", "thigh_l", "calf_l", "foot_l", "thigh_r", "calf_r", "foot_r"};
inline bool InUpperBody(const char* Bone)
{
    for (const char* Name : UpperBodyBones) if (std::strcmp(Name, Bone) == 0) return true;
    return false;
}
inline bool InLowerBody(const char* Bone)
{
    for (const char* Name : LowerBodyBones) if (std::strcmp(Name, Bone) == 0) return true;
    return false;
}
inline bool BoneDriven(Id Clip, const char* Bone) { return InUpperBody(Bone) || (IsFullBody(Clip) && InLowerBody(Bone)); }

// ---- Locomotion loops (Walk/Run). The asset pipeline rotates both loops so normalized phase 0 is
// the left foot furthest forward: Walk and Run are sampled at the same phase and blended.
inline double Wrap01(double X)
{
    if (!std::isfinite(X)) return 0;
    X -= std::floor(X);
    return X >= 1 ? 0 : X;
}
// Phase advance for a ground speed (cm/s, signed: backwards plays the loop in reverse)
// over a loop that covers CycleDistance cm per cycle.
inline double AdvancePhase(double Phase, double Speed, double CycleDistance, double Dt)
{
    if (!(CycleDistance > 1) || !std::isfinite(Speed) || !(Dt > 0)) return Wrap01(Phase);
    return Wrap01(Phase + Speed / CycleDistance * Dt);
}
// Natural ground speed of an in-place loop (cm/s at rate 1): how fast the planted foot sweeps backwards
// (-X, forward is +X). Median over the samples moving back at >= half the peak backward speed: the stance
// sweep. The slow backward drift of a foot lifting behind or retracting before landing is excluded, and ankle
// height cannot find the stance (heel-toe roll lifts the ankle; a run's swing passes at stance height).
// X = one foot over one cycle (N samples, last not repeating the first), Period = loop length (s).
inline double GroundSpeed(const double* X, int N, double Period)
{
    if (N < 4 || N > 512 || !(Period > 0)) return 0;
    const double Dt = Period / N;
    double Back[512];
    double Peak = 0;
    for (int I = 0; I < N; ++I)
    {
        Back[I] = (X[I] - X[(I + 1) % N]) / Dt;
        Peak = std::max(Peak, Back[I]);
    }
    if (!(Peak > 0)) return 0;
    int Count = 0;
    for (int I = 0; I < N; ++I) if (Back[I] >= .5 * Peak) Back[Count++] = Back[I];
    std::nth_element(Back, Back + Count / 2, Back + Count);
    return Back[Count / 2];
}
// Stride warping. The mocap loops are much faster than the mechas travel (a scaled human run is ~11 m/s):
// playing them exactly at travel speed turns into slow motion. The cadence never drops below MinRate of the
// natural rate (scaled by Weight so the loop fades out without marching on the spot); StrideScale then
// shortens the foot sweep so planted soles still match the ground. Returns the speed the loop is played at.
inline double CadenceSpeed(double Speed, double NaturalSpeed, double MinRate, double Weight)
{
    return std::max(std::abs(Speed), MinRate * std::clamp(Weight, 0., 1.) * std::max(0., NaturalSpeed));
}
// Minimum cadence (fraction of the natural rate) for the Walk and Run loops; blended by run weight.
constexpr double WalkMinRate = .65, RunMinRate = .55;
inline double StrideScale(double Speed, double Cadence)
{
    return Cadence > 0 ? std::clamp(std::abs(Speed) / Cadence, 0., 1.) : 1.;
}
// Normalized phase at which a foot lands: its furthest-forward sample (the swing ends there).
inline double ContactPhase(const double* X, int N)
{
    if (N < 2) return -1;
    int Best = 0;
    for (int I = 1; I < N; ++I) if (X[I] > X[Best]) Best = I;
    return double(Best) / N;
}
// True when the phase moved forward across Mark this frame (handles the 1 -> 0 wrap).
inline bool Crossed(double From, double To, double Mark)
{
    if (Mark < 0) return false;
    if (From <= To) return From < Mark && Mark <= To;
    return Mark > From || Mark <= To;   // wrapped
}
}
