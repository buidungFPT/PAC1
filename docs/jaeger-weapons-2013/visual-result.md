# Weapon data / rig visuals result

Implemented in Source/PACI1/JaegerWeapons.h, Source/PACI1/JaegerVisualComponent.h/.cpp, Tests/jaeger_weapons_test.cpp, Source/PACI1/Tests/JaegerWeaponTests.cpp.

- Declarative canonical inventories: bilateral I-19/GD6 and right elbow boost; central WMB2x90/bilateral Sting-Blades/knuckles; Tesla fists/shoulder Incinerators; paired saws and one configurable I-22.
- Pure deployment/cooldown cycle gates firing. Striker chest doors take .65 seconds to open before first missile; other weapons .35 seconds to prepare. Model/mode changes reset cycles. Native test starts red (missing header), green after implementation. Assertions cover inventories, gating, cadence, invalid dt and unavailable Crimson mount.
- Existing locomotion/servo rig remains intact. Main four support selected ranged/melee modes. Blade rigs use slashing pose, Cherno straight punching; Gipsy alternating right-hand melee uses rocket punch with the right blade retracted. Third Crimson arm remains animated by inherited locomotion/guard without extra saw/cannon attack.
- Rig-dependent muzzle calculation: Gipsy hand/forearm direction, Striker spine/chest, Cherno upper-shoulder, Crimson configurable verified bone only. No guessed Crimson mount; unresolved cannon cannot fire.
- Engine primitive components explicitly named PLACEHOLDER_* represent absent weapon assets, with project dark/teal/amber materials. Attached to visual and updated to posed bone positions, owner registered, collision disabled; cleaned on model change. Striker doors/central launcher and forearm blades/knuckles, Cherno fists/shoulder turbines, Crimson primary pair saw disks and Gipsy forearm barrels/blades/right elbow booster. No chest weapon on Gipsy, no wing weapon, no third-arm cannon guess.

Native validation: c++ -std=c++17 Tests/jaeger_weapons_test.cpp -o /tmp/jaeger_weapons_test && /tmp/jaeger_weapons_test => Jaeger weapons tests passed.
Unreal test added for real mesh selection, deployment event gating, muzzle movement with owner, missing Crimson mount, melee event availability. Root owns Unreal compilation/test execution and integration.

Limitations: These are labelled procedural placeholders, not film-quality weapon meshes/clips. Existing plasma nodes have no confirmed usable geometry (audit); placeholders deliberately carry explicit names. Exact shoulder/chest local offsets need rendered validation; no dedicated film sockets exist. Crimson I-22 mount remains NAME_None until verified by evidence. Cannon attachment can be configured using CrimsonCannonBone, but an arbitrary bone name is not evidence of canonical correctness. Native test output does not establish rendering quality.

## Review revision

Canonical `Definitions` now stores stable id, film weapon name, model, kind, semantic mount, count and deployment capability; Inventory is derived from these definitions rather than maintaining duplicate counts. Crimson mount explicitly remains UnresolvedArm. Public GetWeaponPhase() exposes pure-cycle Stowed/Deploying/Ready/Charging/Firing/Cooldown/Recovering states. Every plasma shot requires a fresh .20-second charge after cooldown; releasing the trigger cancels charge. Native regressions observe charge duration before each shot, cancellation, and model/mode reset. Expanded tests first failed for absent definitions/phase fields, then passed after implementation. Unreal engine compile remains root-owned.

## Final mount/charge refinement

Crimson mount validation accepts only existing hand_l/r/r2 or lowerarm_l/r/r2 bones; chest and arbitrary skeleton bones are rejected. Default remains NAME_None. Editor-exposed local offset/rotation define the cannon transform relative to the selected arm bone. Its muzzle ignores alternating gun side, and its explicit I22 primitive is visible only for a validated configured arm. Native suite still passes; Unreal test now verifies rejection of spine, acceptance of hand_r2, local offset transform and side-independent muzzle. Charging now changes the existing I19/I22 emitter material to teal and increases its scale with accumulated charge (no new asset). Only weapon sections and weapon tests were edited in this revision; no locomotion blocks modified.

Final review: Gipsy right rocket punch no longer receives blade reach allowance. Striker chest geometry and Cherno shoulder turbines now use the same posed-bone orientation as their muzzle offsets. Canonical local offsets still need rendered reference validation.
