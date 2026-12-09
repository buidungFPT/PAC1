"""Retarget the new Epic standing Idle with existing rigs; never modify Walk/Run."""
import json
import sys
from pathlib import Path
import unreal

sys.path.insert(0, str(Path(__file__).resolve().parent))
import import_locomotion as pipeline


def main():
    original = unreal.load_asset(pipeline.BASE + '/Animations/Idle/M_Neutral_Stand_Idle_Loop')
    if not original:
        raise RuntimeError('Copy the UE 5.4 standing Idle source before running this script')
    fps = 30
    count = round(original.get_play_length() * fps)
    poses = [pipeline.POSE.get_anim_pose_at_time(original, i/fps, pipeline.OPTIONS) for i in range(count+1)]
    source = pipeline.sequence('A_UEFN_Idle', '/Game/GASP/Source', original.get_editor_property('skeleton'),
        poses, fps, unreal.Rotator(yaw=-90).quaternion())
    unreal.AnimationLibrary.remove_all_animation_notify_tracks(original)
    pipeline.EAL.save_loaded_asset(original, False)
    source_mesh = unreal.load_asset(pipeline.BASE + '/Meshes/SKM_UEFN_Mannequin')
    report = {}
    for model in pipeline.IDS:
        target_mesh = unreal.load_asset(f'/Game/Mechs/{model}/SK_{model}')
        retargeter = unreal.load_asset('/Game/GASP/Rigs/RTG_UEFN_' + model)
        if not target_mesh or not retargeter:
            raise RuntimeError('Missing existing target/retargeter for ' + model)
        data = pipeline.EAL.find_asset_data(source.get_path_name().split('.')[0])
        output = unreal.IKRetargetBatchOperation.duplicate_and_retarget([data], source_mesh, target_mesh,
            retargeter, prefix=model + '_NativeIdle_', include_referenced_assets=False)
        if len(output) != 1:
            raise RuntimeError('Idle retarget failed: ' + model)
        raw = output[0].get_asset()
        frames = round(raw.get_play_length()*fps)
        target_poses = [pipeline.POSE.get_anim_pose_at_time(raw, i/fps, pipeline.OPTIONS) for i in range(frames+1)]
        start = pipeline.transform(target_poses[0], 'pelvis', pipeline.WORLD).translation
        end = pipeline.transform(target_poses[-1], 'pelvis', pipeline.WORLD).translation
        for i, pose in enumerate(target_poses):
            transform = pipeline.transform(pose, 'pelvis', pipeline.WORLD)
            drift = start + (end-start)*(i/frames)
            transform.translation = unreal.Vector(transform.translation.x-drift.x, transform.translation.y-drift.y, transform.translation.z)
            target_poses[i] = pipeline.POSE.set_bone_pose(pose, transform, 'pelvis', pipeline.WORLD)
        target_poses[-1] = target_poses[0]
        result = pipeline.sequence('A_' + model + '_Idle', '/Game/Mechs/' + model + '/GASP',
            target_mesh.get_editor_property('skeleton'), target_poses, fps)
        report[model] = {'asset': result.get_path_name(), 'duration': result.get_play_length()}
        if not pipeline.EAL.delete_asset(raw.get_path_name()):
            raise RuntimeError('Cannot remove owned temporary Idle retarget: ' + model)
        print('GASP_IDLE_BAKED ' + model + ' ' + result.get_path_name())
    (pipeline.ROOT/'Saved/GameAnimationSample/idle-report.json').write_text(json.dumps(report, indent=2)+'\n')
    print('GASP_IDLE_IMPORT_COMPLETE')


main()
