# Campaign 2013 Implementation Plan

> Execute with superpowers:executing-plans; independent environment and mission rules may be delegated under the user handoff rules. No commit/push.

Goal: implement separate campaign maps and mission progression, with Breach/Anteverse prioritised, against approved `design.md`.
Architecture: isolated campaign GameMode/HUD/controller and combat actors; pure C++ mission state machine; editor Python generates authored scene assets in `/Game/Campaign2013`.
Stack: UE 5.4.4 C++, editor Python, native C++17 tests.

Constraints: preserve prototype/KaijuDuel/Jaeger work; no paid assets or secret access. No Git available in current directory. Never report procedural blockouts as film-quality reconstructions. Film link remains inaccessible; visual matching remains an explicit unverified requirement.

Review focus: invalid/out-of-order events cannot win; retries restore a coherent stage; map transitions retain state; no arena geometry in campaign; readable mission controls work on desktop/touch.

- [x] Mission rules: first write/run native tests for invalid events, failure/retry, checkpoints and Breach biological gate; implement `CampaignRules.h` using enums Stage/Event and State::Apply/Fail/Retry. Run tests.
- [x] Environment: generate nine separate authored maps, with recognisable procedural landmarks, collision, lights, player starts, objective markers and cinematic camera positions. Scripts must preserve maps outside campaign namespace and abort on errors. Python syntax checks, then Unreal importer and saved-map validation.
- [x] Runtime: add campaign-only GameMode, controller, HUD, enemy/interactive actors, health/damage, mission state, direct level selection, save/checkpoint/retry and Breach-to-Anteverse transition. No modifications to robot rig or KaijuDuel. Compile and runtime smoke checks.
- [x] Integrate asset generation with gameplay markers. Add isolated launch/import scripts and cook entries only for successfully generated maps. Test state-machine and existing native tests, build correct project, importer, runtime smoke/screenshots where available.
- [x] Review implementation against design, fix findings, record limitations and run evidence in verification.md. Preserve unresolved art fidelity requirements explicitly.

## Delegation

Read `implementation-context.md` before assigned sources. Environment owns Scripts/campaign_scene.py, Scripts/create_campaign_content.py, Scripts/create_campaign_content.sh, Tests/test_campaign_scene.py. Rules owns Source/PACI1/Campaign/CampaignRules.h and Tests/campaign_rules_test.cpp. Root owns all runtime .h/.cpp, launch/config/integration and final checks. No shared-file edits or nested agents.

## Implementation outcome

Playable blockout implemented and checked; see verification.md. Checkmarks apply to this implementation pass, not film visual acceptance. Exact scene inventory/reference matching, art/cinematic passes, rendered manual playtest and Android remain unresolved.
