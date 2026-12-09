#pragma once

// Engine-independent final mission progression. Persist the stage checkpoint,
// then Restore it on load; partial actions within a stage restart on retry.
namespace CampaignRules
{
enum class Stage { Approach, Defenders, Matriarch, Sacrifice, LivingGate, Undervault, Escape, Complete };
enum class Event { Arrive, DefendersDefeated, MatriarchArrived, AnvilOverloaded, MatriarchDefeated, EnterGate, EvacuateNavigator, ArmReactor, EjectPilot };

class State
{
public:
    Stage stage = Stage::Approach;
    bool failed = false;
    bool hasCoreSample = false;
    bool navigatorSafe = false;
    bool reactorArmed = false;

    bool Apply(Event event)
    {
        if (failed) return false;
        switch (event)
        {
        case Event::Arrive:
            return Advance(Stage::Approach, Stage::Defenders);
        case Event::DefendersDefeated:
            return Advance(Stage::Defenders, Stage::Matriarch);
        case Event::MatriarchArrived:
            return Advance(Stage::Matriarch, Stage::Sacrifice);
        case Event::AnvilOverloaded:
            return Advance(Stage::Sacrifice, Stage::LivingGate);
        case Event::MatriarchDefeated:
            if (stage != Stage::LivingGate || hasCoreSample) return false;
            hasCoreSample = true;
            return true;
        case Event::EnterGate:
            return hasCoreSample && Advance(Stage::LivingGate, Stage::Undervault);
        case Event::EvacuateNavigator:
            if (stage != Stage::Undervault || navigatorSafe) return false;
            navigatorSafe = true;
            return true;
        case Event::ArmReactor:
            return navigatorSafe && Advance(Stage::Undervault, Stage::Escape);
        case Event::EjectPilot:
            return reactorArmed && Advance(Stage::Escape, Stage::Complete);
        }
        return false;
    }

    void Fail() { failed = true; }

    void Retry()
    {
        if (failed) Restore(checkpoint);
    }

    // Validates enum values before mutation. Restores canonical stage-entry
    // prerequisites, so Escape always has navigator safe and the reactor armed.
    bool Restore(Stage savedStage)
    {
        switch (savedStage)
        {
        case Stage::Approach:
        case Stage::Defenders:
        case Stage::Matriarch:
        case Stage::Sacrifice:
        case Stage::LivingGate:
        case Stage::Undervault:
        case Stage::Escape:
        case Stage::Complete:
            break;
        default:
            return false;
        }
        stage = checkpoint = savedStage;
        failed = false;
        hasCoreSample = savedStage == Stage::Undervault || savedStage == Stage::Escape || savedStage == Stage::Complete;
        navigatorSafe = savedStage == Stage::Escape || savedStage == Stage::Complete;
        reactorArmed = navigatorSafe;
        return true;
    }

private:
    Stage checkpoint = Stage::Approach;

    bool Advance(Stage from, Stage to)
    {
        if (stage != from) return false;
        return Restore(to);
    }
};
}
