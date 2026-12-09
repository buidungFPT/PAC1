# Campaign environment implementation result

## Changes

- `Scripts/campaign_scene.py`: Unreal-independent deterministic layout descriptions for all nine maps, with clear 1800cm central route, three named mission targets and a PlayerStart. Buildings use prototype Jaeger scale. Original procedural landmarks include Golden Gate towers/deck/suspenders, opera shell approximations, cargo cranes, neon facade strips, fishing boat/coast, rubble, rock fields, glowing seabed fissures and an alien rib/incubator landscape.
- `Scripts/create_campaign_content.py`: creates `/Game/Campaign2013/Maps/<id>` and materials under `/Game/Campaign2013/Materials`. Existing maps are loaded; only actors bearing `PACI1_Campaign2013_Generated` are replaced. Unowned actors are preserved. CampaignGameMode must exist before any asset mutation. Two inspection cameras per map, directional lighting, simple fog and local Breach light. No volumetric fog requirement.
- `Scripts/create_campaign_content.sh`: UE5.4.4 unattended importer wrapper, respecting UE_ROOT.
- `Tests/test_campaign_scene.py`: plain Python route/marker, map differentiation, underwater landmark/color and invalid identifier checks.

## Verification

- First test run failed because campaign_scene did not exist (expected red).
- `python3 -m unittest discover -s Tests -p test_campaign_scene.py`: 3 tests passed.
- `python3 -m py_compile Scripts/campaign_scene.py Scripts/create_campaign_content.py Tests/test_campaign_scene.py`: passed.
- `bash -n Scripts/create_campaign_content.sh`: passed.
- Initial local tests did not establish Unreal API compatibility; actual importer verification is recorded below. Parent handles build/playtest and rendered quality.

## Limits

These are scenic procedural blockouts with landmark silhouettes, not film-quality or shot-matched reconstructions. Opera shells/bone ribs are primitive approximations; water is an opaque static material, no rain/particles/audio or bespoke film assets. No Android performance measurement. Manila layout is speculative pending actual footage reference. Rendered screenshots/reference comparison and navigation/collision playtest remain necessary. Tests conservatively check mesh bounding extents along the route, not full engine collision geometry or player camera clearance.

Do not interpret successful content import as art acceptance or completed cinematic choreography. No changes to existing MechArena/KaijuDuel maps or robot rigs, no commit/push.

## Integration follow-up

- Actor labels are also written as runtime actor tags, including all three TargetPoint objective markers; packaged runtime need not rely on editor labels.
- Added `M_Creature` with runtime vector parameter `Tint`; base color uses Tint and emissive uses Tint × 0.2. Same material supports runtime creature/eye primitive coloring.
- Added noncolliding objective beacon cylinders at exact marker locations and 72 static suspended-silt points in each underwater scene. These are inexpensive primitive cues, not animated particulate simulation.
- Hong Kong and Anchorage use reduced key/fill intensity for a distinct night lighting pass; day cities retain brighter lighting.
- Added a fourth test for navigation beacons, silt collision and lighting differentiation. Observed expected initial failure for missing Creature material, then all 4 tests passed after implementation. Python syntax check passed again.
- Actual UE import was subsequently run and verified below. No screenshot, gameplay or final-art acceptance claimed.


## Actual UE5.4.4 import verification

- Fixed UE5.4.4 fog API compatibility: `set_fog_inscattering_color` and `set_volumetric_fog(False)` use engine-exposed setters rather than nonexistent Python property names.
- Wrapper now defaults to `-useeventloop=false -ddc=NoZenLocalFallback` and project-local `Saved/Campaign2013/DDC`; later command-line arguments remain available for overrides.
- Ran `XDG_CONFIG_HOME=/tmp/paci2013-config bash Scripts/create_campaign_content.sh -abslog=/tmp/paci2013-import.log > /tmp/paci2013-import-console.log 2>&1` with exit code 0.
- Parsed `/tmp/paci2013-import.log`: exactly nine `CAMPAIGN_MAP_SAVED` lines, `CAMPAIGN_CONTENT_COMPLETE`, no `LogPython: Error` or `Traceback`. Confirmed all nine `.umap` files exist under `Content/Campaign2013/Maps`.
- Re-ran four layout tests, py_compile and bash syntax: all passed. Did not rebuild the shared native runtime.
- Environment still logs restricted UDP messaging socket/config writes; these did not prevent content generation. NullRHI import proves asset creation/API compatibility, not rendered appearance, movement, visual fidelity or Android performance.


## Reload validation and persisted collision correction

- Added read-only `Scripts/verify_campaign_content.py`. It loads each saved map, checks CampaignGameMode, exactly one PlayerStart at the intended location, three tagged TargetPoints at expected positions, generated mesh count, ownership/runtime-label tags and all materials including M_Creature.
- Actual reload exposed a real importer issue: setting only CollisionEnabled did not persist the intended override; beacons reloaded with BlockAll. Fixed importer to explicitly save NoCollision/BlockAll profiles. Regenerated all nine maps successfully; wrapper now rejects Python errors/incomplete output even when UE exits 0, using fixed project-local `Saved/Campaign2013/import.log`.
- Validator now checks each mesh's persisted collision profile and performs three horizontal engine capsule traces per map using the actual character radius 105cm and half-height 280cm, centre z=300cm, x=-1000..11000, y=-600/0/+600. Ignores the editor PlayerStart capsule only; environment/beacons remain subject to sweeps.
- UE5.4.4 read-only validator finished with nine CAMPAIGN_VALIDATED lines, completion marker, no Python error/Traceback. All 27 capsule sweeps clear after collision fix. Log: `/tmp/paci2013-content-validation.log`.
- Four plain-Python tests, Python compile and shell syntax passed. This is saved-asset and collision-route evidence; it does not establish dynamic mission combat, rendered quality, Android performance or full player movement/playtest.
