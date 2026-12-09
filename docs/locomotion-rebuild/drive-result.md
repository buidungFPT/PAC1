# Drive rebuild result

Replaced JaegerDynamics Advance and Turn from scratch. Removed actuator force
vector state; new scalar motor engagement ramps the available force, while a
velocity target and mass/traction limited delta govern translation. Release or
opposing travel commands immediately unload motor and apply brakes until rest.
Partial input has proportional target speed. Existing external overspeed is
preserved unless braking is requested; run-to-walk explicitly brakes it.
Turn now uses stopping-distance angular velocity envelope with bounded torque,
including when desired heading abruptly meets the current heading.

Movement imports actual collision velocity every update, projects motor input
onto current forward axis without duplicating Character alignment attenuation,
and resets drive load on model change, airborne/root-motion fallback, teleport.
UE floor/collision and momentum conversion on model selection remain.

Files edited: Source/PACI1/JaegerDynamics.h,
Source/PACI1/JaegerMovementComponent.cpp, Tests/jaeger_dynamics_test.cpp.
JaegerMovementComponent.h required no API changes. State.driveLoad replaces
old actuatorX/Y; no other scoped source consumed those fields.

Regression first: asserted full traction-limited braking impulse on low-speed
reversal; existing solver failed this exact assertion (exit 134) because residual
motor force opposed braking. Final native suite passes with:
`c++ -std=c++17 -Wall -Wextra -Werror -pedantic Tests/jaeger_dynamics_test.cpp -o /tmp/jaeger-drive-test && /tmp/jaeger-drive-test`.
Retained original mass/traction/impulse/ramp/stop/run/subdivision tests and added
partial input, prolonged zero-drift idle, reverse-after-stop, heading convergence
across wrap for eight models, abrupt-target bounded torque tests. All pass.

Limitations: UE integration/build intentionally left to root; no runtime or
visual validation from this agent. Physical profile constants remain art-directed,
not film measurements. No changes beyond assigned source/test scope and this report.
