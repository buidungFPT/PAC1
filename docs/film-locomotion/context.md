# Pacific Rim 1 locomotion

Request: rebuild motion to resemble Pacific Rim (2013). Default interpretation:
Gipsy Danger style load-bearing movement, coordinated rigid limbs and inertia;
not a claim of film-exact animation. Existing rigs have no film clips. Prior
reference observations are in docs/coordinated-locomotion/context.md. ILM's
https://www.ilm.com/vfx/pacific-rim/ identifies scale as the central challenge.

Scope: JaegerMotion.h, JaegerVisualComponent.{h,cpp}, motion/rig regression tests.
Preserve input, movement motor, weapons, assets and existing work. No Git here.
Backups: Saved/Verification/FilmLocomotion/*.before.

Plan: add grounded acceleration/braking chassis response with bounded critically
damped inertia; articulate airborne ankle with zero rotation/velocity at contact.
Keep planted sole transforms and leg lengths. Reset inertia on model change,
teleport and falling. No idle oscillator. Existing walk/run/turn/attack retained.

Verification: native regression first fails, then passes; all four native suites;
UE build and PACI1 automation; capture Gipsy walk/run/brake and inspect frames.
Film likeness remains a visual judgement, not established by numerical tests.

Implemented: exact critically damped pitch response to actual longitudinal
acceleration, bounded to a 3 degree target, reset on model/teleport/fall. Ankle
pitch follows the real swing phase and fades continuously through zero velocity
on reversal; no pitch is applied to stance soles. Existing hip/chest/arm coupling
and motor remain intact. This is an incremental procedural reconstruction,
not a replacement with film animation assets or a verified exact film match.

Verification:
- Native regression initially failed to compile for missing new motion helpers
  (red.log); all four native suites then passed (build.log).
- UE direct bundled-dotnet build passed, including final reversal refinement
  (ue-build-final.log). Normal build wrapper cannot chmod the read-only engine.
- Full automation before final reversal refinement: 6/7 success (tests-local.log).
  ImportedRigsAndSelection passes all 8 models, including airborne articulation,
  stance orientation, acceleration response, settled rest and prior rig contracts.
  GipsyFXAndKaijuAssets fails at CharacterVisualTests.cpp:30: expected 3 FX
  material slots but found 0. No material/asset code changed in this task; a
  baseline rerun has not been performed, so pre-existing status is unconfirmed.
- Final motion-only rerun: 2/2 success in tests-motion-final.log. Process exit 1
  is the engine's forced TestExit after queue completion; both Result fields
  explicitly report Success.
- Render capture blocked: SDL reports no available video device, including with
  xvfb-run and explicit x11. No video or visual film comparison produced.

Runtime workarounds (launch only, no project config edits): -useeventloop=false
avoids curl wakeup assertion; -ddc=NoZenLocalFallback
-LocalDataCachePath=/tmp/paci1-film-ddc avoids writes to read-only engine/user
cache. Logs/backups all under Saved/Verification/FilmLocomotion/.

Remaining: view walk/run/brake in an interactive game session and compare it to
a chosen film shot. The full request for identical film movement is not yet
visually established. No commit/push or asset/HUD/weapon edits.
