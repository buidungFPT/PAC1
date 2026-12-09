# Runtime (Agent B) result

STATUS: complete. Editor module builds clean, native tests pass, PACI1.Jaegers 7/7 pass (see Round 2).

## Design
- Model table (`JaegerVisualComponent.cpp`): Atlas09, Aether02, Seraph03, Ronin04, Scorpio05, Titan06, Vanguard07 (display ATLAS-09 ...). `ModelCount = 7`. Mesh `/Game/Mechs/<Id>/SK_<Id>`. static_assert ties the tables to ModelCount.
- Removed from the runtime: GipsyDanger material overrides and FX hiding, GD6 sword meshes, all weapon placeholder primitives (`UpdateWeaponPlaceholders`, `WeaponSpin`), Crimson cannon mount (members, `HasValidCrimsonMount`, `CrimsonCannonTransform`), Coyote cannon pivot aiming, third-arm (`*_r2`) handling. The mechas' own geometry is the weapon.
- Muzzle: Atlas = `hand_r` + 45 cm along elbow->hand; Vanguard = `rifle_r` (falls back to `hand_r`) + 80 cm; Titan = `spine` + 70 cm along aim; melee-only models use the hand. `EmitWeaponTransform` mounts effects on `lowerarm_x` (melee, both arms), `lowerarm_r` (Atlas/Vanguard ranged) and `spine` (Titan beam).
- `GetStrikeSegment` reach beyond the hand: Ronin 110, Scorpio 60, Titan 80, others 0. Procedural cross-body slash only for Ronin and Scorpio.
- Clip layer (`JaegerClip.h`): roles `MeleeA/B/C` (asset suffix `Melee_A/B/C`), `HitChest`, `HitHead`, `Death`. `Chain::NextMelee(mask)` cycles A->B->C over the clips that exist (`Id::Count` = none -> procedural strike). Melee warp: attack time -> `AttackImpact * Duration` piecewise (linear for contract clips, impact at 35%). Upper-body mask now includes `clavicle_l/r`; the lower-body mask has no toe. Death = full body + hold last frame (weight 1); upper-body blend for melee/hit; legs stay IK-planted otherwise. `PlayClip(EJaegerClip)` keeps `HitChest/HitHead/Death`; `PlayHitReaction()` alternates chest/head and is ignored during death or within 0.3 s of a hit. Missing asset: `HasClip` false, `PlayClip` false with no state change, melee stays procedural.
- Bugs fixed in the never-compiled partial code: lambda parameter `Names` shadowed the model-name table (-Wshadow error); strike start was detected with a stale `bAttackWasActive` (now `Attack.Time <= 0`); hit-reaction guard referenced melee clips; melee clip now chosen from existing assets only; `SetMeleeMode` cancels a running clip strike.
- New public API: `bMeleeClips` (force procedural strikes; used by the locomotion servo-limit test), `GetClipTime()`, `GetClipWeight()`, `GetClipLength(clip)`. Friend `FJaegerClipFallbackTest`.
- `JaegerWeapons::Cycle::Advance` lost the `CrimsonMountResolved` parameter: `Advance(Dt, Held, Model, Melee, Equipped=false)`. Cooldown/deploy now by weapon kind. `JaegerAttack::IsRanged` = `SupportsCombatModes`. Inventory fields renamed `FlameBeams`, `RocketPunch`.
- `PacificCharacter.cpp`: effect loadout by weapon kind (Cannon keeps the generic gunshot); melee contact effect when the melee kind is not None; weapon labels renamed. `PacificHUD.cpp`: "Q / E OR 1 - 7 : SELECT MECHA". `Config/DefaultGame.ini`: `DirectoriesToAlwaysCook` -> `/Game/Mechs`.

## Weapon mapping
| idx | Mecha | Ranged (Kind) | Melee (Kind) | Label (melee / ranged) |
|---|---|---|---|---|
| 0 | Atlas09 | pulse cannon, right arm (Plasma) | fists (None) | FISTS / PULSE CANNON |
| 1 | Aether02 | none | fists (None) | FISTS |
| 2 | Seraph03 | none | arc fists (Tesla) | ARC FISTS |
| 3 | Ronin04 | none | sword_r blade (Blade) | BLADE |
| 4 | Scorpio05 | none | claws/stinger (Saw) | CLAWS |
| 5 | Titan06 | chest beam (Flame) | rocket punch (RocketPunch) | ROCKET PUNCH / CHEST BEAM |
| 6 | Vanguard07 | rifle_r (Cannon) | fists (None) | FISTS / RIFLE |
Combat modes (ranged toggle) exist only for 0, 5, 6. Missile kind is no longer used by any mecha (still handled by effects).

## Files
Source/PACI1: JaegerVisualComponent.{h,cpp}, JaegerClip.h, JaegerWeapons.h, JaegerAttack.h, PacificCharacter.cpp, PacificHUD.cpp.
Tests: Tests/jaeger_clip_test.cpp, jaeger_weapons_test.cpp, jaeger_attack_test.cpp, jaeger_motion_test.cpp (NextModel 7). Source/PACI1/Tests: JaegerTests.cpp, JaegerWeaponTests.cpp, JaegerWeaponTransformationTests.cpp (rewritten), ModelClarityTests.cpp (rewritten), CharacterVisualTests.cpp, JaegerVisualAudit.cpp, JaegerWeaponVisualAudit.cpp, new JaegerClipTests.cpp. Config/DefaultGame.ini.

## Tests (editor, need Content/Mechs)
`PACI1.Jaegers.ClipChain`, `PACI1.Jaegers.ClipTimeWarp`, `PACI1.Jaegers.ClipSampling`, `PACI1.Jaegers.ClipFallback`; updated `PACI1.Jaegers.ImportedRigsAndSelection`, `PACI1.Jaegers.WeaponDeploymentAndMounts`, `PACI1.Weapons.VisibleTransformation`, `PACI1.Visuals.ModelDetailInputs`, `PACI1.Visuals.MechaAndKaijuAssets`. ClipChain/ClipSampling assert the contract (Melee_A, HitChest, HitHead, Death exist for all 7). Native pure test `Tests/jaeger_clip_test.cpp` covers chain, warp, weights, masks.

## Commands and results
- `flock Saved/ue-tool.lock Scripts/build.sh`, run 1: native tests passed, editor build 1 error (the `Names` shadow), fixed.
- Run 3 (after disk recovery, 27 GB free): native tests all pass (control, motion, dynamics, attack, weapons, clip). Editor build fails only because of the foreign edit below. Not rerun since.

## Round 2 (restore + integration)
- Restored `JaegerVisualComponent.{h,cpp}` to the JaegerClip.h design: `#include "JaegerClip.h"`, `using EJaegerClip = JaegerClip::Id;`, all `JaegerClipPlayer::`/`EJaegerClipPlayer::` replaced, asset path `/Game/Mechs/<Id>/Anims/A_<Id>_<Role>`. The external `SampleLocal` is inlined as `Sequence->GetBoneTransform(...)` in `ApplyClipPose`. Fixed an undeclared `Clip` in the death-hold update (now `TriggerClip`). Added `Playback`, `Mode`, `SampleTime`, `PlaybackWeight` (OneShot/Hold) to `JaegerClip.h`. The rest of the rewritten files already matched my design (7-mecha roster, weapon mapping, muzzle/strike reach, SetMeleeMode cancel, Attack.Time<=0 strike start); no Gipsy/GD6/Crimson/Coyote reference remains in Source/Config/Tests.
- `JaegerDynamics.h` mass table is 7 entries (index clamp `< 7`); `Tests/jaeger_dynamics_test.cpp` loops over 7 models.
- `Scripts/build.sh` compiles and runs `Tests/campaign_rules_test.cpp` after the clip test.
- `Config/DefaultGame.ini`: kept agent C's MapsToCook and `/Game/Campaign/Materials`; `/Game/Mechs` is in `DirectoriesToAlwaysCook`; removed `/Game/Characters` (old assets must not be cooked or referenced).
- Not touched: CharacterVisualTests.cpp, PacificController.

## Commands and results (round 2)
- `flock Saved/ue-tool.lock Scripts/build.sh`: exit 0. Native tests pass (control, motion, dynamics, attack, weapons, clip, campaign rules); editor module compiles with no errors or warnings.
- `flock Saved/ue-tool.lock UnrealEditor-Cmd PACI1.uproject -ExecCmds="Automation RunTests PACI1.Jaegers; Quit" -unattended -nullrhi -nosplash -stdout`: 7 of 7 Success, exit code 0: ClipChain, ClipFallback, ClipSampling, ClipTimeWarp, ImportedRigsAndSelection, RunningSteering, WeaponDeploymentAndMounts. Log: /tmp/claude-1000/s/646985262475/scratchpad/auto1.log. The startup line "Failed to find game directory" appears but is harmless.
- Not run: `PACI1.Weapons.*` and `PACI1.Visuals.*` groups (only the requested PACI1.Jaegers group was run).

## Open issues / requests
- Melee-only mechas never get a ranged mode; Titan has only Melee_A so its strikes repeat one clip.
- Titan has only Melee_A and Ronin only A/B; the chain repeats the available clips.
