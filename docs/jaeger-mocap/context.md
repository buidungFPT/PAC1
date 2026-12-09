# Replace Pacific Rim robots with CC0 mechas + IP cleanup — handoff context

## Goal (user decisions 2026-12-09)
1. Replace all 8 Pacific Rim robots with the 7 CC0 mechas from `/home/hiepcao/Documents/atlas-09` (license: `ASSET-LICENSE.md`, `public/models/LICENSE.txt`; models `public/models/*.glb`, blends `blender/*.blend`, build scripts `scripts/`).
2. Remove Pacific Rim IP from everything the player sees, in this same pass.
3. Keep and adapt the partial clip-player code already in the tree (`Source/PACI1/JaegerClip.h`, clip code in `JaegerVisualComponent.{h,cpp}`, `Tests/jaeger_clip_test.cpp` + its line in `Scripts/build.sh`, `PlayClip(EJaegerClip::Death)` in `Campaign/CampaignGameMode.cpp`). It is UNBUILT/UNTESTED.
Walk/run stay procedural (foot-planted IK in `UJaegerVisualComponent`).

## Mecha roster (slot order = new model index)
| idx | Id | Display name | GLB | Own clips (glb) |
|---|---|---|---|---|
| 0 | Atlas09 | ATLAS-09 | atlas-09.glb | Backflip Collapse HitChest HitHead KneelFire Knockback PunchCombo Run Sentinel Walk |
| 1 | Aether02 | AETHER-02 | aether-02.glb | + DodgeRoll |
| 2 | Seraph03 | SERAPH-03 | seraph-03.glb | HitChest HitHead Knockback Flight WingDeploy KneelFire… (no PunchCombo/Collapse) |
| 3 | Ronin04 | RONIN-04 | ronin-04.glb | SwordCombo SwordSlash SwordBlock BladeSalute PunchCombo HitChest HitHead Knockback… (no Collapse) |
| 4 | Scorpio05 | SCORPIO-05 | scorpio-05.glb | ClawSlash StingerStrike (no hit/death/punch) |
| 5 | Titan06 | TITAN-06 | titan-06.glb | RocketPunch ChestBeam (no hit/death/punch) |
| 6 | Vanguard07 | VANGUARD-07 | vanguard-07.glb | RifleBurst ShieldGuard BoostJump (no hit/death/punch) |
All rigs share names: root, pelvis, chest, head, shoulder.L/R (not titan/vanguard), upper_arm.L/R, forearm.L/R, hand.L/R, thigh.L/R, shin.L/R, foot.L/R, plus extras (sword.R, rifle.R, skirt.*, tail_01..11, stinger, wing_*/feather_*).

## Asset contract (assets agent produces, runtime agent consumes)
- Skeletal mesh `/Game/Mechs/<Id>/SK_<Id>`, skeleton `/Game/Mechs/<Id>/SK_<Id>_Skeleton`, materials/textures under `/Game/Mechs/<Id>/Materials|Textures`.
- Bone renames to the names the runtime uses: chest→spine, upper_arm.X→upperarm_x, forearm.X→lowerarm_x, hand.X→hand_x, thigh.X→thigh_x, shin.X→calf_x, foot.X→foot_x, shoulder.X→clavicle_x (x = l/r). pelvis, head, root unchanged. Extras: lowercase, `.`→`_` (sword_r, rifle_r, tail_01, wing_root_l…). No toe bone (runtime does not need one).
- Facing +X, Z up, height 540 cm (uniform scale), feet on Z=0 in rest pose — same as the old robots (see `Scripts/Generated/Jaegers/*/facing-verification.json`, `Scripts/prepare_jaegers.py` for the old pipeline).
- Anim sequences `/Game/Mechs/<Id>/Anims/A_<Id>_<Role>` with Role ∈ `Melee_A, Melee_B, Melee_C, HitChest, HitHead, Death`.
  - Melee_*: segments of the mecha's signature melee (Ronin SwordCombo, Scorpio ClawSlash/StingerStrike, Titan RocketPunch) or PunchCombo split into strikes; only as many as exist (A required, B/C optional). Each melee clip is trimmed so its impact (max hand/weapon reach) is at exactly 35% of its duration ⇒ runtime stretches it to the 1.0 s `JaegerAttack::Cycle` and impact lands at t=.35.
  - HitChest/HitHead: own clip, else copied from ATLAS-09 by bone name (same rig naming).
  - Death: own Collapse, else ATLAS-09 Collapse.
  - Mechas with no punch/melee clip (Aether/Seraph/Vanguard if needed) use ATLAS-09 PunchCombo segments.
- `Scripts/Generated/Mechs/clips.json`: `{ "<Id>": { "<Role>": {"source": "...", "duration": s, "impact": s_or_null} } }`.

## Runtime facts
- `UJaegerVisualComponent` (`Source/PACI1/JaegerVisualComponent.{h,cpp}`): model table `Ids[]/Names[]` lines ~20-23, `SelectModel` loads `/Game/Jaegers/%s/SK_%s`; `ModelCount = 8` in header; Gipsy-specific material/GD6 weapon code (~line 700-820), Crimson cannon mount props in header.
- Weapons per model index: `Source/PACI1/JaegerWeapons.h` (Kind by model, cooldowns), `JaegerAttack::IsRanged(Model)` in `JaegerAttack.h`. Pure tests `Tests/jaeger_weapons_test.cpp`, `Tests/jaeger_attack_test.cpp`.
- Damage to player: `ACampaignMech::TakeDamage` → `ACampaignGameMode::Hurt` (`Campaign/CampaignGameMode.cpp`). KaijuDuel fighters are procedural.
- Automation tests in `Source/PACI1/Tests/*.cpp` reference old ids/paths (JaegerTests.cpp, ModelClarityTests.cpp, JaegerWeapon*Tests.cpp, visual audits).
- `Config/DefaultGame.ini`: `+DirectoriesToAlwaysCook=(Path="/Game/Jaegers")`.

## IP cleanup scope
User-visible: robot names, kaiju species (Knifehead, Slattern, Raiju, Scunner, Otachi, Leatherback, Onibaba, Trespasser), characters (Raleigh, Mako, Pentecost…), "Jaeger"/"Drift"/"Shatterdome"/"Breach"/"Anteverse"/"Operation Pitfall"/"K-DAY" wording, stage titles/objectives, HUD text, campaign story beats copied from the film → original names and an original storyline with the SAME mechanics/stage count. Internal C++ identifiers containing "Jaeger"/"Kaiju" stay (not player-visible). Old assets (`Content/Jaegers`, `Content/JaegersRedesign`, `AssetSources/Jaegers2013`, GD6 weapons) are de-referenced but NOT deleted (user will decide). Old `docs/*` history is left as-is.

## Rules
- No git here; no commits. Other agents edit the same tree in parallel: stay inside your write scope, never revert others' changes. Need a change outside scope → write it in your result file as a request.
- Wrap every `Scripts/build.sh` and every `UnrealEditor-Cmd` run in `flock /home/hiepcao/pacific/PACI1/Saved/ue-tool.lock …`.
- Engine `/home/hiepcao/Applications/Unreal_Engine_5.4.4`; Blender `/snap/bin/blender` (5.3.1). Editor invocation pattern: `Scripts/import_redesigned_robots.sh`.

## Assignment
| Agent | Write scope | Result |
|---|---|---|
| A assets | `Scripts/MechImport/**` (new), `Scripts/Generated/Mechs/**`, `AssetSources/Mechs/**` (copy of the CC0 sources + license), `Content/Mechs/**`, `Tests/test_mech_assets.py`; may delete the now-unused `AssetSources/Quaternius` and empty `Scripts/MechAnim` | `docs/jaeger-mocap/result-assets.md` |
| B runtime | `Source/PACI1/JaegerVisualComponent.{h,cpp}`, `JaegerClip.h`, `JaegerWeapons.h`, `JaegerAttack.h`, `JaegerMotion.h`, `PacificCharacter.{h,cpp}`, `PacificHUD.{h,cpp}` (robot-name display only), `Source/PACI1/Tests/**` except Campaign/KaijuDuel tests, `Tests/jaeger_*_test.cpp`, `Scripts/build.sh`, `Config/**` | `docs/jaeger-mocap/result-runtime.md` |
| C IP cleanup | `Source/PACI1/Campaign/**`, `Source/PACI1/KaijuDuel/**`, `Source/PACI1/Tests/KaijuDuelTests.cpp`, `KaijuVisual.h`, `PacificArena.*`, `PacificEffects.*`, `PacificController.*`, campaign/kaiju content scripts (`Scripts/create_campaign_content.*`, `campaign_scene.py`, `build_campaign.sh`, `play_*.sh`, `verify_campaign*`, `create_kaiju_arena.py`, `Tests/test_campaign_scene.py`, `Tests/campaign_rules_test.cpp`), generated campaign maps under `Content/Campaign2013`, `README.md` | `docs/jaeger-mocap/result-ip.md` |
Shared API fixed now: `UJaegerVisualComponent::PlayClip(EJaegerClip)` with `EJaegerClip::{HitChest, HitHead, Death}` (B keeps these names); C calls it from Campaign for hit (alternate chest/head) and death (already present).

## Final verification (main agent)
1. Assets: `python3 -m pytest Tests/test_mech_assets.py Tests/test_jaeger_materials.py Tests/test_campaign_scene.py`.
2. `Scripts/build.sh` (native tests + editor module).
3. `UnrealEditor-Cmd PACI1.uproject -ExecCmds="Automation RunTests PACI1.; Quit" -unattended -nullrhi` — all pass.
4. `grep -rIE` the IP name list over Source/Scripts/Config/Content-referencing code → only internal identifiers remain.
5. `PlayClip` called outside Tests; screenshots of each mecha (attack/hit/death) under `Saved/Verification/Mechs/`.

## Round 2 decisions (user, 2026-12-09)
- Old-plan files written by an external codex run (JaegerClipPlayer.{h,cpp}, AssetSources/MotionLibrary, Scripts/MechAnim) were DELETED. JaegerVisualComponent.{h,cpp} still reference JaegerClipPlayer → agent B restores them to the JaegerClip.h / 7-mecha design.
- Kaiju: drop the film meshes from /Game/Characters; monsters become simple procedural block shapes with M_Creature (agent C, KaijuVisual.h). Same gameplay/collision sizes. Also C now owns Source/PACI1/Tests/CharacterVisualTests.cpp and PacificController (digit keys 1-7).
- Old Pacific Rim assets (Content/Jaegers, Content/JaegersRedesign, AssetSources/Jaegers2013, Content/Characters) are KEPT on disk but must not be referenced by code/config/cook.
- TITAN-06 and VANGUARD-07: recolor (agent A) so they don't read as Mazinger / Gundam: no blue+red V-chest+yellow horns for Titan, no white/blue/red/yellow Gundam scheme for Vanguard. Re-import, re-render lineup.
- Agent B also: JaegerDynamics.h mass table → 7 entries; add campaign_rules_test.cpp compile+run to Scripts/build.sh; keep C's MapsToCook edits in Config/DefaultGame.ini.
