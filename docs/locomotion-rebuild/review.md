# Current independent locomotion review

Reviewed latest JaegerMotion/Visual and scoped tests, current Character integration, and Before backup weapon branch. Read-only source review; no UE launch or source edits. Strict native motion suite independently compiled with -std=c++17 -Wall -Wextra -Werror -pedantic and PASS.

## P2 — Crimson third-arm attack behavior (resolved)

Source/PACI1/JaegerVisualComponent.cpp:431 now sets bActiveArm = Side == Attack.Side. Saved/Verification/LocomotionRebuild/Before/JaegerVisualComponent.cpp:419 also enabled (ModelIndex == 3 && Side == 2). Since Attack.Side is the primary left/right side, the third arm now remains in its folded guard through attacks rather than extending as before. Root restored the original third-arm predicate; current source inspection confirms its presence. Weapon behavior from other existing tasks is preserved. This is independent of locomotion shape and may escape existing attack-event tests because impacts still fire.

## Current motion assessment

SampleRunStride adds an early smooth heel-recovery offset, signed sole pitch, additional clearance and contact-phase shoulder/coil/drive samples. Recovery returns to zero smoothly at midflight; positional/pitch/shoulder samples reach zero at contact endpoints. Alternating MovingSide changes shoulder sign only when its envelope is zero, so there is no intrinsic arm target discontinuity between feet. Shoulder/elbow servos additionally bound actual movement. At full run, repeated steps of the same foot intentionally pulse the same shoulder direction rather than assuming forced left/right alternation. Existing attack branch takes priority over locomotion offsets.

The shoulder helper's peak38 degrees is a target, not verified visible sweep: the .2-.46s flight and 140deg/s servo limit can prevent reaching that peak. Native shape checks alone establish neither visible heel retraction nor arm silhouette; updated UE RunHeelRecovery/RunSwingKneeBend/RunArmSpan assertions evaluate actual solved geometry and must pass before claiming those results. No film resemblance or visual capture established.

FlightTravel remains monotone and endpoint-smooth. Both ankle ceilings remain active across lift/landing; the prior support-height-removal snap is structurally fixed. Contact-midpoint fore/aft tracking is again the current simple balance method. Its direct X assignment follows foot targets, so landing/release continuity depends on the supplied endpoints and actual IK reach. New heel recovery/clearance can increase foot speed and knee compression; unchanged UE foot-jump/plant/rigidity/crouch limits remain the runtime guard. The loaded support-knee <12 threshold now intentionally samples the central flight interval rather than forbidding compression at contact transitions; this is a changed new-gait contract, not proof that the old full-flight criterion passes.

## Resolved obsolete findings

- Hitch post-contact support decay: fixed with precise flight boundary and analytic decay for remaining time, verified by coarse/fine native regression. A documented one-second exceptional-hitch cap remains.
- Envelope disjoint-disk loading deadlock and stale side-readiness findings: resolved by complete removal of ReachEnvelope/BalanceSupport/readiness architecture, not by a circle-math patch. Neither applies to the current source.
- MoveIntent path is removed; actual velocity/contact geometry controls locomotion.

## Validation limits

Root is running final UE build/tests. This review does not claim overall runtime acceptance. Native drive suite passed at the earlier drive review and has not been changed in this scoped silhouette followup. UE pose/heading/collision integration, real renderer appearance and final numeric physical constraints remain subject to root results.

## Final scoped confirmation

Confirmed bActiveArm again includes Crimson model3/side2. Confirmed flight-duration minimum blends .20s walk to .34s run, retaining slower heavy-run flight while the added recovery/clearance shapes settle. Scoped UE test velocity now follows actor forward/right vectors where required, removing accumulated owner yaw as a source of unintended sideways synthetic travel across models. Root reports numeric thresholds unchanged after the explicit central-flight knee-contract decision. No remaining confirmed source finding from this review; final UE runtime is still pending, so this is not an overall test-pass claim.
