#pragma once
#include <algorithm>
#include <cmath>
#include "JaegerWeapons.h"

namespace JaegerAttack
{
// Models with a ranged weapon (Atlas pulse cannon, Titan chest beam).
inline bool IsRanged(int Model) { return JaegerWeapons::SupportsCombatModes(Model); }
struct Cycle
{
    double Time = 0;
    bool Active = false;
    int Side = 1;
    bool Advance(double Delta, bool Held)
    {
        if (!std::isfinite(Delta) || Delta <= 0) return false;
        if (!Active)
        {
            if (Held) { Active = true; Time = 0; Side = 1-Side; }
            return false;
        }
        const double Previous = Time;
        Time += std::min(Delta, 1.0);
        const bool Impact = Previous < .35 && Time >= .35;
        if (Time >= 1.0) { Active = false; Time = 0; }
        return Impact;
    }
    double Extension() const
    {
        if (!Active || Time < .2) return 0;
        const double T = std::clamp(Time <= .35 ? (Time-.2)/.15 : 1.-(Time-.35)/.65, 0., 1.);
        return T*T*(3.-2.*T);
    }
};
}
