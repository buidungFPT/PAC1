# Running controls result

Changed only assigned code: Source/PACI1/ControlModel.h, Source/PACI1/PacificController.cpp, Source/PACI1/PacificHUD.cpp, Tests/control_model_test.cpp.

- Touch RUN toggle at (width*.26,height*.55), radius height*.055. Dedicated finger ownership prevents duplicate begin/second simultaneous RUN touch from toggling, dragging RUN from becoming movement/aim, and supports simultaneous move/aim/fire.
- RUN button release keeps request; movement finger release clears request while retaining ownership of a still-held RUN button. Reset clears all requests/fingers. Invalid release ignored.
- Controller polls either Shift or touch toggle; FlushPressedKeys clears character running alongside move/fire. HUD RUN ring amber when requested; keyboard hint includes Shift.

Verification: added tests first; initial compile failed because RunCenter/RunFinger/IsRunning did not exist (expected RED). After implementation native compile/test passed. Added invalid-release regression, observed FAIL, guarded negative finger release, recompiled and passed. Command: c++ -std=c++17 -Wall -Wextra -Werror -pedantic Tests/control_model_test.cpp -o /tmp/paci1-control-model-test && /tmp/paci1-control-model-test. Final output PASS: multitouch behavior checks.

Reviewed all assigned edits for scope. UE build intentionally not run. Controller/HUD await root-supplied Character SetRunning(bool)/IsRunningRequested() declarations; no device or engine-render behavior verified here.
