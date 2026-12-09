# Distinct weapon geometry revision

Scope: only UJaegerVisualComponent::UpdateWeaponPlaceholders() in Source/PACI1/JaegerVisualComponent.cpp. No mode logic, locomotion, skeleton, generated assets or dependencies changed.

Changes:
- Retractable blades have a long flat body, flattened cone point and forearm guard, replacing the plain cube silhouette. Both swords display together; right-arm rocket-punch suppression removed.
- Gipsy GD6 edges carry nine chain-link/teeth blocks per blade; Striker blade details use the existing amber material for thermal contrast.
- Gipsy I19 and optional configured Crimson I22 have broad barrel shrouds plus a narrower forward muzzle; existing plasma charging material/scale feedback remains.
- Striker launcher has six forward launch tube/mouth pairs within the central chest housing, gated by ranged deployment, with existing opening bay doors preserved. This is representative geometry, not a claim of six canonical missiles.
- Crimson saw disks carry sixteen radial teeth apiece, rotating with each disk. No third saw or guessed cannon mount added.
- All detail slots >=10 have unique names/indices, reuse engine meshes and project materials and share their parent mode/deployment visibility. Existing slots 0..6 preserved. Rocket boost jet remains hidden because sword mode does not select rocket punch.

Verification: reviewed function-local edits, indices and parent visibility; parent runs UE compile and focused weapon mode automation. No rendered validation performed by this worker. These are explicitly named PLACEHOLDER procedural approximations, not film-authored meshes or film-accurate reconstructions. Static basic cone/cube segments approximate blade points/chain edges; barrel mouths are capped primitives, not hollow custom meshes.
