# Agent C — IP cleanup result

## Original setting (IRONTIDE)
Bulwark Corps two-pilot mechs hold back the "Brood", creatures that climb out of the Tidegate, a living gate on a trench
floor. Operation Lantern: the escort mech Anvil overloads its reactor to clear the way, the pilots take a core sample from
the Thornmother to be admitted, cross into the Undervault, evacuate Navigator Okoye, prime the reactor and eject Pilot Whitlock
to seal the Tidegate. Mechanics, 9-stage count, event flow and test coverage are unchanged.

## Name mapping
| Old | New |
|---|---|
| namespace `Campaign2013`, save slot, test `PACI1.Campaign2013.*`, `/Game/Campaign2013`, tag `PACI1_Campaign2013_Generated` | `CampaignRules`, `Campaign`, `PACI1.Campaign.RuntimeProgression`, `/Game/Campaign`, `PACI1_Campaign_Generated` |
| Stage `Slattern` / `BiologicalGate` / `Anteverse` | `Matriarch` / `LivingGate` / `Undervault` |
| Event `SlatternArrived/Defeated`, `StrikerDetonated`, `EjectMako`, `EjectRaleigh` | `MatriarchArrived/Defeated`, `AnvilOverloaded`, `EvacuateNavigator`, `EjectPilot` |
| `hasKaijuSignature`, `makoSafe` | `hasCoreSample`, `navigatorSafe` |
| species Knifehead / Slattern / Raiju / Scunner / Otachi / Leatherback / Mutavore | Spearback / Thornmother / Sparkjaw / Tuskhound / Skyrender / Mudhide / Gloomcrawler |
| Striker (escort mech) / Mako / Raleigh | Anvil / Navigator Okoye / Pilot Whitlock |
| Breach / Anteverse / Operation Pitfall / Shatterdome / "Kaiju" / PACIFIC RIM HUD title | Tidegate / Undervault / Operation Lantern / Bulwark Corps / creature, Brood / IRONTIDE |
| maps SanFrancisco, Manila, TokyoMemory, AnchorageCoast, SydneyWall, HongKongHarbour, HongKongCity, BreachSeabed, Anteverse | LisbonBridge, LagosStreets, BusanArchive, TromsoCoast, ValparaisoBarrier, SingaporePort, SingaporeCity, TidegateTrench, Undervault (index order and mechanics unchanged) |
| titles (K-DAY // SAN FRANCISCO … OPERATION PITFALL) | FIRST TIDE // LISBON, AFTERMATH // LAGOS, THE ARCHIVE // BUSAN, TROMSO // SPEARBACK, SEAWALL // VALPARAISO, SINGAPORE // PORT, SINGAPORE // CITY, OPERATION LANTERN // THE TIDEGATE, … // UNDERVAULT |
| scene labels GoldenGateTower/Deck, AntiKaijuWall, OperaShell/Podium; material `Breach` (`M_Breach`) | BridgeTower/Deck, SeaWall, PavilionShell/Podium; `Tide` (`M_Tide`) |
| duel: `Knifehead`, `bKnifehead`, `IsKnifehead`, HUD "PACIFIC RIM / SHATTERDOME / JAEGER / KNIFEHEAD CATEGORY III / KAIJU NEUTRALIZED" | `Monster`, `bMonster`, `IsMonster`, "IRONTIDE / BULWARK CORPS / MECH / SPEARBACK CLASS III / CREATURE DOWN" |

## Files changed
- Campaign: `Source/PACI1/Campaign/{CampaignRules.h,CampaignGameMode.h,CampaignGameMode.cpp,CampaignTests.cpp}`
  (hit reaction: `ACampaignMech::TakeDamage` calls `PlayClip` alternating `HitChest`/`HitHead` via new private `HitCount`,
  falling back to `PlayHitReaction()` if the mech has no clip; death `PlayClip(EJaegerClip::Death)` kept).
- Duel: `KaijuDuel/{DuelFighter.h,DuelFighter.cpp,DuelGameMode.h,DuelGameMode.cpp,DuelHUD.cpp}`, `Tests/KaijuDuelTests.cpp`.
- `KaijuVisual.h` (rewritten in round 2, see below), `PacificArena.cpp`.
- Scripts: `campaign_scene.py`, `create_campaign_content.py` (also new optional `-CampaignMaps=A,B` batching), `verify_campaign_content.py`, `refresh_city_visuals.py`, `create_campaign_content.sh`, `verify_campaign.sh`, `build_campaign.sh`, `play_campaign.sh`.
- Tests: `Tests/campaign_rules_test.cpp`, `Tests/test_campaign_scene.py`.
- `README.md` (new game description, roster + CC0 credit "Ramon Linares via atlas-09, attribution optional", removed film names).
- `Config/DefaultGame.ini` (outside my scope, only the 9 `MapsToCook` lines + `Campaign/Materials` cook dir; request B/main to keep them).
- Content: generated `Content/Campaign/{Maps,Materials}` (9 maps, 22 materials); deleted generated `Content/Campaign2013`.

## Commands and results
- `c++ -std=c++17 -Wall -Wextra -Werror -pedantic Tests/campaign_rules_test.cpp` -> "Campaign rules: all checks passed".
- `python3 -m unittest Tests.test_campaign_scene` -> 6 tests OK (pytest is not installed on this machine, so `python3 -m pytest` fails with "No module named pytest").
  Collision-baseline hashes: LisbonBridge, ValparaisoBarrier and the two underwater maps were re-baselined only for the label/material rename; I verified that mapping the new names back to the old ones reproduces the old hashes exactly (geometry unchanged); the other 5 hashes are unchanged.
- Map regeneration under flock with the existing editor binary: a single full run crashes reproducibly at the 6th map (nullrhi `RHIReadSurfaceData` hit-proxy readback, `TArray` invalid size) on the old path. Batched runs (`-CampaignMaps=...`) all succeeded; all 9 maps written.
- `verify_campaign_content.py` under UnrealEditor-Cmd: CAMPAIGN_VALIDATED for all 9 maps (mesh counts, tags, PlayerStart, markers, capsule route sweeps), CAMPAIGN_VALIDATION_COMPLETE.
- `Scripts/build.sh` under flock (twice): native tests (control/motion/dynamics/attack/weapons/clip) pass; the editor build FAILS only in agent B's in-progress files (`JaegerClipPlayer.h:18 FTransform` conflict, `EJaegerClipPlayer` undeclared in `JaegerVisualComponent.h`, `Tests/JaegerClipTests.cpp`). No error was reported in my files; `CampaignGameMode.cpp` was compiled in that run, but a full clean build of my code is NOT confirmed until B fixes those.
- Not run: UE automation tests (main agent), `campaign_rules_test` is not in `Scripts/build.sh` (request to B: add a compile/run line for `Tests/campaign_rules_test.cpp`).

## Round 2: film monster meshes removed (user decision 2a)
- `KaijuVisual.h` now builds each species procedurally from engine basic shapes (`/Engine/BasicShapes`) tinted with the generated `M_Creature` material; no skeletal meshes, nothing references `/Game/Characters` any more (code, config, cook). The assets stay on disk.
  Silhouettes: Spearback (biped with a forward blade head), Thornmother (biped, three tails, horns and crest), Skyrender (slim, winged, beak), Tuskhound (low quadruped with tusks), Mudhide (squat armoured dome, club tail), Gloomcrawler (low six-legged with pincers), Sparkjaw (eel body, open jaw, glowing dorsal fins). Idle bob/sway runs on a weak-bound 30 Hz timer; no attack lunge on these (cheap-only rule).
- `ACampaignEnemy::Configure` now just sets health/scale and calls `AttachKaijuVisual`; its old duplicate `Part()` block code was removed (collision capsule, health, attack timing untouched). Sparkjaw now also uses the shared builder.
- Duel monster: the existing procedural monster in `DuelFighter.cpp` (blade head, StrikePivot lunge on attack) is now the visible one; I removed the `AttachKaijuVisual` call that hid it. It keeps the `M_Prototype` duel material, not `M_Creature` (tell me if you want M_Creature there).
- `PacificArena.cpp` target still calls `AttachKaijuVisual(..., "Spearback", ...)`, now procedural.
- `Tests/CharacterVisualTests.cpp` (now mine): test `PACI1.Visuals.MechaAndCreatureVisuals`; loops the 7 new species and asserts the build succeeds, no skeletal mesh, >= 10 parts, every part has a material, `M_Creature` loads, and all silhouettes have distinct extents. `KaijuDuelTests.cpp` now asserts no skeletal mesh plus visible `Body` and `HeadBlade` parts.
- `PacificController.cpp`: digit keys now 1-7.
- `Config/DefaultGame.ini`: removed `DirectoriesToAlwaysCook /Game/Characters`.
- Build (`Scripts/build.sh` under flock): exit 0, native tests pass, editor module links.
- Automation under flock (`Automation RunTests PACI1.Campaign+PACI1.KaijuDuel+PACI1.Visuals`; note the `;`-separated three-command form only ran the first group because Quit fired early): PACI1.Campaign.RuntimeProgression Success, PACI1.KaijuDuel.MatchLifecycle Success, PACI1.Visuals.MechaAndCreatureVisuals Success, PACI1.Visuals.ModelDetailInputs Success. Not visually inspected (nullrhi); silhouettes were not rendered.

## Leftovers / open issues
- Film-name grep over Source/Config/Tests/README/Scripts: none, except `Scripts/audit_model_clarity.py:30` which scans `/Game/Characters` (old-asset audit script, outside my scope).
- Old monster assets `Content/Characters/*` are unreferenced but still on disk (kept per decision).
- Internal names kept as allowed: `Jaeger`, `Kaiju*` identifiers, `/Game/KaijuPrototype`, class names, `Content/Jaegers*`.
- Stale `Saved/Campaign2013` directory left (cache only). Old docs untouched.
- Scene RNG seeds `+2013`/`+72013` in `campaign_scene.py` kept (invisible; changing them would change all layouts).
- Mech display names and `PacificHUD`/`PacificCharacter` text belong to agent B.
