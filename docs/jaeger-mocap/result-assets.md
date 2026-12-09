# Agent A (assets) result - 7 CC0 mechas in Unreal

Status: DONE. 7 skeletal meshes + 6/7 mechas x 6 roles (Titan06 only Melee_A, Ronin04 only Melee_A/B) imported under `Content/Mechs/<Id>/`. `python3 -m unittest Tests.test_mech_assets` -> 9 tests OK (pytest is not installed on this machine, the file is plain unittest and also runs under pytest).

## Pipeline / files
- Sources: `AssetSources/Mechs/models/*.glb` (7), `AssetSources/Mechs/license/` (ASSET-LICENSE.md, models-LICENSE.txt, CC0-1.0.txt, ASSET-PROVENANCE.md, per-mecha .md notes). CC0, Ramon Linares.
- Blender (5.3.1) `Scripts/MechImport/`: `mech_common.py` (bone renaming, sampling, strike detection), `prepare_mechs.py` (`blender -b --python Scripts/MechImport/prepare_mechs.py [-- Id ...]`), `render_checks.py` (`-- lineup|<Role>|seq:<Id>:<Role>`).
- UE: `Scripts/MechImport/import_mechs.py` + `import_mechs.sh` (flock on `Saved/ue-tool.lock`; `MECH_ONLY=<Id>` limits).
- Outputs `Scripts/Generated/Mechs/`: `clips.json`, `report.json`, `import-report.json`, per mecha `SK_<Id>.fbx`, `Anims/A_<Id>_<Role>.fbx`, PBR PNGs, `metadata.json`, `<Id>_work.blend` (needed by render_checks; delete freely, re-created by prepare). Images (EEVEE, world+sun lighting since the Round 2 recolour; Workbench rendered the metallic mechas black): `lineup.png`, `pose_{Melee_A,Melee_B,Melee_C,HitChest,HitHead,Death}.png` (7 mechas at impact/mid frame, side view, +X to the right), `seq_Ronin04_Melee_A.png`, `seq_Atlas09_Melee_A.png`.
- Unreal: `/Game/Mechs/<Id>/SK_<Id>`, `SK_<Id>_Skeleton`, `Materials/M_*`, `Textures/T_*`, `Anims/A_<Id>_<Role>`.

## Contract status
- Bones renamed per contract (root, pelvis, spine, head, clavicle/upperarm/lowerarm/hand/thigh/calf/foot _l/_r; extras lowercase, `.`->`_`: sword_r, rifle_r, skirt_l, tail_01..11, stinger, wing_root_l, feather_01_l ...). Titan/Vanguard have no clavicle (as in the sources). No toe bone.
- +X forward, Z up, 540 cm (uniform scale, bbox of the armor mesh incl. Seraph's wings / Scorpio's tail), z-min = 0, x/y origin on the root bone. Unreal bounds: height 540.0 for all 7 (import-report.json). Facing proven in UE: the imported sequences put the hand/weapon at positive X of the pelvis at impact (`impact_forward_reach_cm` 116..375).
- Melee impact = first frame of max hand/weapon forward reach, placed at exactly 35% of the clip (clips.json `impact` = .35*duration). Unreal sequence lengths equal clips.json durations.
- Retarget (clips not owned by the mecha): world-space rest-relative rotation delta of each bone (pose * rest^-1) applied on the target rest, root/pelvis translation scaled by pelvis-height ratio, bones missing in the source stay at rest. Self-check after baking: pose error <0.8 deg for all roles (report.json `pose_check_error_deg`).
- Ground lift: the root bone is raised per frame where the skinned mesh would sink below Z=0 (retargeted clips with different leg proportions), capped at 60 cm. Min foot height after lift >= -0.1 cm everywhere.

| Id | Melee_A / B / C | HitChest/HitHead | Death |
|---|---|---|---|
| Atlas09 | own PunchCombo strikes 1/2/3 | own | own Collapse |
| Aether02 | own PunchCombo 1/2/3 | own | own Collapse |
| Seraph03 | Atlas09 PunchCombo (retarget) | own | Atlas09 Collapse |
| Ronin04 | own SwordCombo slashes (f30, f47); only A/B | own | Atlas09 Collapse |
| Scorpio05 | own ClawSlash 1 / StingerStrike / ClawSlash 2 | Atlas09 | Atlas09 Collapse |
| Titan06 | own RocketPunch; only A | Atlas09 | Atlas09 Collapse |
| Vanguard07 | Atlas09 PunchCombo (retarget) | Atlas09 | Atlas09 Collapse |

Melee durations (s): Atlas .71/1.17/.58, Aether .58 x3, Ronin .67/.83, Scorpio 1.25 x3 (capped at 30 frames), Titan 1.25, Seraph/Vanguard = Atlas.

## Commands run and results
- `blender -b --python Scripts/MechImport/prepare_mechs.py` -> MECH_PREPARED x7 (~40 s).
- `blender -b --python Scripts/MechImport/render_checks.py -- lineup Melee_A Melee_B Melee_C HitChest HitHead Death` -> 7 PNG (2048x512), reviewed: all mechas face +X in the lineup (they face the camera at +X), strikes extend to the right in the side-view images, deaths lie on the floor, hits are small recoils.
- `Scripts/MechImport/import_mechs.sh` (flock) -> MECH_IMPORT_COMPLETE 7; 108 uassets, 135 MB `Content/Mechs`. Only warnings: "Not valid bind pose ... Recreating bind pose succeeded" for Seraph/Ronin/Scorpio/Vanguard (multi-mesh GLB parents; UE recovers automatically).
- `python3 -m unittest Tests.test_mech_assets -v` -> 9 tests, OK.

## Materials
Per GLB material: textures Base Color, Normal (flip green channel, TC_NORMALMAP), ORM (G roughness, B metallic, R AO), Emission (x strength, capped at 4); untextured materials use the constant color/metallic/roughness/emission of the glTF. Two-sided, skeletal-mesh usage. Slots mapped by sanitized name (em-dashes in names become `_`).

## Open issues / deviations
- Contract deviation: Ronin04 has only Melee_A/B (the SwordCombo f15 "strike" is a crouching draw, not a hit) and Titan06 only Melee_A (single RocketPunch strike) - the contract allows B/C optional.
- Retargeted Atlas punches on Seraph (wing cannon covers the arm) and Vanguard (rifle) were judged only from low-res side views; they extend forward but are not hand-polished. Retarget lift on those: Seraph 6-13 cm, Vanguard 11-27 cm on punches, 35-44 cm on Death.
- Scorpio Death: Atlas collapse with the long tail -> tail clips through the floor while the body is lifted by the 60 cm cap.
- Strike detection uses forward reach of hands/sword/stinger, so for sword arcs (Ronin) the impact was hand-picked (`MANUAL` in prepare_mechs.py).
- `Scripts/MechAnim/` could not be removed: it now contains `bone_maps.json` (created 16:06 by another agent, not by me). `AssetSources/Quaternius` was already removed.
- Nothing outside my scope was edited. Request for runtime agent: roles available per mecha vary (Ronin A/B, Titan A only) - check `Scripts/Generated/Mechs/clips.json` / asset existence before loading B/C.
- Old `Content/Jaegers*` untouched. `Config/DefaultGame.ini` still cooks `/Game/Jaegers`; `/Game/Mechs` needs `+DirectoriesToAlwaysCook` (runtime agent, Config scope) if the meshes are only loaded by path at runtime.

## Round 2: recolour of TITAN-06 and VANGUARD-07 (done)
- Reason: Titan (royal blue + red V chest + gold horns) read as Mazinger, Vanguard (white/blue/red/yellow) as Gundam. Meshes, bones and anims untouched.
- Scripted + reproducible: `Scripts/MechImport/recolor.py` (RGB->HSV class remap on the base-colour texture, source value/shading/wear kept; `SPEC_OVERRIDES` for the solid-colour materials), called from `prepare_mechs.py` `extract_materials` right after the glTF image is read and before the PNG is written (the packed image in `<Id>_work.blend` is re-packed so renders see the new colours). Run: `blender -b --python Scripts/MechImport/prepare_mechs.py -- Titan06 Vanguard07`.
- Titan06: blue lacquer -> gunmetal (cool grey, 0.62x value), crimson chest -> hazard orange, gold trim/horns (texture and solid material) -> dark steel, reactor/lens emission -> orange. No gold, no blue.
- Vanguard07: white armour -> olive drab, cobalt -> sand, signal red -> dark brown, yellow -> dark khaki, yellow trim material -> dark sand; greys/graphite and the green sensor/purple beam emissions unchanged (dark visor/graphite parts stay dark).
- UE: `MECH_ONLY=Titan06,Vanguard07 MECH_TEXTURES_ONLY=1 Scripts/MechImport/import_mechs.sh` (flock) -> `MECH_RETEXTURED` for both; only `/Game/Mechs/{Titan06,Vanguard07}/Textures` and `Materials` were rewritten, meshes/skeletons/anims not re-imported. `import_mechs.py` now accepts a comma-separated `MECH_ONLY` and the `MECH_TEXTURES_ONLY` switch. (Its "IMPORT_COMPLETE 5" log line in that mode is only the length of the untouched report.)
- Material asset names were kept (`M_TITAN_royal_blue_lacquer__crimson_chest_and_gold`, `M_VANGUARD_white_armor__cobalt_chest_and_signal_red`, `*_aged_gold_trim`, `*_signal_yellow_trim`) so mesh slots and references stay valid; the names are now historical, the colours are the new ones.
- Check: re-rendered `Scripts/Generated/Mechs/lineup.png` (and `pose_Melee_A.png`) and looked at them: Titan is gunmetal grey with an orange chest and dark horns, Vanguard olive/sand/brown; both clearly distinct from the other five (Atlas sand/grey, Aether white, Seraph silver/black, Ronin red, Scorpio black/green) and from Mazinger/Gundam colour schemes. Remaining resemblance is silhouette only (Titan horned head, Vanguard V-fin head), which is mesh and out of scope.
- `python3 -m unittest Tests.test_mech_assets` -> 9 tests OK after the recolour.
