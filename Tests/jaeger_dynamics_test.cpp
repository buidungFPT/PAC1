#include "../Source/PACI1/JaegerDynamics.h"
#include <cassert>
#include <cmath>
#include <iostream>
using namespace JaegerDynamics;
int main() {
    Profile light; Profile heavy = light; heavy.massKg *= 2;
    assert(Acceleration(light, light.driveForceN) > Acceleration(heavy, light.driveForceN)*1.99);
    assert(Acceleration(light, 1e12) <= light.traction*9.81);
    assert(Momentum(light, 10) == light.massKg*10);
    assert(Inertia(light) == light.massKg*light.yawRadiusM*light.yawRadiusM);
    auto simulate = [](double dt, double input, double duration, State state = {}) {
        Profile p;
        for (int i=0; i<std::lround(duration/dt); ++i) Advance(p,state,input,0,dt);
        return state;
    };
    const State early = simulate(.01,1,.1);
    assert(early.vx < .4); // motor engagement loads before translating
    const State cruise = simulate(.01,1,5);
    assert(cruise.vx > 99 && cruise.vx <= 100.01);
    const State beforeCruise = simulate(.01,1,2);
    assert(beforeCruise.vx < 65);
    const State stop = simulate(.01,0,4,cruise);
    assert(std::abs(stop.vx) < .01);
    const State reverse = simulate(.01,-1,.1,cruise);
    assert(reverse.vx > 90); // no velocity snap on reversal
    // Reversing at low speed must unload drive and brake immediately; old
    // residual actuator force continued accelerating in the released direction.
    State lowReverse=simulate(.01,1,.3);
    const double lowSpeed=lowReverse.vx;
    Advance(light,lowReverse,-1,0,.01);
    assert(std::abs(lowReverse.vx-(lowSpeed-light.traction*9.81*CmPerPhysicalMetre*.01)) < 1e-8);
    const State coarse = simulate(.1,1,3);
    const State fine = simulate(.005,1,3);
    assert(std::abs(coarse.vx-fine.vx) < 1);
    State lightState,heavyState;
    Advance(light,lightState,1,0,1);
    Advance(heavy,heavyState,1,0,1);
    assert(lightState.vx > heavyState.vx*1.99);
    State impulse; impulse.vx=300;
    Advance(light,impulse,1,0,.01);
    assert(impulse.vx>=299.99); // collision/external impulse is not clamped to motor speed
    for(int model=0;model<6;++model) {
        Profile p=ModelProfile(model); State s; double elapsed=0;
        while(s.vx < p.maxSpeed*.95 && elapsed < 10) {
            Advance(p,s,1,0,.01); elapsed+=.01;
        }
        assert(elapsed>=3 && elapsed<=5);
    }
    for (int model=0; model<6; ++model) {
        const Profile walk=ModelProfile(model);
        const Profile run=RunningProfile(walk);
        assert(std::abs(run.maxSpeed/walk.maxSpeed-2.2)<1e-10);
        State sprint;
        for(int i=0;i<1200;++i) Advance(run,sprint,1,0,.01);
        assert(sprint.vx>walk.maxSpeed*2.19 && sprint.vx<=run.maxSpeed+.001);
        State released=sprint;
        for(int i=0;i<800;++i) Advance(run,released,0,0,.01);
        assert(std::hypot(released.vx,released.vy)<.01);
        State external=sprint; external.vx*=1.5;
        const double impulseSpeed=external.vx;
        Advance(run,external,1,0,.01);
        assert(external.vx>=impulseSpeed-.001);
        const double peak=sprint.vx;
        Advance(walk,sprint,1,0,.01,true);
        assert(sprint.vx<peak && sprint.vx>peak-1); // release physically brakes
        for(int i=0;i<800;++i) Advance(walk,sprint,1,0,.01,true);
        assert(std::abs(sprint.vx-walk.maxSpeed)<.01);
        State coarseRun,fineRun;
        for(int i=0;i<40;++i) Advance(run,coarseRun,1,0,.1);
        for(int i=0;i<800;++i) Advance(run,fineRun,1,0,.005);
        assert(std::abs(coarseRun.vx-fineRun.vx)<1);
        for(int i=0;i<20;++i) Advance(walk,coarseRun,1,0,.1,true);
        for(int i=0;i<400;++i) Advance(walk,fineRun,1,0,.005,true);
        assert(std::abs(coarseRun.vx-fineRun.vx)<1);
        State tractionCheck;
        Advance(run,tractionCheck,1,0,.01);
        assert(tractionCheck.vx<=run.traction*9.81*CmPerPhysicalMetre*.01);
        double walkOmega=0,runOmega=0;
        assert(Turn(run,0,180,runOmega,.5)<Turn(walk,0,180,walkOmega,.5));
    }
    State rest; rest.driveLoad=1;
    Advance(light,rest,0,0,.1);
    assert(rest.vx==0 && rest.vy==0);
    State lateral; lateral.vx=light.maxSpeed; lateral.driveLoad=1;
    Advance(light,lateral,0,1,.1);
    assert(std::hypot(lateral.vx,lateral.vy)<=light.maxSpeed+1e-8);
    State partial;
    for(int i=0;i<1200;++i) Advance(light,partial,.35,0,.01);
    assert(std::abs(partial.vx-light.maxSpeed*.35)<1e-8);
    // Releasing from a fully loaded motor stays exactly at rest indefinitely.
    for(int i=0;i<1000;++i) Advance(light,rest,0,0,.01);
    assert(rest.vx==0 && rest.vy==0 && rest.driveLoad==0);
    // Brakes must arrest existing travel before establishing reverse travel.
    State reversal=cruise;
    while(reversal.vx>0) {
        const double previous=reversal.vx;
        Advance(light,reversal,-1,0,.005);
        assert(reversal.vx<previous && reversal.vx>=0);
    }
    Advance(light,reversal,-1,0,.005);
    assert(reversal.vx<0);
    for(int model=0;model<6;++model) {
        const auto p=ModelProfile(model);
        double turnVelocity=0,heading=0;
        for(int i=0;i<3000;++i) heading=Turn(p,heading,179,turnVelocity,.01);
        assert(std::abs(heading-179)<1e-8 && turnVelocity==0);
        for(int i=0;i<3000;++i) heading=Turn(p,heading,-179,turnVelocity,.01);
        assert(std::abs(std::remainder(heading+179,360))<1e-8 && turnVelocity==0);
    }
    State invalid=cruise;
    Advance(light,invalid,1,0,-1);
    assert(invalid.vx==cruise.vx && invalid.driveLoad==cruise.driveLoad);
    Advance(light,invalid,1,0,std::nan(""));
    assert(invalid.vx==cruise.vx);
    double abruptRate=.3;
    const double angularLimit=light.yawTorqueNm/Inertia(light)*.001;
    Turn(light,0,0,abruptRate,.001);
    assert(std::abs(abruptRate-.3)<=angularLimit+1e-10);
    double omega=0; const double yaw = Turn(light,0,180,omega,.1);
    assert(yaw > 0 && yaw < 1);
    const auto supported = SupportedTurningProfile(light,0);
    const auto travelling = SupportedTurningProfile(light,light.maxSpeed);
    assert(supported.maxYawRadians > light.maxYawRadians*2);
    assert(travelling.maxYawRadians == light.maxYawRadians);
    assert(travelling.yawTorqueNm == light.yawTorqueNm);
    double supportedRate=0, supportedYaw=0;
    for(int i=0;i<600;++i)
        supportedYaw=Turn(supported,supportedYaw,90,supportedRate,1./120);
    assert(std::abs(supportedYaw-90)<.01 && std::abs(supportedRate)<.01);
    std::cout << "Jaeger force/mass, traction, ramp, stop/reverse, turn and subdivision passed\n";
}
