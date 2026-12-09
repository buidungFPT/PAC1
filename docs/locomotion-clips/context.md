# Walk/Run mocap clips drive locomotion — handoff

## Goal (user decision 2026-12-09)
Replace procedural walk/run look with the mechas' own Walk/Run clips (atlas-09 GLBs).
- Walk: own clip (Atlas09, Aether02); others borrow ATLAS-09 Walk retargeted by bone name (user choice "a").
- Run: every mecha's own Run clip.
- Keep a light IK layer: feet follow ground height under the clip foot, pelvis drops for the lower foot. Gait shape comes from the clip.

## Root cause of the complaint
docs/jaeger-mocap/context.md decided "Walk/run stay procedural" without user approval; only Melee/Hit/Death clips were imported.

## Design
- Pipeline (`Scripts/MechImport/prepare_mechs.py`): roles `Walk`, `Run` added. Loop clips are rotated so frame 0 = left foot furthest forward
  (walk/run share phase), last frame == first. clips.json gets `loop: true`.
- Runtime (`JaegerClip.h`): Ids `Walk`, `Run` appended after `Death` (melee ids must stay 0..2). Pure helpers: loop time, stance speed, contact phase.
- `UJaegerVisualComponent`: loco clips drive all upper+lower bones. Phase clock advances by signed forward speed / cycle distance
  (cycle distance measured from the imported clip's planted-foot speed at load). Walk/Run blended by existing `RunWeight` at shared phase.
  Weights: lower body `LocoWeight` (speed based), upper body also × (1-FireBlend) and 0 while a strike is active; aim re-added on spine.
  Legs: SolveLeg to clip foot + ground offset, knee pole from the clip knee. Procedural contact planner keeps running underneath
  (idle, turn-in-place, blending out); foot-contact events come from clip contact phases while the clip dominates.
- `bLocomotionClips` flag (like `bMeleeClips`) keeps the procedural-gait automation tests testing the fallback.

## Verify
blender prepare -> import_mechs.sh -> Scripts/build.sh (native tests + editor build) -> automation `PACI1.` -> in-game capture.

## Progress (2026-12-09 17:02)
- [x] Pipeline: `Scripts/MechImport/{mech_common,prepare_mechs}.py` roles Walk/Run; Blender run OK; old roles unchanged.
- [x] Import: `bash Scripts/MechImport/import_mechs.sh` OK, `Content/Mechs/<Id>/Anims/A_<Id>_{Walk,Run}` for all 6.
- [x] Runtime: `JaegerClip.h` (Walk/Run ids, GroundSpeed, ContactPhase, Crossed, CadenceSpeed, StrideScale,
  WalkMinRate .65 / RunMinRate .55), `JaegerVisualComponent.{h,cpp}` (MeasureLocomotionClip, ApplyLocomotionPose,
  phase/cadence/stride warping, light IK with ClipFeet read before pelvis drop, clip contact events, WaitOnExistingCompression).
- [x] Native test `Tests/jaeger_clip_test.cpp` passes. `bash Scripts/build.sh` exit 0, no warnings (last build 17:01).
- [x] `JaegerTests.cpp` FJaegerAssetTest sets `bLocomotionClips=false` (it tests the procedural layer).
- [ ] Automation `PACI1.Jaegers` on the CURRENT build: NOT run yet. New test `PACI1.Jaegers.LocomotionClips`
  (`Source/PACI1/Tests/JaegerClipTests.cpp`). The previous run (before stride warping) failed on sole skating
  (cycle distance was wrong: used total backward travel instead of stance sweep speed) and IK double offset (+50 vs +25);
  both fixed in code, unverified. All other Jaegers tests passed then.
- [ ] Full `PACI1.` automation, python tests (`python3 -m unittest Tests.test_mech_assets`; ROLES now includes Walk/Run).
- [ ] In-game visual check (walk/run look, stride warping amount, Scorpio tail under Atlas Walk may dip ~20 cm).
- [ ] README "Điều khiển" section still describes the procedural gait: update to Walk/Run clips + light IK.

## Known facts
- Clip natural ground speed: Walk ~150-230 cm/s, Run ~1000-1200 cm/s; game walk ~100, run 2.2x walk (~220).
  Hence cadence floor + stride warping instead of pure speed sync (pure sync = 5x slow-motion run).
- First editor load of a just-imported sequence sampled rest pose (cycle=0) -> fixed with WaitOnExistingCompression (unverified).
- Automation command (holds the shared lock):
  `flock Saved/ue-tool.lock $UE/Engine/Binaries/Linux/UnrealEditor-Cmd $PWD/PACI1.uproject "-ExecCmds=Automation RunTests PACI1.Jaegers;Quit" -unattended -nullrhi -nosplash -nop4 -stdout -FullStdOutLogOutput`
  (UE=/home/hiepcao/Applications/Unreal_Engine_5.4.4). Grep `Test Completed`, `LOCO_`, `MECH_LOCO_CLIP`, `Error:`.
