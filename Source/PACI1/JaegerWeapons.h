#pragma once
#include <algorithm>
#include <cmath>

namespace JaegerWeapons
{
enum class Kind { None, Plasma, Missile, Flame, Blade, Tesla, Saw, RocketPunch, Cannon };
struct Inventory
{
    int Plasma=0, Blades=0, Knuckles=0, TeslaFists=0, FlameBeams=0, Saws=0, Cannons=0;
    bool RocketPunch=false, ChestLauncher=false;
};
enum class Mount { Forearms, Hands, Chest, RightArm };
struct Definition
{
    const char* Id;
    const char* Name;
    int Model;
    Kind Type;
    Mount Attachment;
    int Count;
    bool Deployable;
};
// Slot order matches UJaegerVisualComponent::Ids (the six CC0 mechas):
// 0 Atlas09, 1 Aether02, 2 Seraph03, 3 Ronin04, 4 Scorpio05, 5 Titan06.
// Weapons are the mechas' own geometry (arms, sword_r, rifle_r, claws); no extra meshes are spawned.
inline constexpr Definition Definitions[] = {
    {"pulse_cannon", "Pulse Cannon", 0, Kind::Plasma, Mount::RightArm, 1, true},
    {"atlas_fists", "Fists", 0, Kind::None, Mount::Hands, 2, false},
    {"aether_fists", "Fists", 1, Kind::None, Mount::Hands, 2, false},
    {"arc_fists", "Arc Fists", 2, Kind::Tesla, Mount::Hands, 2, false},
    {"blade", "Blade", 3, Kind::Blade, Mount::RightArm, 1, false},
    {"claws", "Claws", 4, Kind::Saw, Mount::Hands, 2, false},
    {"stinger", "Stinger", 4, Kind::Blade, Mount::RightArm, 1, false},
    {"chest_beam", "Chest Beam", 5, Kind::Flame, Mount::Chest, 1, true},
    {"rocket_punch", "Rocket Punch", 5, Kind::RocketPunch, Mount::Hands, 1, false}
};
inline Inventory Loadout(int Model)
{
    Inventory Result;
    for (const auto& Weapon : Definitions) {
        if (Weapon.Model!=Model) continue;
        switch (Weapon.Type) {
        case Kind::Plasma: Result.Plasma+=Weapon.Count; break;
        case Kind::Blade: Result.Blades+=Weapon.Count; break;
        case Kind::Tesla: Result.TeslaFists+=Weapon.Count; break;
        case Kind::Flame: Result.FlameBeams+=Weapon.Count; break;
        case Kind::Saw: Result.Saws+=Weapon.Count; break;
        case Kind::RocketPunch: Result.RocketPunch=true; break;
        case Kind::Missile: Result.ChestLauncher=true; break;
        case Kind::None: Result.Knuckles+=Weapon.Count; break;
        case Kind::Cannon: Result.Cannons+=Weapon.Count; break;
        }
    }
    return Result;
}
inline Kind Ranged(int Model) {
    return Model==0 ? Kind::Plasma : Model==5 ? Kind::Flame : Kind::None;
}
inline bool SupportsCombatModes(int Model) { return Ranged(Model)!=Kind::None; }
inline Kind Melee(int Model) {
    return Model==2 ? Kind::Tesla : Model==3 ? Kind::Blade : Model==4 ? Kind::Saw
        : Model==5 ? Kind::RocketPunch : Kind::None;
}
// Deployment is a normalized mechanical animation (state machine only; the mechas carry their own geometry).
// A launcher cannot shoot until its bay is fully open; switching mode clears charge.
enum class Phase { Stowed, Deploying, Ready, Charging, Firing, Cooldown, Recovering };
struct Cycle
{
    Phase State=Phase::Stowed;
    double Deployment=0, Cooldown=0, Charge=0;
    int Model=-1;
    bool MeleeMode=false;
    bool Advance(double Dt, bool Held, int NewModel, bool Melee, bool Equipped=false)
    {
        if (!std::isfinite(Dt) || Dt<=0) return false;
        if (Model!=NewModel || MeleeMode!=Melee) {
            *this={}; Model=NewModel; MeleeMode=Melee;
        }
        const bool Available=SupportsCombatModes(NewModel);
        const bool Deploy=(Held || Equipped) && Available;
        const double PreviousDeployment=Deployment;
        Deployment=std::clamp(Deployment+(Deploy?1:-1)*Dt/(Ranged(NewModel)==Kind::Missile?.65:.55),0.,1.);
        Cooldown=std::max(0.,Cooldown-Dt);
        if (!Deploy) {
            Charge=0;
            State=Deployment>0 ? Phase::Recovering : Phase::Stowed;
            return false;
        }
        if (PreviousDeployment<1) { State=Phase::Deploying; return false; }
        if (!Held) { Charge=0; State=Cooldown>0 ? Phase::Cooldown : Phase::Ready; return false; }
        if (Melee) { State=Phase::Ready; return false; }
        if (Cooldown>0) { State=Phase::Cooldown; return false; }
        if (Ranged(NewModel)==Kind::Plasma) {
            Charge+=Dt;
            State=Phase::Charging;
            if (Charge<.20) return false;
        }
        Charge=0;
        State=Phase::Firing;
        const Kind Weapon=Ranged(NewModel);
        Cooldown=Weapon==Kind::Missile?.85:Weapon==Kind::Flame?.25:Weapon==Kind::Cannon?.18:.45;
        return true;
    }
};
}
