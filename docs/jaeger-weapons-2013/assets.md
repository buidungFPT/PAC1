# 2013 weapon asset audit

## Findings and safe attachment decisions

Evidence inspected: `Scripts/Generated/Jaegers/{GipsyDanger,StrikerEureka,ChernoAlpha,CrimsonTyphoon}/metadata.json`, both original glTF JSONs named by their metadata, and the focused source asset filename inventory. This is a source/metadata audit, not a rendered mesh inspection or an Unreal socket enumeration.

| Model | Rig evidence | Supported attachment bones | Asset gaps / review |
|---|---|---|---|
| Gipsy Danger | Original rig, 93 mesh entries, 0 animations | `spine`, bilateral `upperarm_l/r`, `lowerarm_l/r`, `hand_l/r` | No dedicated weapon bones. GD6 deployment/retraction, cannon transformation and right elbow rocket animation not authored in imported animation inventory. Exact weapon geometry is unconfirmed. |
| Striker Eureka | Authored approximate rigid-island rig, 11 mesh entries, 0 animations | `spine`, bilateral `upperarm_l/r`, `lowerarm_l/r`, `hand_l/r` | No chest bay, missile, blade or knuckle bones. Central launcher and articulated chest opening, retractable Sting-Blades and authored sequences need assets/rig support or clearly labelled procedural placeholders. |
| Cherno Alpha | Authored approximate rigid-island rig, 4 mesh entries, 0 animations | `spine`, bilateral `upperarm_l/r`, `lowerarm_l/r`, `hand_l/r` | No turbine/fist weapon bones. Tesla fist and upper shoulder emitter details cannot be independently posed with a dedicated weapon rig. Turbine emitters need validated local offsets or supplied sockets. |
| Crimson Typhoon | Original rig, 9 mesh entries, 0 animations | `spine`, bilateral `upperarm_l/r`, `lowerarm_l/r`, `hand_l/r`, plus `upperarm_r2`, `lowerarm_r2`, `hand_r2` | Third arm is explicitly supported. No cannon/saw weapon bones or named cannon mesh; I-22 side and precise mount remain unresolved. Keep cannon configuration disabled until supplied/verified. |

The exact canonical names are `upperarm_l`/`upperarm_r`, etc.; the slash notation above abbreviates those pairs. Striker and Cherno each have exactly 18 generated bones: root, pelvis, spine, head, bilateral upperarm/lowerarm/hand and thigh/calf/foot/toe.

Crimson's original source mapping explicitly maps `upper_arm.R.001`, `forearm.R.001`, `hand.R.001` to `upperarm_r2`, `lowerarm_r2`, `hand_r2`. This confirms a second right arm chain in this asset; it does **not** identify an I-22 cannon chain. Its materials are named right rear arm 1/2 (source spelling `Bras Driot Arriere Arm 1`/`2`), left arm (`Bras Gauche`), head, legs and torso. Its meshes have generic `model_*` names. None establishes a cannon mount. Do not infer that any of these hands is necessarily the cannon because it is the extra hand.

Gipsy's source contains four nodes named `Plasma2Left.smd_103`, `Plasma2Right.smd_104`, `PlasmaLeft.smd_105`, `PlasmaRight.smd_106`. All four are empty: name only, no mesh/skin/children/transform, directly beneath `GLTF_created_0`. These names are evidence of source naming only, not independently deployable meshes. Materials include `effect_PC_center`, `effect_PC_line_A`, and `Weap_Seeker_DM`; material names likewise do not prove a usable weapon mesh. Its 93 meshes are generically named `Object_0` through `Object_92`.

No separately named weapon model or animation file was found in the focused source filename inventory. All four generated metadata files say `animations: 0`; both inspected original glTFs also have no animation clips. Existing body geometry may contain integrated weapon-looking detail; this audit cannot claim it does not. Independently identifiable/deployable authored weapon geometry is unverified, so newly constructed shapes should remain explicitly labelled placeholders rather than described as movie-accurate assets.

## References attempted and limitations

Original supplied references:

- Gipsy blueprint: https://media.wired.jp/photos/61cee2fb41c95d4ca89a280a/1%3A1/w_660%2Ch_660%2Cc_limit/fbeb6409edc1889df3edeb02cf5c588b.jpg
- Striker weapon poster: https://www.scified.com/media/pacificirim_jaeger_weaponry_striker.jpg
- Cherno blueprint: https://scified.com/media/PPDC_Blueprint_JaegerChernoAlpha.jpg
- Crimson weapon poster: https://www.scified.com/media/jaeger_weaponry_crimsontyphoon.jpg
- Poster collection: https://scified.com/topic/25639

All four direct local downloads failed DNS resolution in this sandbox, so no image files were saved in `references/`. Browser retrieval of Crimson/Cherno URLs produced image-only pages with no viewable image content; Gipsy/Striker retrieval returned access errors. **Visual inspection was not possible; no poster-based left/right conclusion is claimed.** The text collection page was accessible and identifies the images as promotional posters released by Legendary/Warner Bros., but does not establish Crimson cannon side. Further attempts to guess orientation from text alone would not resolve the missing visual evidence.

Required follow-up for visual fidelity: inspect supplied posters in a network-capable image viewer; inspect each model rendered with bone axes; supply/identify accurate weapon meshes and authored deployment clips; validate chest bay clearances, shoulder emitter axes, and local forearm offsets. Crimson additionally needs an explicit cannon socket/arm choice and matching geometry before ranged fire can be enabled confidently.
