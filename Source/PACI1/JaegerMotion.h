#pragma once
#include <algorithm>
#include <cmath>

namespace JaegerMotion
{
struct Knee { double Along; double Out; double Distance; };
inline double SmootherStep(double T)
{
    T = std::clamp(T, 0.0, 1.0);
    return T*T*T*(T*(T*6-15)+10);
}
inline double SwingLift(double T)
{
    // Zero velocity at lift-off/touchdown, with a broad clearance plateau.
    return T < .5 ? SmootherStep(T*2) : SmootherStep((1-T)*2);
}
inline double SwingPitch(double T, double Degrees)
{
    T = std::clamp(T, 0.0, 1.0);
    return Degrees * SwingLift(T) * std::sin(2*3.14159265358979323846*T);
}
inline double FlightTravel(double T)
{
    T = std::clamp(T, 0.0, 1.0);
    constexpr double Ramp = .25;
    const auto Integral = [](double X) { return X*X*X*X*(2.5-3*X+X*X); };
    if (T < Ramp) return Ramp*Integral(T/Ramp)/(1-Ramp);
    if (T > 1-Ramp) return 1-Ramp*Integral((1-T)/Ramp)/(1-Ramp);
    return (T-Ramp*.5)/(1-Ramp);
}
inline double TurnContactDrive(double Progress)
{
    return SmootherStep(Progress/.2)*(1-SmootherStep((Progress-.7)/.3));
}
inline double TurnOpening(double HeadingError) { return std::clamp(HeadingError,-25.0,25.0); }
struct RunStride
{
    double Travel, Clearance, Recovery, SolePitch, Shoulder, ElbowCoil, Drive;
};
inline RunStride SampleRunStride(double Phase)
{
    const double T = std::clamp(Phase,0.0,1.0);
    // Recover the heel behind the planted position before driving the knee
    // through. This is a different trajectory, not a taller walking arc.
    // Lift the heel quickly, but recover its backward offset over the whole
    // remaining flight; returning it by midflight adds a velocity spike on
    // top of the already fastest forward travel section.
    const double Recovery = T < .25 ? SmootherStep(T/.25)
        : 1-SmootherStep((T-.25)/.75);
    const double Power = SwingLift(T);
    return {FlightTravel(T), Power, -24*Recovery,
        -25*Recovery+10*SwingLift(std::clamp((T-.5)*2,0.0,1.0)),
        38*Power, Power, Power};
}
struct InertialAxis
{
    double Position = 0, Velocity = 0;
    void Advance(double Target, double Delta, double Response)
    {
        if (Delta <= 0 || !std::isfinite(Delta)) return;
        // Exact critically damped response: stable across hitches and frame rates.
        const double Omega = 2/std::max(.01, Response);
        const double Offset = Position-Target;
        const double Impulse = Velocity+Omega*Offset;
        const double Decay = std::exp(-Omega*Delta);
        Position = Target+(Offset+Impulse*Delta)*Decay;
        Velocity = (Velocity-Omega*Impulse*Delta)*Decay;
    }
};
enum class ContactPhase { Planted, Loading, Airborne };
// Contact errors, rather than a repeating clock, schedule each individual step.
struct ContactPlanner
{
    ContactPhase Phase = ContactPhase::Planted;
    int Side = 0;
    double Time = 0, Load = 0, Progress = 0, Duration = .35;
    bool Lifted = false, Landed = false;
    int LiftSide = -1, LandSide = -1;
    void Advance(double Delta, double LeftError, double RightError, double FlightTime, double LoadResponse)
    {
        Lifted = Landed = false;
        LiftSide = LandSide = -1;
        if (Delta <= 0 || !std::isfinite(Delta)) return;
        // Simulate at most one second after an exceptional suspension. Ordinary
        // hitches consume their entire interval, including post-contact release.
        for (double Remaining = std::min(Delta, 1.0); Remaining > 1e-9;)
        {
            const double Dt = Phase == ContactPhase::Airborne
                ? std::min({Remaining, .01, std::max(0.0, Duration-Time)})
                : std::min(Remaining, .01);
            Remaining -= Dt;
            if (Phase == ContactPhase::Planted && Load < .08 && std::max(LeftError, RightError) >= 1)
            {
                Side = RightError > LeftError ? 1 : 0;
                Phase = ContactPhase::Loading;
                Time = 0;
                Duration = std::clamp(FlightTime, .16, .65);
            }
            const double Target = Phase == ContactPhase::Planted ? 0 : 1;
            Load += (Target-Load)*(1-std::exp(-Dt/std::max(.005, LoadResponse)));
            if (Phase == ContactPhase::Loading && std::max(LeftError, RightError) < .15)
                Phase = ContactPhase::Planted; // unloaded request can be cancelled
            if (Phase == ContactPhase::Loading && Load >= .96)
            {
                Phase = ContactPhase::Airborne;
                Time = Progress = 0;
                Lifted = true;
                LiftSide = Side;
            }
            if (Phase == ContactPhase::Airborne)
            {
                Time += Dt;
                Progress = std::min(1.0, Time/Duration);
                if (Time >= Duration-1e-12)
                {
                    Phase = ContactPhase::Planted;
                    Landed = true;
                    LandSide = Side;
                }
            }
            // Geometry has not yet consumed this landing; never start another
            // flight from stale anchor errors in the same rendering frame.
            if (Landed)
            {
                // Anchors cannot be reconsidered until the caller consumes
                // this event, but support continues unloading in real time.
                Load *= std::exp(-Remaining/std::max(.005, LoadResponse));
                break;
            }
        }
    }
};
struct BodyPose
{
    double HipYaw, Pitch, Yaw, Roll, Lateral, Forward, ArmStroke;
};
inline BodyPose CoordinateBody(double Stride, double SupportLoad, int SwingSide,
    double SpeedRatio, double Run, double Turn, double InertialPitch)
{
    Stride = std::clamp(Stride, -1.0, 1.0);
    Run = std::clamp(Run, 0.0, 1.0);
    const double Activity = std::clamp(std::max(std::abs(SpeedRatio), std::abs(Turn)), 0.0, 1.0);
    const double Support = std::clamp(SupportLoad, 0.0, 1.0)*(SwingSide == 0 ? 1 : -1);
    // The support triangle shifts the hips first; torso and arms oppose its
    // angular momentum. Every output vanishes with settled contacts/momentum.
    const double CounterTurn = Stride*(3+4*Run);
    return {-CounterTurn, (1-Run)*2*std::clamp(SpeedRatio,-1.0,1.0)-10*Run+InertialPitch,
        CounterTurn*.85-Turn, -Support*Activity*(1.2+Run*.6),
        Support*2, Run*2.5, Stride*(7+14*Run)};
}
inline Knee SolveKnee(double Upper, double Lower, double RequestedDistance)
{
    Upper = std::max(.01, Upper);
    Lower = std::max(.01, Lower);
    const double Distance = std::clamp(RequestedDistance,
        std::abs(Upper - Lower) + .001, Upper + Lower - .001);
    const double Along = (Upper * Upper - Lower * Lower + Distance * Distance) / (2 * Distance);
    return {Along, std::sqrt(std::max(0.0, Upper * Upper - Along * Along)), Distance};
}
inline int NextModel(int Current, int Direction, int Count)
{
    if (Count <= 0) return -1;
    return ((Current + Direction) % Count + Count) % Count;
}
inline int SelectionDirection(double X, double Y, double Width, double Height)
{
    if (Width <= 0 || Height <= 0 || Y < Height * .125 || Y > Height * .19) return 0;
    if (X >= Width * .025 && X <= Width * .08) return -1;
    if (X >= Width * .27 && X <= Width * .325) return 1;
    return 0;
}
}
