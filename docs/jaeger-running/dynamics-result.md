# Running motor result

Implemented only JaegerDynamics.h, JaegerMovementComponent.h/.cpp and Tests/jaeger_dynamics_test.cpp.

- RunningProfile copies accepted walking parameters, raises motor speed ceiling 2.2x and drive force 2.4x while retaining mass, actuator ramp and traction limit. Yaw torque/rate 70% during actual fast running and its braking transition; angular velocity stays continuous.
- SetRunning(bool) selects motor ceiling, keeps running request through model changes, and requests finite run-to-walk braking. Explicit braking cancels forward thrust and applies bounded force to reach walking ceiling without snapping velocity. Existing default Advance callers and walking behavior remain unchanged; external overspeed is preserved unless explicit run release braking is active.
- Model changes retain existing linear/angular momentum transfer. No transform, collision, terrain or attack changes.

Validation: RED native compile captured missing RunningProfile / optional Advance braking API. GREEN `c++ -std=c++17 -Wall -Wextra -Werror -pedantic Tests/jaeger_dynamics_test.cpp -o /tmp/jaeger-running-dynamics && /tmp/jaeger-running-dynamics` passed, including original walking suite. Added all eight models: 2.2x ceiling, actual cruise above 2.19x walk, finite run-to-walk step then settling to walk, 100ms vs 5ms acceleration/braking stability, traction bound, running release to stop, external impulse preservation and slower yaw response.

Limits: native math verified; UE compilation/integration/render verification intentionally delegated to root. Parameter choices are art-directed engineering, not canonical film data. Scoped review completed against supplied handoff and existing source.
