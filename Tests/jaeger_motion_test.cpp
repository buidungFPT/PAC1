#include "../Source/PACI1/JaegerMotion.h"
#include <cassert>
#include <cmath>
#include <iostream>

int main()
{
    using namespace JaegerMotion;
    // Airborne toe clearance reverses before landing and never tilts a sole
    // at contact; neither endpoint introduces an angular velocity jump.
    assert(SwingPitch(0, 12) == 0 && std::abs(SwingPitch(1, 12)) < 1e-8);
    assert(SwingPitch(.25, 12) > 0 && SwingPitch(.75, 12) < 0);
    assert(std::abs(SwingPitch(.0001, 12)) < 1e-6);
    assert(std::abs(SwingPitch(.9999, 12)) < 1e-6);
    InertialAxis Fine, Coarse;
    for (int I = 0; I < 120; ++I) Fine.Advance(-3, 1.0/120, .22);
    for (int I = 0; I < 10; ++I) Coarse.Advance(-3, .1, .22);
    assert(Fine.Position < -2.9 && Fine.Position >= -3);
    assert(std::abs(Fine.Position-Coarse.Position) < 1e-8);
    for (int I = 0; I < 1200; ++I) Fine.Advance(0, 1.0/120, .22);
    assert(std::abs(Fine.Position) < 1e-8 && std::abs(Fine.Velocity) < 1e-8);
    // Reach-driven contact planning: intent alone cannot march on the spot.
    ContactPlanner Planner;
    for (int I=0; I<600; ++I) Planner.Advance(1./60, 0, 0, .35, .1);
    assert(Planner.Phase == ContactPhase::Planted && !Planner.Lifted);
    // Load the opposite support before lifting the most displaced foot.
    Planner.Advance(.01, .2, 1.2, .35, .1);
    assert(Planner.Side == 1 && Planner.Phase == ContactPhase::Loading && !Planner.Lifted);
    for (int I=0; I<60 && !Planner.Lifted; ++I) Planner.Advance(.01, .2, 1.2, .35, .1);
    assert(Planner.Lifted && Planner.Load > .95);
    // A released movement request still completes its in-flight contact.
    bool Contact = false;
    for (int I=0; I<200; ++I) {
        Planner.Advance(.01, 0, 0, .35, .1);
        Contact = Contact || Planner.Landed;
    }
    assert(Contact && Planner.Phase == ContactPhase::Planted && Planner.Load < .001);
    assert(SwingLift(.05) < .05 && SwingLift(.5) > .99);
    assert(std::abs(SmootherStep(0)) < 1e-8 && std::abs(SmootherStep(1)-1) < 1e-8);
    // Hitch completes only the selected flight; stale geometric errors cannot
    // initiate another contact until its anchors have been consumed by caller.
    Planner.Advance(1, 2, .2, .25, .01);
    assert(Planner.Lifted && Planner.Landed && Planner.LandSide == 0);
    assert(Planner.Phase == ContactPhase::Planted);
    // A landing inside a hitch must release support for the rest of that
    // frame, matching fine updates (including a non-substep-aligned contact).
    ContactPlanner Hitch, FineContact;
    Hitch.Phase = ContactPhase::Airborne;
    Hitch.Time = .333;
    Hitch.Duration = .35;
    Hitch.Load = .97;
    FineContact = Hitch;
    Hitch.Advance(.25, 0, 0, .35, .1);
    for (int I=0; I<250; ++I) FineContact.Advance(.001, 0, 0, .35, .1);
    assert(Hitch.Landed && Hitch.Phase == ContactPhase::Planted);
    assert(std::abs(Hitch.Load-FineContact.Load) < 1e-9);
    ContactPlanner Cancelled;
    Cancelled.Advance(.01, 2, 0, .3, .1);
    Cancelled.Advance(.01, 0, 0, .3, .1);
    assert(Cancelled.Phase == ContactPhase::Planted && !Cancelled.Lifted);
    // Smooth endpoint positions also have zero velocity and acceleration.
    double LastTravel = 0;
    for (int I=0; I<=1000; ++I) {
        const double Travel = SmootherStep(I/1000.);
        assert(std::isfinite(Travel) && Travel >= LastTravel);
        LastTravel = Travel;
    }
    assert(SmootherStep(.0001) < 1e-9);
    double LastFlight = 0;
    for (int I=1; I<=1000; ++I) {
        const double Travel = FlightTravel(I/1000.);
        assert(Travel >= LastFlight && (Travel-LastFlight)*1000 <= 1.334);
        LastFlight = Travel;
    }
    assert(FlightTravel(.0001) < 1e-12 && 1-FlightTravel(.9999) < 1e-12);
    const auto RunStart = SampleRunStride(0), HeelRecovery = SampleRunStride(.25);
    const auto KneeDrive = SampleRunStride(.5), RunEnd = SampleRunStride(1);
    assert(RunStart.Recovery == 0 && RunEnd.Recovery == 0);
    assert(HeelRecovery.Recovery < -20 && HeelRecovery.SolePitch < -20);
    assert(KneeDrive.Recovery < -10 && KneeDrive.Clearance == 1);
    assert(KneeDrive.Shoulder > 35 && KneeDrive.ElbowCoil == 1);
    assert(RunStart.Shoulder == 0 && RunEnd.Shoulder == 0);
    double LastRecovery = SampleRunStride(.25).Recovery;
    for (int I=251; I<=1000; ++I) {
        const double Recovery = SampleRunStride(I/1000.).Recovery;
        // Return peak <=24*1.875/.75 =60 normalized cm, versus180
        // from the previous quarter-flight return.
        assert(Recovery >= LastRecovery && (Recovery-LastRecovery)*1000 <= 60.01);
        LastRecovery = Recovery;
    }
    assert(TurnOpening(90) == 25 && TurnOpening(-180) == -25);
    assert(TurnContactDrive(0) == 0 && TurnContactDrive(1) == 0);
    assert(TurnContactDrive(.4) > .99);
    const auto Rest = CoordinateBody(0, 0, 0, 0, 0, 0, 0);
    assert(Rest.Pitch == 0 && Rest.Roll == 0 && Rest.ArmStroke == 0);
    const auto LeftSupport = CoordinateBody(.5, 1, 1, 1, 1, 0, 0);
    const auto RightSupport = CoordinateBody(-.5, 1, 0, 1, 1, 0, 0);
    assert(LeftSupport.Lateral == -RightSupport.Lateral);
    assert(LeftSupport.Roll == -RightSupport.Roll);
    assert(LeftSupport.HipYaw == -RightSupport.HipYaw && LeftSupport.Yaw == -RightSupport.Yaw);
    assert(LeftSupport.Pitch < -6 && LeftSupport.ArmStroke > 8);
    const auto Straight = SolveKnee(100, 100, 190);
    assert(std::abs(Straight.Along * Straight.Along + Straight.Out * Straight.Out - 10000) < 1e-4);
    const auto Unreachable = SolveKnee(100, 80, 900);
    assert(std::isfinite(Unreachable.Out) && Unreachable.Out >= 0);
    const auto TooClose = SolveKnee(100, 80, 0);
    assert(std::isfinite(TooClose.Out));
    assert(NextModel(6, 1, 7) == 0);
    assert(NextModel(0, -1, 7) == 6);
    assert(NextModel(0, 1, 0) == -1);
    assert(SelectionDirection(50, 155, 1000, 1000) == -1);
    assert(SelectionDirection(300, 155, 1000, 1000) == 1);
    assert(SelectionDirection(500, 500, 1000, 1000) == 0);
    std::cout << "Jaeger motion: PASS\n";
}
