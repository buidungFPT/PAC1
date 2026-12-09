# Scoped visible-switch source review

Read-only review of current UpdateWeaponPlaceholders, weapon phase handling and arm-ready targets in UpdatePose, EmitWeaponTransform, and PacificEffects WeaponTransform/Tick branch. No repeated render attempts, source edits or runtime verification in this review.

## Finding

**P2 — Attach Coyote's ranged transformation effect to its cannon, not its arm.** `Source/PACI1/JaegerVisualComponent.cpp:639` selects `upperarm_l/r` for both Cherno and Coyote ranged FX. Coyote's effect position comes from `bip_cannon_l_end_065` / `bip_cannon_r_end_066` through GetMuzzleLocation, while its cannon pivots aim independently of its arm servo. WeaponTransform attaches with KeepWorldTransform (`Source/PACI1/PacificEffects.cpp:120`), preserving only the initial offset. During the following half-second the upper arm retracts toward idle or shifts toward melee guard, moving the effect away from the cannon it should decorate. Attach Coyote ranged effects to its actual cannon end/pivot bones and derive direction from the cannon axis. This is a source-derived finding; actual drift could not be rendered in the restricted environment.

## Other reviewed checks

- No slot collision found: existing blade detail ranges, chest120–131, muzzle180+, gauntlet200+, Cherno220+, sheath240–249 and thermal250–251 remain distinct within each model. Models rebuild/destroy their own placeholder array on selection.
- Blade body/tip retain full shape and slide; tip now ends at the hand when stowed. Four sheath panels leave an opening. Chest doors open before rack extension; no deployment-threshold visibility toggle for the newly continuous geometry.
- Fixed Cherno fist/turbine hardware stays visible in both modes; shutters animate with deployment rather than the whole equipment disappearing. Crimson's configurable cannon geometry stays hidden when no valid mount is available; third-arm rig remains intact.
- Effects use short-lived, collision-free attached components and return before projectile/damage handling. Switching does not invoke a shot/explosion path in the reviewed functions. Retraction/deployment/ready edges have explicit effect calls; continuously held selected mode does not emit every frame.
- Ready guard target changes smoothly through deployment and servo interpolation; weapon changes remain separate from the reviewed locomotion calculations.

Actual visual appearance, occlusion and motion continuity remain unverified because real displayed/offscreen rendering could not initialize; see visible-render-result.md. No additional actionable correctness issue found within this assigned source scope.

## Parent resolution
Coyote ranged FX now uses `bip_cannon_l_end_065` / `bip_cannon_r_end_066`, with forward direction derived from tip-minus-pivot. Regression asserts both actual endpoint sockets are used. Build exit0 `/tmp/paci1-visible-reviewed-final-ubt.log`; all three focused automation tests Success with queue complete `/tmp/paci1-visible-reviewed-final-tests.log`. No rendered confirmation claimed.
