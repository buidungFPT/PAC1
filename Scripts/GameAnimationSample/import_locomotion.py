"""UE 5.4 editor Python: retarget Epic's forward loops without replacing CC0 assets.

Run via import_locomotion.sh. The downloaded sample remains untouched.
"""
import json
from pathlib import Path
import unreal

ROOT = Path(__file__).resolve().parents[2]
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
EAL = unreal.EditorAssetLibrary
POSE = unreal.AnimPoseExtensions
LOCAL, WORLD = unreal.AnimPoseSpaces.LOCAL, unreal.AnimPoseSpaces.WORLD
SOURCE, TARGET = unreal.RetargetSourceOrTarget.SOURCE, unreal.RetargetSourceOrTarget.TARGET
OPTIONS = unreal.AnimPoseEvaluationOptions()
IDS = ['Atlas09', 'Aether02', 'Seraph03', 'Ronin04', 'Scorpio05', 'Titan06']
BASE = '/Game/Characters/UEFN_Mannequin'


def asset(name, folder, cls, factory):
    path = folder + '/' + name
    if EAL.does_asset_exist(path):
        return unreal.load_asset(path)
    result = TOOLS.create_asset(name, folder, cls, factory)
    if not result:
        raise RuntimeError('Cannot create ' + path)
    return result


def transform(pose, bone, space=LOCAL):
    return POSE.get_bone_pose(pose, bone, space)


def sequence(name, folder, skeleton, poses, fps, root_rotation=None):
    factory = unreal.AnimSequenceFactory()
    factory.set_editor_property('target_skeleton', skeleton)
    result = asset(name, folder, unreal.AnimSequence, factory)
    controller = result.get_editor_property('controller')
    controller.open_bracket('Bake GASP locomotion', False)
    controller.remove_all_bone_tracks(False)
    controller.set_frame_rate(unreal.FrameRate(fps, 1), False)
    if result.get_editor_property('data_model_interface').get_number_of_frames() != len(poses) - 1:
        controller.set_number_of_frames(unreal.FrameNumber(len(poses) - 1), False)
    for bone in POSE.get_bone_names(poses[0]):
        keys = [transform(p, bone) for p in poses]
        positions = [k.translation for k in keys]
        rotations = [k.rotation for k in keys]
        if str(bone) == 'root' and root_rotation is not None:
            positions = [root_rotation.rotate_vector(v) for v in positions]
            rotations = [root_rotation * q for q in rotations]
        controller.add_bone_curve(bone, False)
        if not controller.set_bone_track_keys(bone, positions, rotations, [k.scale3d for k in keys], False):
            raise RuntimeError('Cannot bake ' + str(bone))
    controller.close_bracket(False)
    result.set_editor_property('enable_root_motion', False)
    EAL.save_loaded_asset(result, False)
    return result


def rig(name, mesh, chains, target):
    result = asset(name, '/Game/GASP/Rigs', unreal.IKRigDefinition, unreal.IKRigDefinitionFactory())
    controller = unreal.IKRigController.get_controller(result)
    controller.set_skeletal_mesh(mesh)
    controller.set_retarget_root('pelvis')
    for old in controller.get_retarget_chains():
        controller.remove_retarget_chain(old.chain_name)
    for name, s0, s1, t0, t1 in chains:
        controller.add_retarget_chain(name, t0 if target else s0, t1 if target else s1, 'None')
    EAL.save_loaded_asset(result, False)
    return result


def source(role):
    path = f'{BASE}/Animations/{role}/M_Neutral_{role}_Loop_F'
    original = unreal.load_asset(path)
    if not original:
        raise RuntimeError('Missing sample: ' + path)
    fps = 30
    frames = round(original.get_play_length() * fps)
    poses = [POSE.get_anim_pose_at_time(original, i / fps, OPTIONS) for i in range(frames + 1)]
    # Epic's forward motion is +Y; the PACI1 mechas face +X. Rotate both animation
    # root and source retarget pose, preserving equal input/reference orientations.
    yaw = unreal.Rotator(yaw=-90).quaternion()
    result = sequence(f'A_UEFN_{role}', '/Game/GASP/Source', original.get_editor_property('skeleton'), poses, fps, yaw)
    # Remove sample-only editor modifiers/foley notify references from the local copy.
    unreal.AnimationLibrary.remove_all_animation_notify_tracks(original)
    EAL.save_loaded_asset(original, False)
    return result


def bake_loop(raw, model, role):
    fps = 30
    n = round(raw.get_play_length() * fps)
    poses = [POSE.get_anim_pose_at_time(raw, i / fps, OPTIONS) for i in range(n + 1)]
    # Root travel has been transferred to pelvis by the retargeter. Remove planar
    # travel, retaining vertical bounce and lateral sway relative to the source root.
    pelvis = [transform(p, 'pelvis', WORLD).translation for p in poses]
    start, end = pelvis[0], pelvis[-1]
    for i, p in enumerate(poses):
        t = transform(p, 'pelvis', WORLD)
        drift = start + (end - start) * (i / n)
        t.translation = unreal.Vector(t.translation.x - drift.x, t.translation.y - drift.y, t.translation.z)
        poses[i] = POSE.set_bone_pose(p, t, 'pelvis', WORLD)
    foot = [transform(p, 'foot_l', WORLD).translation.x for p in poses]
    smooth = [sum(foot[max(0, i-2):min(n+1, i+3)]) / len(foot[max(0, i-2):min(n+1, i+3)]) for i in range(n+1)]
    threshold = min(smooth) + .65 * (max(smooth) - min(smooth))
    peaks = [i for i in range(2, n-2) if smooth[i] >= threshold and smooth[i] >= smooth[i-1] and smooth[i] > smooth[i+1]]
    pairs = [(a, b) for a, b in zip(peaks, peaks[1:]) if .4 * fps <= b-a <= 1.8 * fps]
    if not pairs:
        raise RuntimeError(f'Cannot isolate one forward stride: {model} {role}, peaks={peaks}')
    a, b = pairs[0]
    loop = poses[a:b] + [poses[a]]
    skeleton = unreal.load_asset(f'/Game/Mechs/{model}/SK_{model}_Skeleton')
    result = sequence(f'A_{model}_{role}', f'/Game/Mechs/{model}/GASP', skeleton, loop, fps)
    print(f'GASP_BAKED {model} {role} frames={b-a} duration={(b-a)/fps:.3f} path={result.get_path_name()}')
    return {'asset': result.get_path_name(), 'duration': (b-a)/fps, 'source_start': a/fps, 'source_end': b/fps}


def main():
    src_mesh = unreal.load_asset(BASE + '/Meshes/SKM_UEFN_Mannequin')
    # Offline retargeting uses the reference mesh only. Saving the local copy drops
    # unresolved sample-only post-process/physics references; the sample stays intact.
    EAL.save_loaded_asset(src_mesh, False)
    sources = {role: source(role) for role in ['Walk', 'Run']}
    report = {}
    for model in IDS:
        mesh = unreal.load_asset(f'/Game/Mechs/{model}/SK_{model}')
        chains = [('Spine', 'spine_01', 'spine_05', 'spine', 'spine'), ('Head', 'neck_01', 'head', 'head', 'head')]
        for side in 'lr':
            for chain, first, last in [('Arm', 'upperarm', 'hand'), ('Leg', 'thigh', 'foot')]:
                chains.append((f'{chain}_{side}', f'{first}_{side}', f'{last}_{side}', f'{first}_{side}', f'{last}_{side}'))
            if model != 'Titan06':
                chains.append((f'Clavicle_{side}', f'clavicle_{side}', f'clavicle_{side}', f'clavicle_{side}', f'clavicle_{side}'))
        src_rig = rig('IK_UEFN_' + model, src_mesh, chains, False)
        tgt_rig = rig('IK_' + model, mesh, chains, True)
        rtg = asset('RTG_UEFN_' + model, '/Game/GASP/Rigs', unreal.IKRetargeter, unreal.IKRetargetFactory())
        controller = unreal.IKRetargeterController.get_controller(rtg)
        controller.set_ik_rig(SOURCE, src_rig)
        controller.set_ik_rig(TARGET, tgt_rig)
        controller.reset_retarget_pose('Default Pose', [], SOURCE)
        controller.reset_retarget_pose('Default Pose', [], TARGET)
        controller.set_rotation_offset_for_retarget_pose_bone('root', unreal.Rotator(yaw=-90).quaternion(), SOURCE)
        for chain, *_ in chains:
            controller.set_source_chain(chain, chain)
        controller.auto_align_all_bones(TARGET)
        EAL.save_loaded_asset(rtg, False)
        report[model] = {}
        for role, src in sources.items():
            data = EAL.find_asset_data(src.get_path_name().split('.')[0])
            output = unreal.IKRetargetBatchOperation.duplicate_and_retarget([data], src_mesh, mesh, rtg, prefix=model + '_', include_referenced_assets=False)
            if len(output) != 1:
                raise RuntimeError(f'Retarget failed: {model} {role}')
            raw = output[0].get_asset()
            report[model][role] = bake_loop(raw, model, role)
            # The UE 5.4 batch API stages in /Game. This newly generated intermediate
            # has no consumers; discard it after baking instead of leaving redirectors.
            if not EAL.delete_asset(raw.get_path_name().split('.')[0]):
                raise RuntimeError('Cannot remove generated intermediate ' + raw.get_path_name())
    (ROOT / 'Saved/GameAnimationSample/import-report.json').write_text(json.dumps(report, indent=2) + '\n')
    print('GASP_IMPORT_COMPLETE')


if __name__ == '__main__':
    main()
