# Jaeger vs Knifehead — implementation and handoff

Goal: playable single-player duel approved in chat, based on K03 in the supplied Word research. UE 5.4.4 / existing PACI1 C++ module. No commits, external services, third-party assets or changes to first-person classes.

Decisions: separate native game mode/pawn/controller/HUD and a new arena map. Procedural primitive models are placeholders, not finished likenesses. Third-person camera, keyboard/mouse plus HUD touch controls. Knifehead approaches and telegraphs a forward head strike. Health, timings, damage and arena size are original prototype balancing, not film facts. No plasma, fake-death mechanic, resurrection or other unsupported powers.

## Tasks
- [x] Combat state: pure C++ health/cooldown/match-end rules. Test damage clamping, cooldown, dead actors, terminal match, reset and melee range/facing before implementation, then run g++ tests.
- [x] Duel runtime: native fighter (movement, geometry, animation, hit detection), controller (desktop/touch), game mode (arena/enemy/AI/reset), HUD (health, attack cues, result, controls). Build PACI1Editor with the installed engine.
- [x] Assets and entry point: generate material and map with UE Python; store game mode in this map, preserve concurrent startup settings. Launch the arena and run UE integration automation for spawn/possession, in-range/out-of-range hits, AI, victory/defeat and restart.
- [x] Handoff: inspect visual screenshot when graphics available, review changed files, record actual checks and limitations; provide play controls and exact paths.

## Files and interfaces
Source/PACI1/KaijuDuel/CombatRules.h: FDuelVitals, EDuelResult and CanMeleeHit used by fighter and tests.
Source/PACI1/KaijuDuel/DuelFighter.{h,cpp}: APawn with UFloatingPawnMovement; combat/AI and primitive models.
Source/PACI1/KaijuDuel/DuelGameMode.{h,cpp}: arena, player/enemy references and restart.
Source/PACI1/KaijuDuel/DuelPlayerController.{h,cpp}: keyboard, mouse, touch input.
Source/PACI1/KaijuDuel/DuelHUD.{h,cpp}: canvas UI, hit rectangles shared with controller.
Source/PACI1/Tests/KaijuDuelTests.cpp: UE world integration tests.
Tests/KaijuCombatTests.cpp: independent core behavior tests.
Scripts/create_kaiju_arena.py: UE asset generation source; refuses to replace existing assets.
Content/KaijuPrototype/: generated map/material. Config/DefaultEngine.ini: do not change; concurrent MechArena task owns defaults. New map stores its own game mode.

Review focus: attacks cannot deal damage after match end; cooldowns cannot be bypassed; missed attacks spend cooldown; AI tells must allow retreat; held touches release correctly; reset restores both fighters and removes pending strikes; existing first-person assets remain intact.

## Progress
Initial inspection: directory is not a Git repository. Existing UnrealEditor is open; do not close it or overwrite its maps. Native build available at /home/hiepcao/Applications/Unreal_Engine_5.4.4. User approval covers implementation; continue inline without another planning approval. Source currently template first-person code. No project CI/test suite found.

Decision: during implementation, concurrent changes appeared in Pacific*.cpp and Config defaults (MechArena). Preserve them; no editing shared configs or existing files. Build uses -WaitMutex. Open KaijuArena explicitly to play. Core tests RED (missing CombatRules.h) then GREEN. First UE build exposed UE 5.4 type/include differences; fixed only own files.

## Review handoff
Shared codebase: other concurrent work owns Source/PACI1/Pacific*, MechArenaTests.cpp and all Config files. Do not read/edit those or revert changes. Reviewer scope is read-only Source/PACI1/KaijuDuel/*, Source/PACI1/Tests/KaijuDuelTests.cpp, Tests/KaijuCombatTests.cpp, Scripts/create_kaiju_arena.py and Scripts/play_kaiju_duel.sh. No further agents. Research already reviewed by primary agent: Knifehead K03 is Category III, close bite/tear/head stab; no proven deliberate fake death. Do not reread DOCX. Prototype acceptance is single-player Jaeger movement, punch, telegraphed AI head strike, health, victory/defeat, restart, desktop+touch buttons. No polished model/mobile packaging promised.

Status: native editor build passes; core g++ tests pass; material+map generated; Vulkan game launched successfully with HUD. UE integration harness had double world init then missing GameInstance; now uses InitializeStandalone and is being rerun. Review possible input lifecycle/terminal state, strike distance/facing, collision, restart and startup. Reviewer writes docs/kaiju-prototype/REVIEW.md with severity, specific file/line, evidence and suggested fix; finish with only path+short summary. Primary agent owns integration/verification and documentation; reviewer must not mutate production code.

Completion: editor build PASS; core g++ PASS; UE Automation PACI1.KaijuDuel.MatchLifecycle PASS exit 0; native Vulkan launch and rendered screenshot inspected. Review P1 fixed by ADuelEnemyController; pursuit regression reproduced failure before fix and passed after. Harness now uses standalone GameInstance and advances GFrameCounter for each manual world tick. Added reset-during-windup test. Gamepad/touch/physical desktop input delivery and Android packaging remain unverified, documented in README. No existing source/config modified; all own files live in scoped directories except own test/script additions. No git commit/push. Final image/logs saved under Saved/Verification/KaijuDuel/.
