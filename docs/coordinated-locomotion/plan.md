# Coordinated locomotion implementation plan

Goal: fix disconnected upper/lower body in current imported Jaegers using the user film reference and contact-driven full-body coordination. Execute inline, preserve weapon work, no commit/push.

- [x] Inspect film movement sequence and trace source pose hierarchy; preserve baseline source.
- [x] Add all8 integration regression for opposite hip/chest coordination and carried arm/body rotation; watch RED. Replace previous zero-roll assertion with a bounded mechanical bank requirement reflecting corrected design.
- [x] Implement foot-derived chassis pose, bounded turns and body-relative arms, solve reachable legs after hip rotation. Keep anchored soles and attack overrides. Run native/build/5 automation and fix regressions.
- [ ] Capture8 models with fresh output, inspect walking/stopping/reverse/turn and run independent scoped review. Save evidence/limits and update current movement docs.

Scope: Source/PACI1/JaegerVisualComponent.{h,cpp}, Source/PACI1/Tests/JaegerTests.cpp; docs/coordinated-locomotion and relevant existing current behavior notes. No model/Kaiju/controller/physics changes.

User accepted slow walking and moved task to running. Final walking regression PASS5/5 before external upright extension; rendered Gipsy preview inspected. Remaining all8 render/review integrated into docs/jaeger-running rather than a separate duplicate capture.
