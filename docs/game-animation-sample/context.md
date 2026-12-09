# Game Animation Sample integration

## Goal and scope
User downloaded `/home/hiepcao/pacific/GameAnimationSample` (UE 5.4) and requested integration into existing PACI1, not replacing the project. Integrate Epic forward Walk/Run onto all six mechas, preserve original animation assets and light ground IK. No Motion Matching/gameplay replacement, engine upgrade, commits, secrets or unrelated cleanup.

## Plan and verification
- Inspect the installed UE 5.4 IK Rig Python API and source poses. Copy only required Epic source assets with their original package paths; never overwrite unrelated assets.
- Generate explicit source/target rigs and retargeters plus separate `A_<Id>_{Walk,Run}` assets under `/Game/Mechs/<Id>/GASP`. Normalize root travel and loop phase for the existing in-place runtime.
- Add an automation check that runtime uses the new target-skeleton assets. Verify failure before runtime wiring; then prefer GASP locomotion with existing clips as fallback.
- Build with `bash Scripts/build.sh`; run locked `PACI1.` automation and Python asset checks; capture actual gameplay Walk/Run, inspect imagery and record caveats.
- Update README animation provenance/controls and write `docs/game-animation-sample/result.md` with exact commands/results and absolute evidence paths.

## Relevant files
- `Source/PACI1/JaegerVisualComponent.cpp`: `LoadClips`, `MeasureLocomotionClip`, `ApplyLocomotionPose`.
- `Source/PACI1/JaegerVisualComponent.h`: clip getters and current runtime state.
- `Source/PACI1/Tests/JaegerClipTests.cpp`: asset sampling and locomotion/ground IK coverage.
- `Scripts/MechImport`: existing pipeline; leave intact.
- `Source/PACI1/Tests/HeavyLocomotionAudit.cpp`: gameplay capture harness.
- Shared lock: `/home/hiepcao/pacific/PACI1/Saved/ue-tool.lock` for every Unreal process launched by this task.

## Status
12 clips generated under `Content/Mechs/<Id>/GASP`, 18 rigs/retargeters and two normalized source clips under `Content/GASP`. `Scripts/GameAnimationSample/import_locomotion.sh` is repeatable and checks a completion marker because UE may exit 0 after a Python exception. Forward source is rotated -90 degrees around Z in BOTH input animation and source retarget pose. Target pose auto-aligned; source root travel removed from pelvis; one gait cycle selected between left-foot forward maxima, end frame duplicates first. 30 fps avoids UE 5.4 compression subframe assertion (Walk .967s, Run .633s). Titan omits clavicle chains. Original sample and CC0 mecha animation assets preserved.

Runtime GASP preference and `PACI1.Jaegers.GameAnimationSample` test implemented. Red test failed on all 12 old asset paths before wiring. Subsequent Jaegers run passed 9/9 including skating/IK and new source-selection test. Native tests + editor build exit 0 with no compiler warnings; Python assets 9/9. See result.md for evidence.

**Blocked by concurrent source edits, detected 18:17 on 2026-12-09:** another writer changed `JaegerVisualComponent.{h,cpp}` and `JaegerClipTests.cpp` while this task ran. It removed procedural/IK/stride code and added exact leg-pose comparisons. The GASP loader/test additions remain present. Latest full suite: 16/17 success, LocomotionClips failed exact-leg-pose checks on all six models; shared binary was rebuilt again by another process at 18:17:57. Do NOT revert those edits or claim current source is verified. User clarification requested via async question: wait for the other task, or continue after that task has stopped. No further writes to overlapping source until clarified.

Atlas gameplay capture predates those concurrent runtime edits: 289 images (~24s), process exit 143 before 28s harness completion; no telemetry.csv. A 12s Walk/Run MP4 and contact sheet are in `Saved/GameAnimationSample`. Source backups in that folder are from the start of this task, not authority to roll back other writers. Own raw/probe assets moved to `Saved/GameAnimationSample/DevelopmentAssets`; final importer discards its new staging sequences after baking.

## Follow-up: native poses and proper Idle (2026-12-09)
User explicitly superseded the earlier light-IK requirement: remove the old animation mechanics entirely. Runtime now samples imported Idle/Walk/Run and combat clips, without procedural gait, stride warp, leg IK or arm servos. Dedicated Epic standing Idle is retargeted with existing rigs via `bash Scripts/GameAnimationSample/import_idle.sh`; it does not regenerate Walk/Run. New Idle package source: `/Game/Characters/UEFN_Mannequin/Animations/Idle/M_Neutral_Stand_Idle_Loop`; outputs `/Game/Mechs/<Id>/GASP/A_<Id>_Idle`. Initial red tests proved six missing Idle assets and 38–128 degree post-clip leg distortion. Evidence and final status: `docs/locomotion-clips/native-pose-result.md`.
