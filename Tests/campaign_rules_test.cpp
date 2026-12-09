#include "../Source/PACI1/Campaign/CampaignRules.h"
#include <cstdlib>
#include <iostream>
using namespace CampaignRules;
#define CHECK(x) do { if (!(x)) { std::cerr << "Failed line " << __LINE__ << ": " #x "\n"; std::exit(1); } } while (false)
int main()
{
    State s;
    CHECK(s.stage == Stage::Approach && !s.failed);
    CHECK(!s.Apply(Event::EnterGate));
    CHECK(!s.Apply(Event::ArmReactor));
    CHECK(!s.Apply(static_cast<Event>(999)));
    CHECK(s.Apply(Event::Arrive));
    CHECK(!s.Apply(Event::Arrive));
    CHECK(!s.Apply(Event::MatriarchDefeated));
    CHECK(s.Apply(Event::DefendersDefeated));
    CHECK(!s.Apply(Event::AnvilOverloaded));
    CHECK(s.Apply(Event::MatriarchArrived));
    CHECK(s.Apply(Event::AnvilOverloaded));
    CHECK(s.stage == Stage::LivingGate);
    CHECK(!s.Apply(Event::EnterGate));
    CHECK(s.Apply(Event::MatriarchDefeated));
    CHECK(!s.Apply(Event::MatriarchDefeated));
    s.Retry();
    CHECK(s.hasCoreSample); // Retry without failure must preserve partial progress.
    s.Fail();
    for (int event = 0; event <= static_cast<int>(Event::EjectPilot); ++event)
        CHECK(!s.Apply(static_cast<Event>(event)));
    CHECK(s.failed && !s.Apply(Event::EnterGate));
    s.Retry();
    CHECK(!s.failed && !s.hasCoreSample && s.stage == Stage::LivingGate);
    CHECK(s.Apply(Event::MatriarchDefeated));
    CHECK(s.Apply(Event::EnterGate));
    CHECK(s.stage == Stage::Undervault && s.hasCoreSample);
    CHECK(!s.Apply(Event::ArmReactor));
    CHECK(!s.Apply(Event::EjectPilot));
    CHECK(s.Apply(Event::EvacuateNavigator));
    CHECK(!s.Apply(Event::EvacuateNavigator));
    s.Fail(); s.Retry();
    CHECK(s.hasCoreSample && !s.navigatorSafe && !s.reactorArmed);
    CHECK(s.Apply(Event::EvacuateNavigator));
    CHECK(s.Apply(Event::ArmReactor));
    CHECK(s.stage == Stage::Escape && s.navigatorSafe && s.reactorArmed);
    s.Fail(); s.Retry();
    CHECK(s.hasCoreSample && s.navigatorSafe && s.reactorArmed);
    CHECK(s.Apply(Event::EjectPilot));
    CHECK(s.stage == Stage::Complete);
    CHECK(!s.Apply(Event::EjectPilot));
    for (int n = 0; n <= static_cast<int>(Stage::Complete); ++n)
    {
        State loaded;
        CHECK(loaded.Restore(static_cast<Stage>(n)));
        CHECK(loaded.stage == static_cast<Stage>(n));
        CHECK(loaded.hasCoreSample == (n >= static_cast<int>(Stage::Undervault)));
        CHECK(loaded.navigatorSafe == (n >= static_cast<int>(Stage::Escape)));
        CHECK(loaded.reactorArmed == loaded.navigatorSafe);
        loaded.Fail(); loaded.Fail(); loaded.Retry();
        CHECK(!loaded.failed && loaded.stage == static_cast<Stage>(n));
    }
    CHECK(!s.Restore(static_cast<Stage>(999)));
    CHECK(!s.Restore(static_cast<Stage>(-1)));
    CHECK(s.stage == Stage::Complete);
    State blocked;
    blocked.Fail();
    CHECK(!blocked.Apply(Event::Arrive));
    blocked.Retry();
    CHECK(blocked.Apply(Event::Arrive));
    std::cout << "Campaign rules: all checks passed\n";
}
