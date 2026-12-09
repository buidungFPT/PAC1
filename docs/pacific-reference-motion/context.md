# Pacific Rim 1 reference correction (supersedes old aesthetic acceptance)
User rejects current run/turn as duck-like, explicitly NO War Robots reference.
Task implement reference-informed run AND step-turn, not parameter-only tweaks.
Workspace /home/hiepcao/pacific/PACI1 no git, shared FS preserve unrelated weapon work.
Research read by root: https://www.ilm.com/vfx/pacific-rim/ (scale, believable machine/human balance); https://www.awn.com/vfxworld/pacific-rim-and-vfx-robot-porn (Hal Hickel: smooth powerful but mechanical, no mocap, deliberate mechanical limitations); https://www.firstshowing.net/2013/interview-ilm-animator-hal-hickel-on-pacific-rim-vfx/ (hand animation, working connected parts); ILM official breakdown https://www.youtube.com/watch?v=zwU7io8Q7xo found but NOT watched/downloaded, do NOT claim shot measurements. Source principles do NOT supply timing constants or downloadable film animation.
Actual source findings: SolveLeg deliberately preserves imported lateral knee pole; reference A/T-pose pole is not locomotion direction. Movement PhysicsRotation continuously rotates capsule independent of sole loading; visual only reacts after yaw. Planner angle threshold12deg makes frequent small corrective steps. Gait always one foot stationary, stops between flights; new run heel recovery alone did not solve language.
Scope preserve assets/weapons/aim/Kaiju/HUD. Current run24cm heel recovery42cm lift17deg lean tested, but user rejects visual; thresholds are diagnostics not proof of user acceptance.
Ownership: pose_rebuild edits ONLY JaegerVisualComponent.cpp/.h, JaegerMotion.h, Tests/jaeger_motion_test.cpp, ImportedRigs section JaegerTests.cpp. Root edits MovementComponent.cpp/.h, PacificCharacter.cpp if needed, native dynamics tests and RunningSteering test. Do not overwrite shared test wholefile. Review agent read-only.
Implementation interface AGREED BEFORE parallel work: visual public SetFacingIntent(float WorldYaw) stores desired world yaw; public float GetTurnDriveScale() const returns0..1 based actual contact phase/support (0 load-prep/bothplanted? allow tiny anticipation otherwise); root PhysicsRotation calls SetFacingIntent eachtick BEFORE gate, uses scale to meter yaw solver timestep or rate; avoid deadlock because visual must schedule steps from desired heading even zero actual yaw. Model/teleport/fall reset intent/gate coherently. Existing test synthetic AddActorWorldRotation bypass gate intentionally should stay reachable.
Pose request: replace lateral imported knee pole for locomotion with actor-forward sagittal pole blended from rest at nonzeroGaitWeight, retain rest pose/segments. Turn explicit anticipation->support load->outside foot opens toward target->body follows during airborne->inside foot catches. Per-step turn budget e.g25deg ART DIRECTION NOT SOURCE MEASUREMENTS; pelvis/torso counterbalance smoothly, avoid repeated tiny marching and crossing. Forward intent should not march when blocked; yaw intent does schedule a turn. Run clear forward knee drive, narrow tracking relative to pelvis, controlled torso/arms with contact, not wide flat-foot shuffle. Do not increase arbitrary knee metric just for green. Root re-evaluate old upright aesthetic after actual silhouette.
Acceptance: actual solvedbone previews straight run and stationary90/180deg turn, model legs bend in forward sagittal plane, anchored stance/rigidity no teleport, turn finishes/rest no endless shuffle; no blockedforward marching; restoreweapon priority; native regression then UE build/tests. Need export turn snapshots CSV along existing RunPosePreview output to Saved/Verification/LocomotionRebuild/turn-pose.csv, same schema plus yaw if useful. New report docs/pacific-reference-motion/pose-result.md. No subagents spawned by children.
Verification root direct UBT same args as docs/locomotion-rebuild/context.md, runtime -NullRHI -useeventloop=false -RunPosePreview. Graphics currently SDL unavailable; skeleton is diagnostic NOT renderedfilm comparison. Last prior suite8/9 (only Crimson old straightknee assertion); prior real-run foot jump13.9..17.6<20 plant0 rigid0.

## Final integration result
- Root PhysicsRotation announces desired heading before querying contact gate;
  actual yaw solver advances only with prepared support.
- SupportedTurningProfile fades low-speed step leverage to original travelling
  profile; motor and preview use the identical helper.
- New support acceptance permits moderate compression <30deg at the same
  .25..75 window in BOTH directions. Old <12 straight-leg aesthetic replaced
  intentionally; no change to anchor2cm, crouch18cm, rigidity.01, foot-speed bounds.
- Actual run knee-plane regression now checks solved sagittal pole, all8 pass.
- Native FIVE suites PASS, including new supported-turn regression red/green.
- Final build-reference-acceptance.log exits0. Earlier supported build compiled
  and linked but UBT mutex disposal crashed; retry without WaitMutex completed.
- tests-reference-acceptance.log: all9 Unreal automation suites SUCCESS;
  stationary90 turn3.43..3.53sec, total180 turn12contacts, plant0, rigid0,
  turn foot delta1.88..2.93cm/frame. Real motor regression and1deg steering pass.
- Solvedbone preview outputs: Saved/Verification/LocomotionRebuild/run-pose.gif,
  turn-pose.gif, their PNGs and CSVs; scripts preview_run.py/preview_turn.py.
  Root inspected the side/front/top diagnostic poses. GPU mesh/video appearance
  remains unverified because renderer SDL launch unavailable; do not claim
  frame-matched film motion or original ILM animation imported.
- Reviewed new code: both gate initialization/small-steer P2 fixed; report review.md.
- README motion description updated; no commits/pushes.
