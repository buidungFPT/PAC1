# Weapon-aware animation
Goal: stop every imported Jaeger firing from its hands; match attack pose and damage to supported rig.
No Git metadata exists in this workspace. No commit/push authorized.
Implemented: JaegerAttack.h pure cycle, Gipsy hand plasma / Coyote shoulder muzzle / other models melee. Visual component advances cycle and exposes one impact frame; character sweeps animated shoulder-hand segment (blade allowance65cm, radius45), 48 damage, no tracer/gun sound. Crimson third arm joins pose. HUD FIRE/MELEE. Native regression integrated into build.sh; README updated.
Files: Source/PACI1/{JaegerAttack.h,JaegerVisualComponent.*,PacificCharacter.*,PacificHUD.cpp,Tests/JaegerTests.cpp}, Tests/jaeger_attack_test.cpp, Scripts/build.sh.
Tests: all four build-script native suites pass. Normal UE wrapper blocked chmod engine read-only. Direct bundled dotnet with copied non-secret XML cache /tmp/paci1-weapon-xml.bin, -XmlConfigCache=..., -Log=/tmp/paci1-weapon-ubt-detail.log -NoHotReloadFromIDE bypasses engine setup writes. Build log /tmp/paci1-weapon-ubt.log. Runtime/visual verification pending.
Limitations: supported loadouts are gameplay choices, not exhaustive film weapon reconstruction. No new assets/import; Coyote cannon endpoints verified in generated metadata.

Final verification: Unreal compile/link PASS (direct UBT, exit0). All5 PACI1 automation tests PASS, queue exit marker confirmed (Linux forced TestExit status1). Logs /tmp/paci1-weapon-automation.log and /tmp/paci1-weapon-ubt.log. Diff of visual/character reviewed against pre-edit backups. In-game rendered animation and collision playtest not visually verified; automation used nullrhi.
