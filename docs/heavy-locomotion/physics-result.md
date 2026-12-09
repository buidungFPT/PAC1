# Heavy dynamics result

Implemented exclusively in Source/PACI1/JaegerDynamics.h, JaegerMovementComponent.h/.cpp, PacificCharacter.h/.cpp, Tests/jaeger_dynamics_test.cpp, Scripts/build.sh. No visual, Kaiju, HUD, input binding, assets or scene edits. No engine/build/editor launched by worker.

## Interface / integration

APacificCharacter now constructs UJaegerMovementComponent as its default CharacterMovement subobject using FObjectInitializer. ConfigureModel(int32) sets the engineering profile on initial selection and successful cycle/select. Profiles preserve linear and angular momentum on selection (therefore velocity can temporarily exceed the new motor speed). Character submits SetFacingTarget(float world yaw) and calls the main-owned visual API SetMoveIntent(FVector world normalized intent) before UpdatePose. Movement CalcVelocity integrates physical drive and brakes only on ground; standard PhysWalking floor, collision sweep/slide/step remain authoritative. Falling and root motion use superclass. Existing external/collision velocity is imported each integration call, never overwritten from a hidden cached speed or globally clamped. PhysicsRotation integrates yaw torque and moves the updated component using a swept rotation. Capsule is axisymmetric.

## Calibration

Physical/presentation scale 540/8000; physical m/s converted to world cm/s by 6.75. This is explicit engineering/art direction, not official film specifications. All profiles drive force10MN, brake force18MN, traction coefficient0.7, gravity9.81m/s², actuator time constant0.65s. Force is capped by mu*m*g. Default2.4million kg gives full-drive acceleration4.167m/s², world28.125cm/s². Actuators rise exponentially; no instantaneous drive force on input transition. Brakes oppose momentum; reverse input must remove momentum before travel reverses. Integrate with <=1/120s substeps. Motor governor bounds the motor-induced candidate velocity magnitude including lateral drive. Allowed magnitude is max(existing speed, governed speed), so external overspeed is preserved, while motor force cannot add speed to it. Static brake force cancels residual actuator force at rest; releasing input produces exactly stationary rest rather than crawl. Nonfinite/nonpositive dt is ignored.

Model index: mass million kg / max world cm/s
Final tuning requested by main after rendered review: maxSpeed=100*sqrt(2400000/massKg). 0 Gipsy:2.4/100; 1 Striker:2.1/106.90; 2 Cherno:2.9/90.97; 3 Crimson:2.2/104.45; 4 Coyote:2.6/96.08; 5 Tacit:2.3/102.15; 6 Romeo:2.7/94.28; 7 Horizon:2.8/92.58. Each reaches95% cruising speed in3–5s under full drive (native assertion). Profile values in ModelProfile(int).

Yaw inertia=m*(10m)^2; torque cap144MN m, angular speed target cap0.45rad/s (~25.8deg/s). Error targets a damped angular velocity, torque/inertia controls acceleration. Equal torque gives heavier model less yaw acceleration. Angular momentum persists across selection.

## Verification

RED: compiling native regression failed because new dynamics header absent. First implementation then failed cruise-speed assertion due substep overshoot; corrected motor governor force allowance rather than clamping velocity. GREEN: c++ -std=c++17 -Wall -Wextra -Werror -pedantic Tests/jaeger_dynamics_test.cpp; executable passes. Meaningful assertions: equal force/heavier lower acceleration (formula and integrated), traction limit, p=mv, I=mr², anticipation ramp, cruise speed,3–5s acceleration all8 profiles, braking to rest, reversal continuity, coarse/fine timestep agreement, yaw initiation, external impulse preserved above governor speed. bash -n Scripts/build.sh passes. Build script includes native dynamics regression before UE build.

UE compilation, PACI1 automation and rendered behavior are for parent integration and remain unverified by worker. Collision/falling preserved by code path, not yet runtime confirmed. Physical constants are tunings, and actual film-like gait depends on parent visual implementation and rendered review. Profile swaps conserve momentum rather than speed by explicit request in shared context.

## Follow-up review

Touched only JaegerDynamics.h, Tests/jaeger_dynamics_test.cpp and this report on follow-up. Confirmed missing exact model speed table in first implementation (replacement had missed), then superseded by main-requested slower100*sqrt mass tuning after rendered inspection. New regression first failed residual-actuator rest: fixed static brake cancellation. Added exact no-input rest, lateral cruise governor, invalid negative/NaN dt regressions; all pass with strict native compiler flags. Existing equal-force, reversal, all-model3–5s, impulse and subdivision checks continue passing.

Character tick currently calls visual UpdatePose in actor Tick, and CharacterMovement typically ticks after its owning actor via prerequisite. Therefore an ankle solved in actor tick can be transported again by subsequent capsule movement/rotation in the same frame. Recommendation to main: update pose from a post-movement tick/callback; avoid simply reversing whole actor prerequisite because actor tick also feeds movement input/facing. No visual/tick-order edits made by worker.
