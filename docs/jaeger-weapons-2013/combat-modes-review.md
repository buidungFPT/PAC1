# Scoped combat mode review

Reviewed weapon-related snapshot diffs for JaegerWeapons, JaegerVisualComponent, PacificCharacter, PacificController and PacificHUD; current scoped campaign Melee/TouchBegin/PlayerTick/HUD blocks; and JaegerWeaponTests. No source edits or runtime checks performed in this review.

## Finding

**P2 — Cancel plasma charge immediately on a requested mode change.** `Source/PACI1/JaegerVisualComponent.cpp:590`–592 updates the requested mode and resets melee/events, but leaves `WeaponCycle.Charge` intact. If a nearly charged Gipsy (or configured Crimson) requests melee then ranged before the next pose update, `IsRetractingWeapon()` becomes false again and `Cycle::Advance` continues its old charge. This can occur through simultaneous Z/X presses (`PacificController.cpp:81`–82, similarly campaign lines 481–482), or consecutive Blueprint calls. A held trigger can then fire using charge accumulated before switching, despite the specified charge cancellation. Clear charge on every accepted requested mode change and add a focused same-frame reversal test. Existing rapid-reversal coverage steps the pose between requests and therefore does not cover this path. This is a source-derived finding, not runtime reproduction.

## Other reviewed paths

- Coyote now emits ranged shots through the shared deployment/cooldown event cycle, uses its existing cannon pivots, and gains gated melee without new cannon geometry.
- Unsupported rigs 5–7 reject ranged mode and remain melee; HUD mode controls are conditional on capabilities.
- Missing/invalid Crimson cannon starts in melee and rejects a ranged request; runtime mount loss requests recovery to melee.
- Retraction and deployment block both shot events and melee impact progression; normal frame-separated held-trigger switches and reversal have explicit automation coverage.
- Campaign's independent F/touch melee path checks selected ranged state and `CanAttack()` before damage, closing the transformation bypass within the assigned review scope.

No additional correctness issue found in the assigned scope. Build, automation execution, authored asset fidelity and rendered visual confirmation remain the parent's verification responsibility.

## Parent follow-up
Reproduced P2 with a new automation assertion: after partial plasma charge, request melee then ranged before UpdatePose; second held frame emitted an old-charge shot. Red log `/tmp/paci1-combat-charge-red-tests.log` explicitly fails this assertion. Parent now clears `WeaponCycle.Charge` synchronously on accepted mode requests. Final UBT build exit0 and focused automation 2/2 Success, including the new same-frame charge regression: `/tmp/paci1-combat-modes-final-ubt.log` and `/tmp/paci1-combat-modes-final-tests.log`. Finding resolved.
