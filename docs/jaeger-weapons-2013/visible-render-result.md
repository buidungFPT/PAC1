# Visible weapon switch capture result

## Deliverables

- `/home/hiepcao/pacific/PACI1/Source/PACI1/Tests/JaegerWeaponVisualAudit.cpp`: opt-in `WeaponVisualAudit` real game viewport capture. `-WeaponAuditModel=0..4`; default output `Saved/Verification/WeaponSwitch/<model>`. Four-second warmup followed by 120 frames at 12 fps (ten-second clip), camera orbit from front three-quarter 45 degrees to side 75 degrees, stationary actor and released trigger. Requests ranged idle → melee → ranged → melee; records active/requested mode, deployment, retraction/switch lock, readiness, phase, visible static part count and actor position. Crimson keeps the real unresolved mount and records rejected ranged requests rather than inventing a mount. Explicitly refuses NullRHI.
- `/home/hiepcao/pacific/PACI1/Scripts/capture_weapon_switch.py`: bounded own-process launcher, fresh-output safeguard, screenshot count/completion/CSV checks and ffmpeg MP4 encoding. No screenshot substitutes or NullRHI fallback. `-useeventloop=false` avoids a verified sandbox curl wakeup startup failure; this is a process option, not an engine/project configuration change.

Parent reports new C++ audit included in successful UE build (`/tmp/paci1-visible-switch-ubt.log`). Python syntax compilation, `--help`, and invalid model CLI rejection checked. No source outside the two assigned new implementation files changed by this worker.

## Actual rendering attempts: blocked, no images or video produced

1. Both existing `/tmp/.X11-unix/X1` and `X1002` sockets exist. `xdpyinfo` cannot open either. Direct Unix socket connection to each fails `PermissionError: [Errno 1] Operation not permitted`, establishing a sandbox connection restriction rather than assuming display availability. No existing session was killed or changed.
2. Real displayed UE launch with `DISPLAY=:1` reaches SDL after the curl workaround and fails `Could not initialize SDL: No available video device`. Evidence: `/tmp/paci1-weapon-render-x11/GipsyDanger-launch.log:565`.
3. Investigated UE source: `RenderOffScreen` skips the display requirement and automatically requests SDL's dummy video backend; Vulkan supports dummy without an X11 surface. Attempted genuine `-RenderOffscreen -vulkan` with Mesa lavapipe ICD `/usr/share/vulkan/icd.d/lvp_icd.json`. Initial launch crashes in SDL_UDEV_DelCallback during joystick initialization: `/tmp/paci1-weapon-offscreen-probe/launch.log`.
4. Retried with library-confirmed joystick environment hints (`SDL_JOYSTICK_DISABLE_UDEV=1`, `SDL_LINUX_JOYSTICK_CLASSIC=1`, `SDL_JOYSTICK_HIDAPI=0`). This avoids the crash and reaches Vulkan profile checking, but SDL still fails `Could not initialize UDEV`; Vulkan stops with `InitSDL Failed`. Evidence: `/tmp/paci1-weapon-offscreen-udev/launch.log:839`, `:865`, `:868`. The Vulkan ray-tracing profile warning is not claimed as the rendering blocker; the explicit terminal blocker is SDL/UDEV initialization.

No completion marker, screenshot frame, telemetry or MP4 is claimed from these attempts. Actual visual fidelity, camera framing and screenshot encoder output remain unverified. Changing to NullRHI would not provide valid image evidence and was not attempted.

## Standalone real capture outside restricted sandbox

Run from a normal desktop terminal that already has access to its own display (no credentials need be read or copied):

```bash
python3 /home/hiepcao/pacific/PACI1/Scripts/capture_weapon_switch.py --models 0 1 2 3 4 --output /home/hiepcao/pacific/PACI1/Saved/Verification/WeaponSwitch
```

The script inherits the terminal's display environment. If a specific accessible display is required, pass `--display :1`. Use a fresh output directory when rerunning existing evidence. Expected per-model MP4s are `/home/hiepcao/pacific/PACI1/Saved/Verification/WeaponSwitch/<ModelId>.mp4`, with original PNGs and telemetry under the corresponding `<ModelId>/` directory. Output validation fails instead of fabricating successful captures if rendering cannot start.
