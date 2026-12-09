# Independent heavy locomotion review

Read-only code review of the explicitly assigned files; no engine build, editor, process control, or source edits. Snapshot reviewed 2026-12-07 while main agent performs integration.

## Findings

### P2 — pose clock drops elapsed time on frames above 100 ms

Evidence: `Source/PACI1/JaegerVisualComponent.cpp:169` replaces the movement callback's DeltaTime with min(DeltaTime, .1). `JaegerMovementComponent.cpp:40` integrates its supplied delta using Dynamics::Advance, which subdivides and consumes all elapsed time (`JaegerDynamics.h:37-39`). Thus a .25 s frame at 100 cm/s advances the capsule about 25 cm but advances gait only .1 s. In particular, during Transfer both world anchors remain fixed while the body advances; repeated 5–8 FPS frames progressively outrun step timing. The geometric reach correction can only lower the pelvis; if horizontal hip-to-anchor distance exceeds total chain length, HeightLimit becomes zero and SolveKnee still clamps the requested foot distance, visibly losing sole contact. TurnSpeed and computed acceleration are also inflated by the truncated denominator.

This is a source-confirmed time mismatch, not a rendered hitch reproduction. Current rig test runs exclusively 60 Hz (`Source/PACI1/Tests/JaegerTests.cpp:65`) and capture exclusively 24 Hz, so neither covers it. Suggested focused verification: rerun the existing start/cruise/reverse sequence with occasional .2/.25 s updates, assert stance contact and bounded pelvis descent. Consume elapsed pose time through bounded substeps (including interpolated owner transforms) or explicitly reconcile anchors safely after a long frame.

### P2 — ground anchors stay active while CharacterMovement falls

Evidence: `PacificCharacter.cpp:96-97` sends velocity/aim but no grounded state to UpdatePose; `JaegerVisualComponent.cpp:165-168` has no movement-mode branch. Once initialized, stationary anchors remain at the last ground positions; bWalking uses horizontal speed/intent/turn only (`:218`), and recovery compares horizontal distance only (`:220`). Falling straight down after leaving support therefore keeps the feet targeting the old world height while the capsule descends, eventually bending legs upward against unsupported anchors. `JaegerMovementComponent.cpp:27-31` explicitly supports falling via Super, so collision falling itself survives, but grounded visual constraints do not. Landing on a lower floor also has no explicit reinitialization unless a single-frame translation exceeds 540 cm.

This is source-derived; no ledge/fall rendered verification was permitted. If this pass guarantees only the flat arena, retain as an explicit limitation. Otherwise pass grounded state to the visual solver, release support during falling, and replant on landing; verify stepping off a raised platform and landing without a false planted sole or foot-contact sound in midair.

## Checks passed

- Compiled and ran `Tests/jaeger_dynamics_test.cpp` with g++ -std=c++17 -O2: PASS. Covers F/m, traction, actuator ramp, stop/reverse, angular response, mass-specific 3–5 s acceleration, external overspeed retention, and timestep subdivision.
- Compiled and ran `Tests/jaeger_motion_test.cpp` with g++ -std=c++17 -O2: PASS. Covers transfer/swing/settle sequencing, alternating supports, smooth lift, IK lengths, selection wrapping and invalid input.
- Source review: post-movement OnMovementUpdated pose callback avoids the earlier pre-translation anchor-order problem. ConfigureModel preserves linear and yaw momentum by mass/inertia ratio; failed selection leaves physics unchanged. No direct movement velocity snap on reversal found. Sole orientation remains world anchored during stance, and both legs are solved with fixed lengths.

## Limits

No Unreal tests, captures, or actual collisions were executed by this reviewer, per assigned scope. Native tests establish mathematical behavior only. In particular they do not establish rendered visual fidelity, actual callback frequency/order in all movement modes, controller input behavior, or live selection during a moving gait. No critical defect identified in the intended fixed-rate flat-ground start/stop/turn/reverse path from source alone; main agent must independently inspect its clips and UE test results.

## Follow-up disposition — both P2 findings addressed

Reviewed the scoped revised code and new regressions after main agent integration:

- UpdatePose now uses the full supplied delta. GaitCycle records LiftSide and LandSide independently from the next active Side; UpdatePose uses the recorded side for its lift/landing events. This correctly handles crossing touchdown and settle within one .25 s update without assigning contact to the next foot. The eight-rig regression advances cruise with periodic .25 s hitches and asserts planted-foot error below 2 cm. Original 100 ms time truncation finding is closed for the tested hitch range.
- Character passes IsMovingOnGround into UpdatePose. Airborne frames reset gait/initialization, disable walking/recovery/contact events, skip ground projection and support IK, and landing initializes anchors again. The eight-rig regression exercises descending airborne updates, checks support release/no foot-contact event, then checks landing initialization. Original unsupported world-anchor finding is closed.
- Independently inspected `/home/hiepcao/pacific rim/PACI1/Saved/Verification/heavy-final-tests.log`: four Success completions at lines 1080, 1138, 1175 and 1189 for RuntimeProgression, ImportedRigsAndSelection, MatchLifecycle, TargetLifecycleAndCover; no Error entries in the filtered output. Rig telemetry reports planted error rounded 0.00 cm for all eight models; peak 60 Hz foot displacement ranges 8.98–10.68 cm/frame, below the 12 cm assertion. These are existing log results, not an engine run by this reviewer.

No outstanding blocking findings from this review. Rendered fidelity, genuine falling collisions/landing, and live moving model selection remain outside the independently observed evidence; main agent is capturing final clips. Very large stalls beyond the .25 s regression range are not certified by this disposition.

## Final focused follow-up — 05:23 UTC integration

Reviewed only the requested signed YawRate touchdown prediction, arm aim rotation, aim regression, timer completion section, and refreshed test completion lines. No introduced blocking defect found. Signed yaw prediction rotates the model-space home around the component's vertical axis and composes touchdown sole rotation consistently; planted anchors/rotations remain untouched until the swing lands. Early-swing position replanning retains the prior freeze-before-contact behavior. Arm direction now includes filtered upper-body yaw in component space, with both forearms checked against the expected 20-degree aim direction. Timer completion consumes State/Directory before clearing the executing timer, copies the handle to a local, and thereafter accesses only local Pawn/Controller pointers; this removes the identified captured-state lifetime hazard.

Independently inspected refreshed `Saved/Verification/heavy-final-tests.log`: all four tests Success at lines 1081, 1139, 1176, 1190; line 1196 reports TEST COMPLETE EXIT CODE 0, timestamp 05:23:17 UTC. No Error entries matched. No engine process started by this reviewer. Existing rendered/live-gameplay verification limits still apply.
