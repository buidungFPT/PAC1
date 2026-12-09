#include "../Source/PACI1/ControlModel.h"
#include <cmath>
#include <iostream>
#include <cstdlib>

static void Check(bool result, const char* message)
{
    if (!result) { std::cerr << "FAIL: " << message << '\n'; std::exit(1); }
}
int main()
{
    using namespace PacificControls;
    TouchState controls;
    controls.Begin(0, {179.2, 561.6}, 1280, 720);
    controls.Move(0, {179.2, 461.6}, 720);
    Check(controls.Stick.y < -0.9, "left drag moves robot");
    controls.Move(0, {1180, 1650}, 720);
    Check(std::abs(controls.Stick.Length() - 1.0) < 0.0001, "diagonal drag stays on unit circle");
    controls.Move(0, {180, 562}, 720);
    Check(controls.Stick.Length() == 0, "small finger jitter is deadzone");
    controls.Begin(1, {850, 300}, 1280, 720);
    controls.Move(1, {900, 325}, 720);
    Check(controls.ConsumeLook().x > 0, "right finger rotates camera");
    Check(controls.ConsumeLook().Length() == 0, "look delta consumed once");
    controls.Begin(2, FireCenter(1280, 720), 1280, 720);
    Check(controls.IsFiring(), "third finger fires while moving and aiming");
    controls.End(1);
    Check(controls.IsFiring() && controls.MoveFinger == 0, "release aim preserves fire and movement");
    controls.End(0);
    Check(controls.Stick.Length() == 0 && controls.IsFiring(), "release move stops stick only");
    controls.Move(2, {100, 100}, 720);
    Check(controls.IsFiring(), "fire ownership follows original finger outside button");
    controls.End(2);
    Check(!controls.IsFiring(), "release fire stops weapon");
    controls.Begin(3, FireCenter(1920, 1080), 1920, 1080);
    Check(controls.IsFiring(), "fire button scales to viewport");
    controls.Reset();
    Check(!controls.IsFiring() && controls.MoveFinger == -1 && controls.AimFinger == -1,
          "focus loss clears all fingers");
    controls.Begin(4, {40, 100}, 0, 0);
    Check(controls.MoveFinger == -1, "invalid viewport ignored");
    controls.Begin(0, {179.2, 561.6}, 1280, 720);
    controls.Begin(0, FireCenter(1280, 720), 1280, 720);
    Check(!controls.IsFiring(), "one finger cannot own two roles on duplicate begin");
    controls.Begin(1, {850, 300}, 1280, 720);
    controls.Move(1, {900, 300}, 720);
    controls.End(1);
    Check(controls.ConsumeLook().x > 0, "release preserves final pending aim delta");
    controls.Reset();
    controls.Begin(0, {270, 975}, 1920, 1080);
    controls.Move(0, {268.8, 692.4}, 1080);
    Check(controls.Stick.y < -.9, "joystick movement scales with viewport height");
    controls.Begin(1, {1100, 300}, 1920, 1080);
    controls.Begin(2, FireCenter(1920, 1080), 1920, 1080);
    controls.Begin(3, {1200, 300}, 1920, 1080);
    Check(controls.AimFinger == 1, "extra finger cannot steal aiming role");
    controls.End(2);
    Check(controls.MoveFinger == 0 && controls.AimFinger == 1 && !controls.IsFiring(), "release fire preserves both other roles");
    controls.Reset();
    controls.Move(0, {500, 400}, 720);
    Check(controls.Stick.Length() == 0 && controls.ConsumeLook().Length() == 0, "stale motion after reset ignored");
    controls.Reset();
    controls.Begin(0, {100,600},1280,720);
    Check(std::abs(controls.Origin.x-179.2)<.001 && std::abs(controls.Origin.y-561.6)<.001, "fixed joystick matches HUD");
    controls.Reset();
    controls.Move(-1,{500,500},720);
    Check(controls.Stick.Length()==0 && controls.Look.Length()==0,"invalid finger ignored");
    controls.Reset();
    const Vec2 run = RunCenter(1280, 720);
    controls.Begin(3, run, 1280, 720);
    Check(controls.IsRunning() && controls.RunFinger == 3, "run tap toggles before movement starts");
    Check(controls.MoveFinger == -1 && controls.AimFinger == -1, "run finger owns only run button");
    controls.Begin(3, run, 1280, 720);
    controls.Begin(4, run, 1280, 720);
    Check(controls.IsRunning() && controls.RunFinger == 3, "duplicate or extra touch cannot toggle held run button");
    controls.Move(3, {900, 300}, 720);
    Check(controls.ConsumeLook().Length() == 0 && controls.Stick.Length() == 0, "dragging run finger cannot move or aim");
    controls.End(3);
    Check(controls.IsRunning() && controls.RunFinger == -1, "run remains toggled after button release");
    controls.End(-1);
    Check(controls.IsRunning(), "invalid finger release cannot cancel queued run");
    controls.Begin(0, StickCenter(1280, 720), 1280, 720);
    controls.Move(0, {179.2, 450}, 720);
    controls.Begin(1, {850, 300}, 1280, 720);
    controls.Begin(2, FireCenter(1280, 720), 1280, 720);
    Check(controls.IsRunning() && controls.Stick.Length() > .9 && controls.IsFiring() && controls.AimFinger == 1,
          "run allows independent move aim and fire fingers");
    controls.Begin(3, run, 1280, 720);
    Check(!controls.IsRunning(), "second run tap returns to walk");
    controls.End(3);
    controls.Begin(3, run, 1280, 720);
    controls.End(0);
    Check(!controls.IsRunning() && controls.IsFiring() && controls.AimFinger == 1 && controls.RunFinger == 3,
          "movement release clears run request while retaining other fingers");
    controls.Begin(3, run, 1280, 720);
    Check(!controls.IsRunning(), "held run finger cannot reactivate after movement release");
    controls.End(3);
    controls.Begin(3, RunCenter(1920, 1080), 1920, 1080);
    Check(controls.IsRunning(), "run hotspot scales with viewport");
    controls.Reset();
    Check(!controls.IsRunning() && controls.RunFinger == -1 && !controls.IsFiring() && controls.AimFinger == -1,
          "focus reset clears run request and every finger");
    FireClock clock;
    Check(clock.Advance(0, true) == 1, "trigger starts immediately");
    Check(clock.Advance(.1, true) == 0, "cadence waits for next shot");
    Check(clock.Advance(.1, true) == 1, "cadence carries frame remainder");
    Check(clock.Advance(.54, true) == 1, "slow frame cannot create catch-up burst");
    Check(clock.Advance(10, true) == 1, "long stall emits at most one shot");
    Check(clock.Advance(0, true) == 0, "stall leaves no queued shots");
    clock.Advance(2, false);
    Check(clock.Advance(0, true) == 1, "repress does not accumulate idle shots");
    std::cout << "PASS: multitouch behavior checks\n";
}
