"""Read-only UE editor asset/layout checks; does not replace rendered playtesting."""
from pathlib import Path
import sys
import unreal
sys.path.insert(0, str(Path(__file__).resolve().parent))
from campaign_scene import MAP_IDS, MATERIALS, scene

TAG = unreal.Name('PACI1_Campaign_Generated')
ROOT = '/Game/Campaign'


def check(condition, message):
    if not condition:
        raise RuntimeError(message)


def main():
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    mode = unreal.load_class(None, '/Script/PACI1.CampaignGameMode')
    check(mode, 'Missing CampaignGameMode')
    for material in MATERIALS:
        check(isinstance(unreal.load_asset(ROOT + '/Materials/M_' + material), unreal.Material), 'Missing material ' + material)
    for name in MAP_IDS:
        check(levels.load_level(ROOT + '/Maps/' + name), 'Cannot load ' + name)
        world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
        check(world.get_world_settings().get_editor_property('default_game_mode') == mode, name + ': wrong game mode')
        all_actors = actors.get_all_level_actors()
        owned = [a for a in all_actors if TAG in a.tags]
        data = scene(name)
        starts = [a for a in all_actors if isinstance(a, unreal.PlayerStart)]
        check(len(starts) == 1, name + ': expected exactly one PlayerStart')
        check((starts[0].get_actor_location() - unreal.Vector(*data['start'])).length() < .1, name + ': PlayerStart location')
        for label, pos in data['markers'].items():
            targets = [a for a in all_actors if isinstance(a, unreal.TargetPoint) and unreal.Name(label) in a.tags]
            check(len(targets) == 1, name + ': expected tagged ' + label)
            check(TAG in targets[0].tags, name + ': missing marker ownership')
            check((targets[0].get_actor_location() - unreal.Vector(*pos)).length() < .1, name + ': wrong marker location')
        meshes = [a for a in owned if isinstance(a, unreal.StaticMeshActor)]
        check(len(meshes) == len(data['meshes']), name + ': generated mesh count mismatch')
        by_label = {a.get_actor_label(): a for a in all_actors}
        for part in data['meshes']:
            actor = by_label.get(part['label'])
            check(actor is not None and TAG in actor.tags, name + ': unowned/missing ' + part['label'])
            check(unreal.Name(part['label']) in actor.tags, name + ': missing runtime label tag')
            check(actor.static_mesh_component.static_mesh is not None, name + ': missing mesh asset')
            expected_profile = 'BlockAll' if part['collision'] else 'NoCollision'
            check(str(actor.static_mesh_component.get_collision_profile_name()) == expected_profile, name + ': collision profile did not persist: ' + part['label'])
        # Actual capsule size from APacificCharacter. Centre 300 leaves 20cm
        # above z=0 floor; sweep centre and +/-600cm, not merely source bounds.
        # Ignore editor PlayerStart capsule only; all scene geometry participates.
        for y in (-600, 0, 600):
            hit = unreal.SystemLibrary.capsule_trace_single(
                world, unreal.Vector(-1000, y, 300), unreal.Vector(11000, y, 300),
                105, 280, unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, False, starts,
                unreal.DrawDebugTrace.NONE, True)
            check(hit is None, name + ': capsule route obstructed at y=' + str(y) + ' hit=' + str((hit.to_tuple()[9].get_actor_label(), hit.to_tuple()[10].get_collision_enabled(), hit.to_tuple()[10].get_collision_profile_name()) if hit is not None else None))
        unreal.log('CAMPAIGN_VALIDATED: ' + name + ' meshes=' + str(len(meshes)) + ' sweeps=3')
    unreal.log('CAMPAIGN_VALIDATION_COMPLETE: 9 maps, materials, tags, starts and capsule route sweeps')


if __name__ == '__main__':
    main()
