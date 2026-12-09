# Heavy locomotion correction plan

User has requested implementation of the previously specified film-style weighted locomotion. Scope is locomotion, physics and verification, not HUD/Kaiju/assets. Implement inline with one independent physics worker; no approval gates inferred beyond user scope.

- [x] Physics: explicit mass, force, traction, actuator ramp, momentum and yaw inertia in a movement component; regression tests for force/mass/stop/reverse/frame rate. Agent owns physics/character only.
- [x] Gait: replace velocity-driven phase/anchor teleports with alternating support-transfer/swing/plant/settle, rig reach based landing, upright grounded rest, stable knee pole and ankle orientation, smoothed arm aim. Main owns visual only.
- [x] Integrate: build UE, run native and PACI1 automation; fix regressions in touched scope.
- [x] Visual: record front/side/shoulder start/walk/stop/turn clips, inspect actual foot contacts and rigid geometry across eight models; report what remains unlike film. No claim of exact film fidelity from code alone.

References: docs/jaeger-2013/design.md and context.md; docs/heavy-locomotion/context.md for ownership and calibration. Native tests under Tests; runtime rig tests Source/PACI1/Tests/JaegerTests.cpp; visual harness JaegerVisualAudit.cpp. Keep original art and rig, do not distort hard surface meshes or scale world globally.
