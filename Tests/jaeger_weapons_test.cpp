#include "../Source/PACI1/JaegerWeapons.h"
#include <cassert>
#include <cmath>
#include <iostream>
int main() {
    using namespace JaegerWeapons;
    // Roster: 0 Atlas09, 1 Aether02, 2 Seraph03, 3 Ronin04, 4 Scorpio05, 5 Titan06.
    assert(Ranged(0)==Kind::Plasma && Ranged(5)==Kind::Flame && Ranged(6)==Kind::None);
    for (int model : {1,2,3,4}) assert(Ranged(model)==Kind::None);
    for (int model=-1;model<9;++model)
        assert(SupportsCombatModes(model)==(model==0 || model==5));
    assert(Melee(0)==Kind::None && Melee(1)==Kind::None && Melee(2)==Kind::Tesla && Melee(3)==Kind::Blade);
    assert(Melee(4)==Kind::Saw && Melee(5)==Kind::RocketPunch && Melee(6)==Kind::None);
    assert(Loadout(0).Plasma==1 && Loadout(0).Knuckles==2);
    assert(Loadout(1).Knuckles==2 && Loadout(1).Plasma==0);
    assert(Loadout(2).TeslaFists==2);
    assert(Loadout(3).Blades==1 && Loadout(4).Saws==2 && Loadout(4).Blades==1);
    assert(Loadout(5).FlameBeams==1 && Loadout(5).RocketPunch);
    assert(Loadout(6).Cannons==0 && Loadout(6).Knuckles==0);
    assert(Definitions[0].Model==0 && Definitions[0].Type==Kind::Plasma && Definitions[0].Count==1);
    // Melee-only mechas and out-of-range models never deploy a weapon.
    for (int model : {-1,1,2,3,4,6,7,8}) {
        Cycle unarmed;
        for (int frame=0;frame<200;++frame)
            assert(!unarmed.Advance(.01,true,model,false,true));
        assert(unarmed.Deployment==0);
    }
    // Titan chest beam: no charge, 0.25 s cooldown after the bay is open.
    Cycle beam;
    for(int i=0;i<30;++i) assert(!beam.Advance(.01,true,5,false));
    assert(beam.Deployment>.4 && beam.Deployment<1);
    int beamShots=0;
    for(int i=0;i<200;++i) beamShots+=beam.Advance(.01,true,5,false);
    assert(beamShots>=6 && beamShots<=8 && beam.Deployment==1 && beam.State!=Phase::Charging);
    assert(!beam.Advance(.1,false,5,false));
    assert(!beam.Advance(NAN,true,0,false));
    assert(!beam.Advance(-1,true,0,false));
    // Atlas pulse cannon: charge >= .2 s before every shot.
    Cycle plasma;
    int chargedShots=0;
    bool sawCharge=false;
    double chargeDuration=0;
    for(int frame=0;frame<400;++frame) {
        const bool fired=plasma.Advance(.01,true,0,false);
        if (plasma.State==Phase::Charging) { sawCharge=true; chargeDuration+=.01; }
        if (fired) { assert(sawCharge && chargeDuration>=.18 && plasma.State==Phase::Firing); sawCharge=false; chargeDuration=0; ++chargedShots; }
    }
    assert(chargedShots>=3);
    while (plasma.State!=Phase::Charging) plasma.Advance(.01,true,0,false);
    assert(plasma.Charge>0);
    plasma.Advance(.01,false,0,false);
    assert(plasma.State==Phase::Recovering && plasma.Charge==0);
    // Switching model or mode resets charge, cooldown and deployment.
    plasma.Advance(.01,true,5,false);
    assert(plasma.Model==5 && plasma.Charge==0 && plasma.Cooldown==0 && plasma.State==Phase::Deploying);
    plasma.Advance(.01,true,5,true);
    assert(plasma.MeleeMode && plasma.Deployment<.1 && plasma.State==Phase::Deploying);
    for(int frame=0;frame<100;++frame) plasma.Advance(.01,false,5,true);
    assert(plasma.State==Phase::Stowed);
    // A melee-mode attack on an armed mecha never fires.
    Cycle melee;
    for (int frame=0;frame<200;++frame) assert(!melee.Advance(.01,true,0,true));
    // An equipped weapon remains deployed after releasing attack, without firing.
    for (int model : {0,5}) {
        Cycle equipped;
        for (int frame=0;frame<100;++frame)
            assert(!equipped.Advance(.01,false,model,false,true));
        assert(equipped.Deployment==1 && equipped.State==Phase::Ready);
        for (int frame=0;frame<100;++frame)
            assert(!equipped.Advance(.01,false,model,true,true));
        assert(equipped.Deployment==1 && equipped.MeleeMode);
    }
    std::cout << "Jaeger weapons tests passed\n";
}
