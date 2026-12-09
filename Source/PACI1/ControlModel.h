#pragma once
#include <cmath>

namespace PacificControls
{
struct Vec2
{
    double x = 0, y = 0;
    double Length() const { return std::sqrt(x*x + y*y); }
};
inline Vec2 StickCenter(double width, double height) { return {width * .14, height * .78}; }
inline Vec2 FireCenter(double width, double height) { return {width * .885, height * .78}; }
inline Vec2 RunCenter(double width, double height) { return {width * .26, height * .55}; }
// Preserve normal frame remainder, discard missed shots after a stall.
struct FireClock
{
    double Remaining = 0;
    int Advance(double delta, bool held)
    {
        Remaining -= std::fmax(0.0, std::fmin(delta, 1.0));
        if (!held) { Remaining = std::fmax(Remaining, 0.0); return 0; }
        if (Remaining > 1e-8) return 0;
        Remaining += .18;
        if (Remaining <= 1e-8) Remaining = .18;
        return 1;
    }
};
struct TouchState
{
    int MoveFinger = -1, AimFinger = -1, FireFinger = -1, RunFinger = -1;
    bool Running = false;
    Vec2 Stick{}, Origin{}, LastAim{}, Look{};
    void Begin(int finger, Vec2 point, double width, double height)
    {
        if (width <= 0 || height <= 0 || finger < 0) return;
        if (finger == MoveFinger || finger == AimFinger || finger == FireFinger || finger == RunFinger) return;
        const Vec2 run = RunCenter(width, height);
        if (Vec2{point.x-run.x, point.y-run.y}.Length() < height * .055)
        {
            if (RunFinger < 0) { RunFinger = finger; Running = !Running; }
            return;
        }
        const Vec2 center = FireCenter(width, height);
        if (Vec2{point.x-center.x, point.y-center.y}.Length() < height * .105)
        {
            if (FireFinger < 0) FireFinger = finger;
        }
        else if (point.x < width * .43)
        {
            if (MoveFinger < 0) { MoveFinger = finger; Origin = StickCenter(width, height); Stick = {}; }
        }
        else if (AimFinger < 0) { AimFinger = finger; LastAim = point; }
    }
    void Move(int finger, Vec2 point, double height)
    {
        if (height <= 0 || finger < 0) return;
        if (finger == MoveFinger)
        {
            Vec2 offset{(point.x-Origin.x)/(height * .12), (point.y-Origin.y)/(height * .12)};
            const double length = offset.Length();
            if (length < .1) Stick = {};
            else
            {
                const double magnitude = (std::fmin(length, 1.0) - .1) / .9;
                Stick = {offset.x/length*magnitude, offset.y/length*magnitude};
            }
        }
        if (finger == AimFinger)
        {
            Look.x += (point.x-LastAim.x)/height * 150;
            Look.y += (point.y-LastAim.y)/height * 120;
            LastAim = point;
        }
    }
    void End(int finger)
    {
        if (finger < 0) return;
        if (finger == MoveFinger) { MoveFinger = -1; Stick = {}; Running = false; }
        if (finger == AimFinger) AimFinger = -1;
        if (finger == FireFinger) FireFinger = -1;
        if (finger == RunFinger) RunFinger = -1;
    }
    bool IsRunning() const { return Running; }
    bool IsFiring() const { return FireFinger >= 0; }
    Vec2 ConsumeLook() { Vec2 value = Look; Look = {}; return value; }
    void Reset() { *this = TouchState{}; }
};
}
