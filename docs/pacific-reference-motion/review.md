# Reference-motion review

Read context.md, references.md and pose-result.md first, then scoped current source. No engine launch/source edits. Native motion compiled with strict C++17 warnings and PASS. Root build/runtime pending.

## P2 — uninitialized feet bypass contact preparation (resolved)

JaegerVisualComponent.cpp:124 returns1 when !bFeetInitialized (also when no intent). MovementComponent.cpp:65 submits intent, then line66 consumes that gate and line70 advances physical yaw. First initialization/model selection therefore grants full yaw before feet have initialized/planned support. This is inconsistent with the requested contact-first contract, although usually only one tick. Return0 while initialization is pending; UpdatePose already schedules from heading intent without requiring actual rotation, so no deadlock is needed. Add first-tick/model-reset/teleport integration regression. Teleport UpdatePose clears intent and replants anchors; on the following movement tick resubmission should then permit planning, not immediate capsule rotation.

## P2 — small heading corrections never steer (resolved)

Visual.cpp:328 only forces a heading step when abs(error)>2. At an ordinary translational lift, line342 also ignores errors<=2 and plans Opening=YawRate*Duration. Starting with zero angular velocity and a1degree desired correction gives Opening0 and StepFacingYaw=current; GetTurnDriveScale line128 consequently returns0 from Error*Desired<=0. This repeats for every running step, so even existing airborne translation cannot perform a small requested correction. It is a permanent heading deadband rather than a contact-preparation delay. If intentional, document the2degree steering tolerance; otherwise plan small nonzero intent into ordinary flight and only apply scheduling deadband while stationary. Native helper tests do not exercise this coupling; add running smallsteer regression.

## Other reviewed behavior / limits

Intent submission before gate avoids the main stationary deadlock: actual yaw is not required for heading-error scheduling. Grounded planted/loading phases normally grant0, airborne availability uses smooth progress; planned heading limits further rotation. Alternation explicitly opens the other foot after each intentional turn step. Airborne reverse intent blocks further old-direction capsule rotation via Error*Desired; current foot can finish before a new plan.

Landing updates freeze for heading errors>=2, preserving the opening world anchor while the chassis follows. The condition uses current heading error rather than a per-step turn flag, so arriving within2degrees early in flight re-enables target adaptation; this may be desirable catch-up but is not a strict entire-turn-step landing freeze. A target change/early-arrival runtime regression should establish that no sole jump results.

YawVelocity is frozen when gate=0 because solver timestep is scaled to0. Thus physical angular acceleration limits apply in the scaled support clock; gate opening/closing can discontinuously change effective world angular rate even though heading itself stays continuous. Smooth progress reduces the effect; numerical native turn tests alone do not prove visible whole-body continuity.

Release currently keeps MovementComponent FacingYaw/bHasFacingTarget; Character only changes targets for new input or aim outside65degrees. Thus releasing an interrupted turn completes the stored heading. No explicit cancel-on-release contract is present in context, so this is a behavior clarification rather than a confirmed defect.

No renderer/film likeness claim. Root full actual rig/turn integration and exported pose previews must establish heading convergence, anchor/rigidity/jump constraints, forward knee silhouette and no persistent shuffle.

## Final correction re-review

Both P2 findings resolved in current source: intent plus uninitialized feet now returns0, and any natural flight uses actual heading intent for its opening even within the stationary2degree scheduling deadband. Remaining .5degree gate tolerance is explicit and materially smaller. Movement always submits intent before querying the gate.

SupportedTurningProfile correctly applies maximum stationary yaw-rate multiplier2.2 and torque multiplier4, linearly fading both to base at absolute walking speed; negative speed is handled symmetrically and overspeed clamps to base. It changes only turning profile fields. Movement uses the running profile above walking speed during sprint/coast, otherwise the supported profile; no translation force/velocity limit is changed. No arithmetic defect found for supplied positive-speed profiles. Constants are project art direction, not film measurements.

Torso lead is clamped12degrees, fades with RunWeight, and is suppressed while firing or nontrivial relative yaw aim is present. Existing constant-rate chassis interpolation bounds its visible transition. Root's revised performance criteria (90degrees<5seconds and <=18contacts for cumulative180) directly guard the previously observed excessive small-step shuffle. Their success remains unverified until final runtime completes.

The new30degree compression criterion samples the same central-flight phase in both travel directions; this explicitly replaces the old12degree aesthetic contract and is not evidence of meeting that old requirement. Root states physical stance/rigidity/jump constraints remain unchanged. No remaining confirmed source finding from this scoped re-review. Per instruction, no rebuild/UE run performed for this final review.
