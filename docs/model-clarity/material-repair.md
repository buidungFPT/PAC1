# Material fidelity repair

## Files changed

- `Scripts/jaeger_material_source.py`: pure Python source glTF/GLB reader + manifest enrichment. Restores metallic/roughness factors, normal texcoord, packed metallicRoughness G/B texcoords. Copies only source packed images needed by repair into generated folder, bytes unchanged. Leaves FBX/OBJ and Crimson's externally reconnected textures unchanged.
- `Scripts/import_jaegers.py`: invokes helper on each repeat import, applies texture sample const_coordinate, scalar constants without texture or multiply with texture. Adds `JAEGER_MATERIALS_ONLY=1` branch, requiring existing mesh and avoiding all FBX/mesh/skeleton reimports and import-report writes. Existing material assets are rebuilt under their current paths, so existing references stay valid.
- `Tests/test_jaeger_materials.py`: six offline regression tests using real source material semantics and a focused UE graph API substitute.

## Validation

Ran `python3 -m unittest discover -s Tests -p 'test_jaeger_material*.py'`: six tests PASS. First four source tests were executed before helper implementation and failed on missing helper; then passed after implementation. Tests cover Coyote 1024×512 packed image recovery, factors from actual source, Gipsy roughness/UV1/glass packed map, unchanged four fallback manifests, Tacit source roughness/no invented normal, UE graph factor/channel/UV wiring and material-only path preserving mesh import evidence without access to mesh-mutating APIs.

Ran `python3 -m py_compile Scripts/import_jaegers.py Scripts/jaeger_material_source.py Tests/test_jaeger_materials.py`: PASS. Confirmed UE5.4.4 local header exposes TextureSample ConstCoordinate and MaterialEditingLibrary ConnectMaterialExpressions.

## Root execution and limits

Run existing editor Python importer with environment `JAEGER_MATERIALS_ONLY=1` (optional existing `JAEGER_ONLY=GipsyDanger` selector). It still imports textures and saves materials, but does not touch skeletal mesh/skeleton/animation. Root must confirm UE imported mesh retains UV1 before applying UV1 normal correction. No UE invocation or uasset writes were performed by this agent; real compiled material graphs and runtime appearance remain root validation.

No opacity, unlit, specular extension, geometry, rig, source assets, invented texture or upscaling changes. Generated metadata remains unchanged: source enrichment occurs at importer runtime. Additional packed PNG source copies are created only when importer executes (tests used temporary directories). No nested agents.
