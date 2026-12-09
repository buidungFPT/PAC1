# Jaeger asset integration result

Scope: offline conversion and `/Game/Jaegers` import only. No native C++, project config, maps, source downloads, or KaijuDuel modified.

## Delivered

- `Scripts/prepare_jaegers.py`: Blender 4.2 conversion from supplied FBX/glTF/GLB/OBJ; excludes unskinned glTF Icosphere helper; preserves visible original geometry, material slots, UVs and skin weights; converts imported visible pose to rest pose, canonical names, grounds and normalizes to 540cm with forward +X.
- `Scripts/import_jaegers.py`: UE5.4 skeletal import, original texture and PBR material reconstruction, slot validation and saved assets. Cherno's missing MTL and several broken glTF image URIs reconnect to the supplied separate textures. Packed Crimson roughness/metallic sample G/B channels.
- `Scripts/validate_jaegers.py`: read-only editor validation of imported bounds, canonical joint positions and material bindings (NullRHI compiled texture query may return empty).
- `Scripts/Generated/Jaegers/<Id>/SK_<Id>.fbx`, `metadata.json`, decoded supplied PNG textures.
- `Content/Jaegers/<Id>/SK_<Id>.uasset` and matching skeleton/material/texture assets for all eight.
- Evidence: `Scripts/Generated/Jaegers/inspection.json`, `fbx-validation.json`, `import-report.json`, `editor-validation.json`.

## Geometry and rigs

| Model | Vertices | Mesh pieces | Source/canonical bones | Rig |
|---|---:|---:|---:|---|
| ChernoAlpha | 29,089 | 4 | 18 | authored approximate rigid islands |
| CoyoteTango | 27,791 | 7 | 72 | original |
| CrimsonTyphoon | 240,076 | 9 | 78 | original |
| GipsyDanger | 64,391 | 93 | 94 | original |
| HorizonBrave | 9,293 | 1 | 60 | original |
| RomeoBlue | 8,870 | 1 | 22 | original |
| StrikerEureka | 27,499 | 11 | 18 | authored approximate rigid islands |
| TacitRonin | 5,061 | 1 | 66 | original |

Crimson retains its third right arm as `upperarm_r2/lowerarm_r2/hand_r2`. Original extra bones remain. Coyote spine is reparented under anatomical canonical pelvis preserving global rest, so torso and legs follow body weightshift together. Tacit weights use thigh/calf/CalfLower 3BN chain and separate weighted feet: canonical foot is reparented under CalfLower preserving global rest, so canonical foot is now descendant of calf/thigh. Parallel 2BN thigh/calf have zero weight. Horizon uses weighted 2BN legs; parallel 3BN bones have zero weight. Romeo source FBX skeleton was 100x too small relative to geometry; bone rest coordinates are expanded 100x around pelvis while preserving skin weights/hierarchy.

Striker and Cherno have no source rig (Striker `.blend` also inspected). Both receive explicitly approximate rigid vertex groups assigned by connected geometry islands to authored humanoid joints; original geometry/UVs remain. Their elbow/knee articulation needs visual acceptance, and large welded islands may move as one part. This is not an authored film rig.

## Cherno detached-finger correction

Rendered idle/fire audit exposed detached small pieces beside calves during arm raising. Source diagnosis found 80 disconnected islands in the Cherno `Arm` mesh: global centroid cutoffs incorrectly assigned 16 finger islands (Z204–213cm) to thigh and 14 shoulder accessories to spine. The correction is Cherno Arm only: source-part semantics prevent any arm island being classified as a leg/torso, then each small island (<250 vertices) inherits the bone of its closest major island surface within the same Arm source mesh and side. Major islands retain upperarm/lowerarm/hand classification. This corrects 36 assignments total, including six accessories that follow their closest forearm rather than upperarm. Maximum small-island to anchor surface gap is 11.81cm.

Blender FBX roundtrip preserves all 29,089 vertices and 386 connected islands; every island's vertex count, center and bounding box matches before/after at the recorded 0.1cm precision. All 80 Arm islands now have an arm-chain bone. Evidence in `Scripts/Generated/Jaegers/ChernoAlpha/{islands-before,islands-after,rig-corrections,rig-verification}.json`. Only Cherno was reimported; the other seven model assets are unchanged. No source geometry was removed. Rendered fire/idle acceptance is root's next check. The rig remains an approximate rigid island rig; surface matching does not create source-authored elbow/finger articulation.

## Checks

- Cherno facing follow-up: removed the incorrect Cherno-only -90° source rotation. Its chest faces Blender -Y like the other sources; conversion now uses +90° before creating the +X-forward rigid rig. Only Cherno was regenerated and reimported. FBX comparison confirms a 180° geometry rotation with all 29,089 vertices retained, unchanged height, and Arm vertices still assigned exclusively to arm bones. Fresh Unreal reload evidence is recorded in `Scripts/Generated/Jaegers/ChernoAlpha/facing-verification.json`; rendered acceptance remains unverified.

- Python compilation passed for all three scripts.
- Blender preparation completed for 8/8 and round-trip FBX import confirmed 5.4m geometry height and grounded min Z within floating point tolerance.
- Unreal commandlet import completed 8/8 (`JAEGER_IMPORT_COMPLETE 8`); all are actual SkeletalMesh assets with resolved material slots. Bounds are height 540cm, center Z270cm; no placeholder block substitutes.
- An initial import exposed that AssetImportTask.save omits generated skeletons; importer now explicitly saves each skeleton, mesh and directory. Fresh-process validation checks persisted references. Slot arrays are converted to Python lists before editing Unreal struct entries, so assignments persist.
- Rendered follow-up exposed missing skeletal-mesh material usage. Repaired all 51 original materials with `MaterialEditingLibrary.set_material_usage(...MATUSAGE_SKELETAL_MESH)`, recompiled/saved and asserted property; importer and validator now enforce this. Evidence `/tmp/repair_usage.log`: `JAEGER_MATERIAL_USAGE_FIXED 51`.
- Fresh-process reload completed 8/8 with persisted skeletons and material slots. The earlier unregistered component bone query was invalid (zero transforms); replaced with an editor-world registered SkeletalMeshActor component. Fresh-process validation now asserts each required bone exists, all coordinates finite, hip→knee→ankle vertical ordering, leg segment lengths >1cm and head/foot height separation >100cm; all 8 pass with measured nonzero joints. `get_used_textures` under NullRHI returned empty; actual texture appearance requires rendered acceptance. Evidence `/tmp/validate_jaegers_registered.log`: `JAEGER_VALIDATION_COMPLETE 8`; editor-validation.json now records actual component-space positions and leg lengths. Registered actors are destroyed after sampling and no map is saved.
- UE FBX importer reports recreated bind poses for some multipart sources and degenerate tangents on some Gipsy triangles; imports complete. Rendered/runtime acceptance belongs to root integration checks.

## Limits

Downloads contain zero animation clips; movement is authored procedurally by runtime, not sourced movie animation. No film-identical claim. Crimson (~240k vertices) is the heaviest model; no Android device/performance validation or LOD reduction was performed. Models retain original source texture resolution and materials. Original archives and supplied credits remain untouched. This task does not establish commercial redistribution permissions beyond supplied files.
