# Rigid mechanical locomotion correction

User explicitly requests implementation: current gait feels limp; robot must move as a rigid machine. Existing Jaeger design remains the scope. Execute inline; no commit/push, no Kaiju/HUD/controller/assets edits. No Git repository. Preserve force/mass movement and collision handling.

Diagnosis: pelvis alternates lateral offset10cm plus body roll, acceleration lean; long0.6–0.85s swings and forward prediction can overextend stance, then reach solver sinks pelvis. Arms are rebuilt toward generic human vectors each frame rather than retained mechanical rest/servo targets. World sole contact alone does not establish a rigid gait.

Design decisions: upright torso with zero gait roll/acceleration lean; lateral load transfer <=2cm, fixed shallow working stance with brief touchdown compression; shorter low-clearance servo steps with explicit transfer/contact dwell and rig-reachable landing; retain imported arm rest pose with small bounded shoulder counterbalance and rate-limited actuator transitions into aiming. No periodic hip sway or loose hand follow-through. Keep mass/traction/braking mechanics. Numerical thresholds are tuning choices, not film measurements.

- [x] Record baseline; add regression for torso roll, lateral pelvis, bounded squat, rigid leg lengths/contacts, shoulder actuator speed and stationary settling; reproduce RED.
- [x] Implement rigid torso/arms and shorter reachable gait; run native maths/build and all8 rig automation; fix contact/turn/hitch regressions without loosening checks.
- [ ] Capture actual start/walk/stop/strafe/reverse/turn on all8 using existing engine harness; preserve old captures and inspect new frame sequences/video. Add focused steady marching/rate checks if needed.
- [ ] Independent scoped review; fix important findings; update verification, current launch instructions and handoff. No movie-identical claim or Android claim.

Files: Source/PACI1/JaegerVisualComponent.{h,cpp}, JaegerMotion.h if math helpers needed; Source/PACI1/Tests/JaegerTests.cpp; existing capture harness/script only to support separate output folder; docs/rigid-locomotion. Tests: Scripts/build.sh; PACI1. automation NullRHI; rendered HeavyLocomotionAudit with captured frames under Saved/Verification/RigidLocomotion.
