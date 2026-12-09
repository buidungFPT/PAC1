# PACI1 character visual integration — 2026-12-07

User requested removal of three black rays in front of Gipsy and integration of supplied Kaiju models. Work is limited to PACI1; sibling PacificRim project is a read-only asset source.

- Gipsy model selection hides only imported searchlight1_spot and effect_PC material sections at every LOD; selecting another model resets visibility. The armor, mesh and rig remain intact.
- Copied eight character folders from /home/hiepcao/pacific rim/Content/Characters to PACI1/Content/Characters without changing package paths. All 67 uasset files match source SHA256 hashes. These retain existing imported textures/materials, skeletons and Idle/Walk/Attack animations. Asset preparation/provenance remains in sibling ContentSource/Characters/<name>/Generated/character.json; no new downloads.
- Training targets and duel Knifehead now display the supplied Knifehead mesh. Campaign enemies use their corresponding supplied mesh with idle animation; Raiju remains procedural because no supplied Raiju package was found. Combat rules and collision are preserved. Walking/attack clip integration is not part of this patch.
- Added /Game/Characters to cook directories. No map changes, no commits/push, no sibling project edits.

Validation: PACI1Editor Linux Development build passed. Unreal MatchLifecycle (including imported Knifehead visual and animation assertions) and TargetLifecycleAndCover passed. Expanded Jaeger test confirmed FX visibility checks but failed an unrelated StrikerEureka locomotion assertion (12.96cm/frame foot jump); locomotion code was not changed by this patch. Targeted Unreal PACI1.Visuals.GipsyFXAndKaijuAssets returned Result={Success}: exactly three Gipsy FX materials hidden at every LOD, armor visible, all eight Kaiju visuals load and idle animations play. Native KaijuCombatTests also passed. The headless editor process exits 1 with a sandbox UDP messaging socket error, despite the individual test success; do not describe the whole process as exit 0. Logs /tmp/paci1-visual-build.log and /tmp/paci1-visual-tests.log. Desktop image verification unavailable from sandbox; restart the user editor to load rebuilt module.

Targeted visual log: /tmp/paci1-character-visual-test.log. No fresh rendered screenshot or desktop visual acceptance.
