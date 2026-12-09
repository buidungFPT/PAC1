# Clip-only locomotion correction (2026-12-09)

User explicitly requests replacing old animation with new animation after explanation of procedural idle/turn/transitions. No commit. No Git repository. Preserve existing work.

Goal: imported Walk/Run exclusively provide visible locomotion pose, including low-speed starts/stops and turns. Retain ground IK, combat overlays and movement controls/physics. Existing procedural stepping may remain for explicit fallback tests and support timing, but must not contribute to the default visible gait.

Files: Source/PACI1/JaegerVisualComponent.{cpp,h}, Source/PACI1/Tests/JaegerClipTests.cpp, README.md. Backups: Saved/Verification/ClipOnlyLocomotion/Before/. Existing imported Walk/Run assets for all six models; no pipeline changes planned.

Plan: strengthen existing LocomotionClips test (rest/slow start/turn/stopping), build and run RED; implement imported stance and exclusive pose before light IK, use turn intent/angular speed to advance Walk, settle phase when idle; build and full PACI1. automation; render and inspect locomotion plus original 40-image audit if feasible. All Unreal/build invocations use flock Saved/ue-tool.lock.

Progress: test expectations updated, baseline build running. No runtime changes yet.

Completed: runtime and dev trigger corrected; final build exit 0, full automation 16/16 Success, exact 40-image GPU offscreen audit with mismatches=0, all 40 images reviewed. Full findings and limits: docs/locomotion-clips/clip-only-result.md. No commit. No further runtime edits after final build/tests.
