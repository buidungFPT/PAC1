# Kaiju duel review

Scope: read-only review of the duel implementation, duel tests and asset/launch scripts. No production source changed; no build or runtime tests run by this reviewer. Primary agent owns those checks. Findings describe the files as read during review.

## P1 — Knifehead never approaches because its movement requires a controller

Location: `Source/PACI1/KaijuDuel/DuelGameMode.cpp:33` and `Source/PACI1/KaijuDuel/DuelFighter.cpp:167`.

`StartPlay` spawns Knifehead as an `ADuelFighter`, but never supplies a controller. The fighter constructor creates `UFloatingPawnMovement` and does not override pawn auto-possession. Installed UE 5.4.4 source confirms `APawn` defaults `AutoPossessAI` to `PlacedInWorld` (`Engine/Source/Runtime/Engine/Private/Pawn.cpp:46`), which excludes this runtime spawn. `UFloatingPawnMovement::TickComponent` moves only inside `if (Controller && Controller->IsLocalController())` (`Engine/Source/Runtime/Engine/Private/FloatingPawnMovement.cpp:37`). Therefore `AddMovementInput(Direction)` never moves Knifehead. Starting at the normal reset positions, the 1600-unit separation never closes without the player approaching; the required approaching opponent is missing.

Suggested fix: explicitly give the enemy a local AI controller compatible with its floating movement, or implement controller-independent movement within the existing fighter. Verify an actual world tick decreases separation from the reset positions before teleporting fighters for strike tests.

Existing integration test masks this failure: `Source/PACI1/Tests/KaijuDuelTests.cpp:34` and `:41` teleport the enemy to 300 units before testing AI attacks. Those checks validate attack timers, not pursuit.

## Other acceptance observations

- Attack requests consult match state and cooldown before scheduling. Missing attacks still consume cooldown. At damage time, `ReceiveStrike` checks current match state, so a terminal result prevents subsequent queued damage.
- Enemy windup fixes facing and stops velocity for 0.85 seconds. Range/facing are re-evaluated at impact, allowing retreat or lateral evasion according to source.
- Reset restores health/cooldown, stops velocity, consumes queued movement and clears pending deadlines/visual offsets for both actors. Current pending-strike test occurs after earlier terminal ticks already cleared strikes; improve coverage by resetting during an active windup, then advancing beyond its old deadline.
- Touch movement is derived from current finger state every tick, so release removes its contribution. Attack/restart are edge-triggered per finger. Source review cannot confirm actual mobile delivery, focus handling, concurrent finger behavior or viewport scaling; those need interactive validation.
- No further definite terminal, reset, collision or input blocker identified from the reviewed source. Player movement and input delivery were not exercised by this reviewer.

## Checks

Read the assigned source/test/script files plus the two narrow UE movement/possession implementation excerpts above. No unrelated `Pacific*`, Config files or original research document read. No executable tests run and no visual acceptance claimed.
