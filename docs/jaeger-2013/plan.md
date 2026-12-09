# Jaeger 2013 Implementation Plan

> Execution: superpowers:executing-plans; user instructed integration after downloading all models. No repeated approval. No commits/push. No Git repository exists; work in the current project and preserve other changes.

**Goal:** Integrate the eight downloaded Jaegers as selectable playable models with articulated movement, preserving the training game.
**Architecture:** Inspect real source files first. Offline asset preparation produces UE skeletal meshes/materials and per-model joint mapping; runtime character loads one selected model and animates available joints. Keep gameplay/input in existing Pacific classes. Do not modify KaijuDuel.
**Tech Stack:** UE 5.4.4, C++, editor Python, local asset conversion tools as needed.
**Spec:** design.md (user accepted proceeding by downloading assets and requesting integration).

## Constraints and review focus
- Source packages remain untouched in Downloads; extraction under AssetSources/Jaegers2013. Keep supplied credits and record actual package hashes.
- Distinguish source rig from newly authored animation. Do not claim film-identical quality without visual acceptance.
- Missing rig or joined geometry: inspect and report exact limitation; never substitute named block placeholders.
- Verify orientation/scale/feet, material texture links, independent joints, switching lifecycle, muzzle trace and preserved controls.
- Mobile performance and actual device tests remain unconfirmed without a device.

## Tasks
- [x] 1. Inventory and extract eight explicitly named robot archives, including nested containers. Record mesh, bones, animation, textures and credits in asset-inspection.json/md. Check every source path and preserve archives.
- [x] 2. Prepare and import model assets into /Game/Jaegers/<Id>, using actual skeletons or rigid joint hierarchy supported by each source. Preserve all parts, especially Crimson's three arms. Verify loaded mesh, materials, bounds and joint names through editor script; write import report.
- [x] 3. Add per-model runtime configuration/visual component, expose selected model name and cycle selection on desktop/mobile. Animate hips/knees/ankles/arms/upper body using mapped joints and foot contacts, with bounded aim and model-specific configuration. Preserve existing drive, traces and audio. Add meaningful mapping/switching regression coverage.
- [ ] 4. Build PACI1Editor with Scripts/build.sh; run control tests and native automation. Verify each imported model in rendered game, record screenshots/clips and remaining rig/visual issues; fix regressions within scope.
- [x] 5. Review modifications, update credits, launch/control documentation and handoff with exact limitations. No commit/push.

## Verification outcome

Build and four PACI1 automation tests passed; 24 engine screenshots cover eight models standing/walking/firing. Root inspected idle/fire contact sheets. Later Cherno detached fingers were corrected preserving all geometry; see asset-result.md. Gait regression demonstrated RED before and GREEN after reach/lead correction. See README.md, runtime-review.md and Saved/Verification/Jaegers/verification.json for exact limits. Task completion here means playable asset integration, not film-identical detail animation. Striker/Cherno articulation still needs a properly authored rig. Subsequent heavy-locomotion changes are concurrent work; earlier PASS results do not establish their correctness. Android and packaged cook remain unverified.

Current verification caveat: latest concurrent heavy-locomotion rewrite compiles, but expanded Jaeger locomotion assertions fail. Thus task4 remains open for the current combined source. Repaired asset audit captured all24 images and completion marker; process ended143 afterward, so this run is not reported as clean exit0. No asset loading/material assertion failures.
