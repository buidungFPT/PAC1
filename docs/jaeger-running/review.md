# Independent running review

Reviewed first integrated implementation against `Saved/Verification/JaegerRunning/*.before`, read-only except this report. Shared-workspace fixes started by root after review are not yet included in this verdict.

## Findings

- **P3, capture provenance:** `Scripts/capture_heavy_locomotion.py:32` reuses captures based solely on frame count, completion log, and telemetry presence. It does not check `--running` or source revision. A completed running capture reused with the same output directory and `--resume` without `--running` passes the walking minimum-speed check and is relabeled `walking audit` at line74. This can produce misleading verification artifacts. Record and validate mode/revision in completion metadata before reusing. Distinct output directories mitigate the current workflow; no gameplay impact.
- **P2, missing meaningful run coverage (verification gap, not confirmed runtime defect):** `Source/PACI1/Tests/JaegerTests.cpp:284` supplies only straight forward velocity at60Hz, and line294 always supplies `bFiring=false`. Assertions at321–325 cover lean, clearance, contact, rigid lengths, and frame displacement, but would pass with absent arm coil/pumping, broken running attack, wrong steering/input integration, or arms/run pose that fail to settle after stopping. Existing arm/attack checks earlier in the file exercise walking. Add actual Character/movement steering integration, running-turn contact/rig measurements, elbow bend and alternating arm motion, firing/melee while running, and post-braking pose settling checks. Root has stated it is adding these checks and handling forward steering/arm direction; final review should assess those changes.

No independently reproduced gameplay blocker found in the first integration. Do not infer all turn/reversal/attack behavior is proven from the existing straight-run test.

## Review observations

- Touch run owns its finger, cannot double-toggle while held, permits independent move/aim/fire, resets on movement-finger release and full control flush. Both Shift keys feed the same request. Character gates the motor request on nonzero drive.
- Running motor keeps traction limiting and actuator ramp, raises speed2.2x and drive2.4x, and opts into finite overspeed braking on run release. Ordinary walking retains previous external-impulse behavior. Profile changes retain momentum and run request.
- Run pose is keyed to actual horizontal speed above1.05x model walking speed and smoothed; full blend at1.8x. Foot anchors remain in world space, pelvis yaw precedes leg solve, hip/chest/arm movement uses actual foot span. No second uncoupled stride clock added. Grounded power-running has no flight phase, as documented.
- Support-height extension versus baseline is the separately preserved upright-stance work identified in handoff, not treated as an unsolicited running regression.
- Capture harness injects intent and bypasses real keyboard/touch input. Its35° turn is useful visual evidence but insufficient by itself for arbitrary steering or reversal guarantees.

## Checks actually performed

- Read handoff/plan and scoped relevant source/diffs, including control, dynamics, Character, visual, HUD, native tests, run rig regression, audit and capture script.
- Executed existing `Saved/Verification/control_test`: PASS multitouch behavior checks.
- Executed existing `Saved/Verification/jaeger_dynamics_test`: PASS force/mass, traction, ramp, stop/reverse, turn and subdivision.
- Inspected `/tmp/paci1-run-first-tests.log`: all five PACI1 automation tests explicitly report Success.
- Ran an in-memory Python specialization of model0 one-dimensional run reversal plus source yaw solver to investigate potential backwards-run risk; that simple180° reversal did **not** reproduce a >walk-speed backwards-facing state. This is diagnostic math, not an engine test.

## Limits / final follow-up

No engine launches, rebuilds, source edits or child agents. Native executables above were existing build products; root owns fresh build provenance. Render inspection/all8 capture is root's concurrent work and was not independently assessed here. Collision terrain, actual touch device, performance and film-exact motion remain unverified. Re-review root's final steering/pose/tests changes before relying on this initial review for completion.

## Final follow-up review (updated integration)

**No remaining meaningful blocker found in reviewed source.** Both original review findings are addressed to the scope described below.

- **P3 provenance resolved:** capture script now includes running mode and loaded gameplay module mtime/size in per-model `capture-settings.json`, and only resumes when that metadata matches. Run captures can no longer silently be relabeled walking captures through the reported reuse path. This is practical local binary identity, not a cryptographic source/content guarantee; no stronger claim needed.
- **P2 coverage substantially resolved:** all8 rig exercises now turn while running, trigger attacks during travel, assert elbow coil plus arm sweep, and measure settled arm drift/RunWeight after braking. Existing contact/segment/foot-delta assertions span those added phases. New `PACI1.Jaegers.RunningSteering` directly executes Character Tick and checks preserved walking input, actor-forward run command, reversal braking, fast coast safety, stopped pivot gating and restored walking direction.
- Reviewed Character's new run input mapping: desired world direction still determines facing target, motor thrust follows actor-forward while running/high-speed coasting, and alignment below .2 suppresses drive to brake during a sharp pivot. Default walking below the speed threshold retains camera-relative input. No new reset/model/state divergence found.
- Reviewed lowered lower-arm target `(.97, ±.08, .2)`. Actual elbow geometry is now asserted; measured bend is about90–92degrees, and measured arm sweep about23–41degrees across all8.
- Independently inspected `/tmp/paci1-run-final-tests.log`: **all six named PACI1 suites explicitly report Success**, including ImportedRigsAndSelection and RunningSteering. Final run rig metrics report11degree lean,25/32cm lift, planted and segment error zero at printed precision, worst per-frame foot displacement17.05cm, zero printed settled-arm drift.

Final evidence limits: steering regression validates Character's motor command and uses injected velocity; it is not a full multi-second world-physics reversal simulation. Running attack checks cover melee impact signals/Gipsy fire blend; Coyote's ranged branch has no new positive attack assertion, so do not claim new all8 run damage/hit integration coverage from that assertion alone. Existing combat suites remain passing. Runtime visual capture/telemetry, actual OS keyboard/touch, uneven terrain and device performance remain root's verification responsibility. No new source changes, builds or engine launches performed by reviewer in follow-up.
