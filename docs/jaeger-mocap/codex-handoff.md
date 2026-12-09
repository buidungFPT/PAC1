# Handoff for Codex: in-game screenshots of the 6 mechas

## Goal
Capture in-game screenshots (real window, real GPU) of each of the 6 mechas in 7 states: idle, walk, fire (ATLAS and TITAN only), melee, hitchest, hithead, death. Check every image, then report back to the user.

## Current state (2026-12-09)
- The game has 6 CC0 mechas: Atlas09, Aether02, Seraph03, Ronin04, Scorpio05, Titan06 (`/Game/Mechs/<Id>`). Vanguard has been dropped, and all old Pacific Rim assets have been deleted.
- `Scripts/build.sh` passes. Editor automation `PACI1.` is 15/15 Success (last run before the audit change below).
- Overall context: `docs/jaeger-mocap/context.md`, `result-*.md`.

## Fix already made to the screenshot tool (built, exit 0)
- Root cause of the mismatched images: the old tool injected a real left-mouse click (`PC->InputKey(LeftMouseButton)`). The game has `bEnableTouchEvents=true`, so the click became a touch at the real cursor position. If the cursor sat on the HUD ‹ › arrows, `APacificController::TouchBegin` → `CycleJaeger` swapped the mecha.
- `Source/PACI1/Tests/JaegerVisualAudit.cpp` was rewritten. It now drives everything through the API:
  - walking: `SetVerificationDrive`
  - attacking: `SetVerificationTrigger`
  - weapon mode: `SetCombatMode`
  - hits and death: `GetJaegerVisual()->PlayClip(EJaegerClip::HitChest|HitHead|Death)`
- Before every capture the tool checks `GetModelIndex()`. On a mismatch it logs `JAEGER_VISUAL_MISMATCH`, re-selects the mecha and skips that frame.
- `Source/PACI1/PacificCharacter.{h,cpp}` gained `SetVerificationTrigger(bool)`, only under `WITH_DEV_AUTOMATION_TESTS`, following the same pattern as `SetVerificationDrive`.
- Last full run (play3): 28 images captured and 10 mismatches, all within the first ~30 s after the window opened (keys or clicks reaching the window from outside). The tool did not save any wrong-mecha image. ATLAS and part of AETHER were missing as a result. That run's images are gone: the next run (play4) deleted them first and was stopped by the user.

## Next steps
1. Run (no clicking or typing in the game window while it runs; about 2 minutes):
   ```bash
   cd /home/hiepcao/pacific/PACI1
   rm -f Saved/Verification/Mechs/*.png
   flock Saved/ue-tool.lock Scripts/play.sh -ExecCmds="JaegerVisualAudit" -nosound > /tmp/play.log 2>&1
   grep -E "JAEGER_VISUAL_(AUDIT_COMPLETE|MISMATCH|CAPTURE)" /tmp/play.log
   ```
   Pass condition: `AUDIT_COMPLETE models=6 captures=40 mismatches=0`. That is 6×6 states plus 2 fire images for ATLAS and TITAN.
2. If mismatches keep happening with nobody touching the window, harden the tool: under `WITH_DEV_AUTOMATION_TESTS`, make `APacificController` ignore Q/E, the 1–6 keys and HUD-arrow touches while the audit is running (for example via a flag on the character). Do not touch gameplay outside dev builds.
3. Look at every image. Check the HUD name matches the file name, that melee/hit/death show a clear pose, and that death lies on the floor. Combine them into a contact sheet (PIL) to review faster.
4. If the captures land at the wrong moment (pose not visible yet), adjust the `Wait` values in `StepsFor()` in `JaegerVisualAudit.cpp`.
5. After any C++ change: run `flock Saved/ue-tool.lock Scripts/build.sh`, then re-run the editor automation:
   `UnrealEditor-Cmd "$PWD/PACI1.uproject" -ExecCmds="Automation RunTests PACI1.; Quit" -TestExit="Automation Test Queue Empty" -unattended -nullrhi -nosplash -nop4 -stdout`
   It must still be 15/15 Success.

## Notes
- No git, no commits.
- Wrap every build or editor run in `flock Saved/ue-tool.lock`.
- The camera always looks from behind, so the TITAN chest (orange) is not visible.
- Known: Ronin has 2 melee clips, Titan has 1. Scorpio's tail goes through the floor when it dies.
- Report to the user in Vietnamese with absolute paths: the image folder `/home/hiepcao/pacific/PACI1/Saved/Verification/Mechs/`, the contact sheets, and any step that is still unverified.
