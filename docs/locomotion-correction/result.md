# Running and turn posture correction

User confirmed the requested fix is both running and turning, after rejecting prior appearance. Implemented in the live `UJaegerVisualComponent::UpdatePose` path used by `APacificCharacter` and `UJaegerMovementComponent`.

## Reproduced causes

- Fresh compiled baseline failed existing run-arm checks: Gipsy shoulder sweep3.16°, Striker3.60°, Coyote4.19°. A selected/deployed ranged weapon held FireBlend at1 without firing, disabling both running coil and counterstroke. Newer weapon readiness had therefore overridden the previous locomotion action.
- Solved foot separation versus hip separation was1.32 for Crimson and about2.03 for Tacit/Romeo/Horizon. Imported wide reference foot positions were reused in both forward and turn landing targets. A new actual-bone regression failed on these four models before correction.
- During turns, RunWeight remains0 and arms were still initialized from the imported calibration pose, leaving elbows spread.

## Changes

- Locomotion activity releases passive weapon bracing, while actual firing still takes priority and stationary weapon readiness remains. Active walking/turning has relaxed arms beside the chassis; running layers its existing elbow recovery and contact counterstroke on top. Deployment, shots, strikes and weapon geometry are untouched by this correction.
- Each foot home retains imported X/Z and sole calibration but limits outboard Y to its own hip. The same home drives initial stance, new footsteps, turn openings and adaptive landing. This fixes stance width without changing segment lengths or sliding planted soles.
- Tests measure real solved run and settled-turn foot/hip width, active-turn upper-arm lateral splay and a nonempty sample window. The walking motion test now compares directions inside the same walking action instead of comparing a locomotion posture to the bind A-pose; its original motion bounds remain.
- README documents the corrected pose priorities and stance.

## Fresh verification

- Editor build passed: `Saved/Verification/LocomotionCorrection/build-final.log`.
- All five required native suites passed: `native.log`.
- Full `PACI1.` Unreal automation passed11/11: `final.log`, including imported rigs, real movement steering, deployed weapons, transformation effects, projectiles/cover, city environment and duel lifecycle. Runner exits1 due forced `TestExit`; individual results all Success with no failed expectations.
- All eight run width ratios are0.981–1.008; settled turn width ratios0.983–1.005. Turn lateral upper-arm ratios0.169–0.206. Gipsy run arm sweep47.16°, Striker44.79°, with firing and weapon tests still passing. Planted position and segment-length checks remain unchanged and pass.
- Fresh diagnostic projections were inspected for Gipsy/Striker/Tacit/Horizon: `run-comparison.png/.gif` and `turn-comparison.png/.gif` beside actual UE bone CSVs in `Saved/Verification/LocomotionCorrection`. Sampled turn feet do not cross; minimum signed width/hip ratio0.747–0.969. This is a diagnostic observation, not a mesh clearance guarantee.
- Read-only review: `docs/locomotion-correction/review.md`; no blocking source defect found. Reviewer sample-count suggestion implemented and verified.

No functioning graphics window is available in this session. These are solved-bone projections, not screenshots of the rendered mesh or a claim of exact film animation. In-game visual acceptance and mesh clearance still require a rendered playtest. Restart an already running game/editor process to load the newly built C++ module.

Scope: root changed only UpdatePose, the relevant ImportedRigs regression section and the motion README sentence. Concurrent weapon-emitter and placeholder-shadow edits visible against the backup belong to other work and were preserved. Environment assets were not regenerated in this task. Backups and baseline failures remain under `Saved/Verification/LocomotionCorrection/Before` and `baseline.log`/`track-red.log`.
