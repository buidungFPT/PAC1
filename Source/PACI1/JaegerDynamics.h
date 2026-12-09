#pragma once
#include <algorithm>
#include <cmath>

// SI forces and masses; velocities at the collision capsule are presentation cm/s.
namespace JaegerDynamics {
constexpr double PresentationScale = 540.0/8000.0;
constexpr double CmPerPhysicalMetre = 100.0*PresentationScale;
struct Profile {
    double massKg = 2400000;
    double driveForceN = 10000000;
    double brakeForceN = 18000000;
    double traction = .7;
    double actuatorSeconds = .65;
    double maxSpeed = 100;
    double yawRadiusM = 10;
    double yawTorqueNm = 144000000;
    double maxYawRadians = .45;
};
inline Profile ModelProfile(int index) {
    Profile p;
    // Art-directed engineering assumptions, not canonical film specifications.
    const double masses[] = {2400000, 2100000, 2900000, 2200000, 2600000, 2300000};
    p.massKg = masses[(index >= 0 && index < 6) ? index : 0];
    p.maxSpeed = 100*std::sqrt(2400000/p.massKg);
    return p;
}
inline Profile RunningProfile(Profile p) {
    p.maxSpeed*=2.2;
    p.driveForceN*=2.4; // Ground traction still caps the resulting force.
    p.maxYawRadians*=.7;
    p.yawTorqueNm*=.7;
    return p;
}
inline Profile SupportedTurningProfile(Profile p, double speed) {
    // A prepared step-turn has different leverage from steering a travelling
    // mass. Contact gating still determines when the chassis may turn.
    const double preparation=1-std::clamp(std::abs(speed)/p.maxSpeed,0.0,1.0);
    p.maxYawRadians*=1+1.2*preparation;
    p.yawTorqueNm*=1+3*preparation;
    return p;
}
inline double Acceleration(const Profile& p, double force) {
    return std::min(std::abs(force)/p.massKg,p.traction*9.81);
}
inline double Momentum(const Profile& p, double speed) { return p.massKg*speed; }
inline double Inertia(const Profile& p) { return p.massKg*p.yawRadiusM*p.yawRadiusM; }
// Motor engagement is a scalar load, never a hidden force vector. Collision
// velocity remains authoritative and brakes act immediately on release/reversal.
struct State { double vx=0,vy=0,driveLoad=0; };
inline void Advance(const Profile& p, State& s, double inputX, double inputY, double dt, bool brakeOverspeed=false) {
    if (!std::isfinite(dt) || dt<=0 || !std::isfinite(inputX) || !std::isfinite(inputY)) return;
    const int steps=std::max(1,static_cast<int>(std::ceil(dt*120)));
    const double h=dt/steps;
    const double length=std::hypot(inputX,inputY);
    const double throttle=std::min(1.0,length);
    const double directionX=length>1e-9 ? inputX/length : 0;
    const double directionY=length>1e-9 ? inputY/length : 0;
    for(int i=0;i<steps;++i) {
        const double speed=std::hypot(s.vx,s.vy);
        const bool reversing=directionX*s.vx+directionY*s.vy < -1e-9;
        const bool braking=throttle<1e-6 || reversing;
        double targetX=0,targetY=0;
        double force=p.brakeForceN;
        if (braking) {
            s.driveLoad=0;
        } else {
            s.driveLoad=std::min(1.0,s.driveLoad+h/p.actuatorSeconds);
            double targetSpeed=p.maxSpeed*throttle;
            // External impulses retain their speed until explicitly braking.
            if (!brakeOverspeed && speed>p.maxSpeed) targetSpeed=std::max(targetSpeed,speed);
            targetX=directionX*targetSpeed;
            targetY=directionY*targetSpeed;
            force=brakeOverspeed && speed>p.maxSpeed ? p.brakeForceN : p.driveForceN*s.driveLoad;
        }
        const double dx=targetX-s.vx,dy=targetY-s.vy;
        const double distance=std::hypot(dx,dy);
        const double change=Acceleration(p,force)*CmPerPhysicalMetre*h;
        const double blend=distance>1e-12 ? std::min(1.0,change/distance) : 1;
        s.vx+=dx*blend;
        s.vy+=dy*blend;
    }
}
inline double Turn(const Profile& p,double yaw,double target,double& omega,double dt) {
    if (!std::isfinite(dt) || dt<=0 || !std::isfinite(target)) return yaw;
    constexpr double Rad=3.14159265358979323846/180;
    const int steps=std::max(1,static_cast<int>(std::ceil(dt*120)));
    const double h=dt/steps;
    const double acceleration=p.yawTorqueNm/Inertia(p);
    for(int i=0;i<steps;++i) {
        const double error=std::remainder(target-yaw,360)*Rad;
        // A stopping-distance envelope starts braking before reaching heading.
        const double rate=std::min(p.maxYawRadians,std::sqrt(2*acceleration*std::abs(error)));
        const double desired=std::copysign(rate,error);
        const double previousRate=omega;
        omega+=std::clamp(desired-omega,-acceleration*h,acceleration*h);
        const double delta=omega*h;
        if (std::abs(delta)>=std::abs(error) && delta*error>=0 && std::abs(previousRate)<=acceleration*h) {
            yaw+=error/Rad;
            omega=0;
        } else yaw+=delta/Rad;
    }
    return yaw;
}
}
