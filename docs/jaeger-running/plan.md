# Jaeger running implementation plan

Goal: preserve user-accepted walking, add actual running with coupled mechanical posture and mass-aware acceleration/braking. Engine UE5.4.4 current architecture; no War Robots gait imitation.

- [x] Native RED/GREEN for sprint touch ownership/reset and motor acceleration/run-to-walk braking (separate scoped agents).
- [x] Root wire Character SetRunning state and update run pose from actual speed; all8 regression for high-speed contact/rig lengths, posture/arms and transition settling, observe RED then GREEN.
- [x] Integrate controls/dynamics, native/build and all6 UE suites; preserve attack behavior, walk and planted soles.
- [ ] Render separate28s walk/accelerate/run/turn/brake clips all8; inspect continuous frame sequences and independently review scope. Save verification/limits and launch controls.

Decisions: Shift hold PC, touch toggle. Run pose keyed actual speed, not button-only animation. Reuse IK/contact constraints for coherent whole body; running has distinct timing, forward lean, arm coil/counterbalance/foot clearance. Preserve slow-walk style and parameter values below walk ceiling. No asset/Kaiju/game mode changes, no commit/push.
