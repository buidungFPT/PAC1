# Continuous visible weapon geometry

Scope: ONLY UpdateWeaponPlaceholders() in Source/PACI1/JaegerVisualComponent.cpp. No locomotion, mode state, header, dependencies or other functions changed.

- Blades keep rigid dimensions and slide rearward into a fixed forearm sheath. Tip, chain segments and body translate together. Both deployed swords retain their original silhouette; no deployment shape scaling.
- Gipsy gauntlet I19 barrels telescope along each forearm, with paired shutters sliding apart and rotating to expose the aperture. Housing remains mounted in either mode.
- Striker bay doors slide and hinge during first 60% of ranged deployment. Launcher rack/tubes then translate forward during remaining 40%. Knuckles remain fixed. Existing amber Sting details activate toward ready; parent handles progressive thermal effects.
- Crimson primary saws fold 90 degrees and slide to deployed position; teeth follow the same disk transform. Configured I22 cannon telescopes only on an accepted explicit arm mount; unresolved default remains disabled.
- Cherno fists and shoulder turbine bodies remain attached in both modes. Three shutter slats per turbine rotate open with ranged deployment instead of hardware appearing/disappearing.
- Shape dimensions use a bounded scale derived from actual world-space forearm length. Geometry uses posed bone-derived axes. New mechanical detail slots start at 200; fixed blade sheaths use 240/241. Existing named slots preserved.

Checks: reviewed continuous transforms and constant blade scales in function; parent owns compilation, regression assertions and viewport captures. No render captured by this worker. Procedural primitives are mechanical approximations, not verified film reconstructions. In particular sheath occlusion and barrel/chest offsets must be assessed against actual imported mesh in viewport; no authored weapon mesh, hollowness or film fidelity claimed.

## Open sheath / thermal follow-up

Within UpdateWeaponPlaceholders only, replaced solid sheath cubes with four open-ended wall panels. Original slot240/241 now identifies the top panel; bottom/side panels occupy244..249. Cavity clearance is 20 units wide by34 high times bounded bone-derived Size, enclosing blade and chain teeth without a front cap. Rigid blade passes through the open mouth. Striker thermal edges use slim fixed amber strips in250/251 translating with each blade; their visible length emerges from the sheath continuously. Removed the .65 deployment material-color threshold entirely. Parent owns compile/render verification; panel fit to imported armor remains a viewport validation item.
