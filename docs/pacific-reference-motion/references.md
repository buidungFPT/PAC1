# Reference basis and implementation limits

User direction: Pacific Rim (2013), explicitly exclude War Robots as reference.

- ILM project page: https://www.ilm.com/vfx/pacific-rim/ — scale, balance believable mechanics with expressive performance. Page read directly.
- Hal Hickel interview quoted by AWN, July15 2013: https://www.awn.com/vfxworld/pacific-rim-and-vfx-robot-porn — smooth powerful movement within mechanical limits; hand animation chosen over mocap. Article read directly.
- Hal Hickel interview, Art of VFX: https://www.artofvfx.com/pacific-rim-hal-hickel-animation-supervisor-ilm/ — indexed excerpt rejects lurching start/stop robot walks and describes mechanical detail over smoothly moving large masses. Full page unavailable to browser; only excerpt verified.
- FirstShowing interview, July31 2013: https://www.firstshowing.net/2013/interview-ilm-animator-hal-hickel-on-pacific-rim-vfx/ — hand animated, connected working parts, balance physical scale with direction. Article read; embedded video not watched.
- Official ILM breakdown: https://www.youtube.com/watch?v=zwU7io8Q7xo — discovered via ILM project page; video content not frame-inspected in this environment. Do not claim measured timings or extracted animation.

Application to current code: eliminate lateral A-pose knee-pole inheritance during locomotion; make turn intent prepare a contact before capsule yaw; support-load gate for body rotation; planned opening and catch-up foot placements; maintain smooth mass trajectory and rigid joints. These are implementation interpretations of principles above. Step opening angles, curve timing, clearance and lean are project art direction, NOT measurements or original film assets.

No third-party animation pack or War Robots movement was imported in this task. Existing imported meshes contain no animation clips. Procedural results require actual appearance review; numerical tests establish constraints only, not likeness to the film.
