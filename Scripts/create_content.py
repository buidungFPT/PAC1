"""Run in UnrealEditor-Cmd with -ExecutePythonScript=<absolute script path>.

Imports original audio, creates generated materials and MechArena. Reruns
update only these generated assets and the labelled spawn; no template maps.
"""
from pathlib import Path
import runpy
import unreal

SCRIPT_DIR = Path(__file__).resolve().parent
MAP_PATH = '/Game/Maps/MechArena'


def require(result, message):
    if not result:
        raise RuntimeError(message)
    return result


def import_audio():
    runpy.run_path(str(SCRIPT_DIR / 'generate_assets.py'), run_name='__main__')
    tasks = []
    for name in ('Step', 'Servo', 'Shot', 'Impact', 'Explosion'):
        task = unreal.AssetImportTask()
        task.set_editor_property('filename', str(SCRIPT_DIR / 'Generated' / (name + '.wav')))
        task.set_editor_property('destination_path', '/Game/Audio')
        task.set_editor_property('destination_name', name)
        task.set_editor_property('automated', True)
        task.set_editor_property('replace_existing', True)
        task.set_editor_property('save', True)
        tasks.append(task)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
    for name in ('Step', 'Servo', 'Shot', 'Impact', 'Explosion'):
        sound = require(unreal.load_asset('/Game/Audio/' + name), 'Audio import failed: ' + name)
        if not isinstance(sound, unreal.SoundWave):
            raise RuntimeError('Expected SoundWave: ' + name)
        sound.set_editor_property('looping', name == 'Servo')
        if name == 'Servo':
            sound.set_editor_property('virtualization_mode', unreal.VirtualizationMode.PLAY_WHEN_SILENT)
        require(unreal.EditorAssetLibrary.save_loaded_asset(sound, False), 'Audio save failed: ' + name)


def create_material(name, color, metallic, roughness, emission=0.0):
    path = '/Game/Materials/' + name
    material = unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else None
    if material is None:
        material = require(unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            name, '/Game/Materials', unreal.Material, unreal.MaterialFactoryNew()), 'Cannot create ' + path)
    if not isinstance(material, unreal.Material):
        raise RuntimeError('Expected Material: ' + path)
    editing = unreal.MaterialEditingLibrary
    editing.delete_all_material_expressions(material)
    base = editing.create_material_expression(material, unreal.MaterialExpressionConstant3Vector, -400, 0)
    base.set_editor_property('constant', unreal.LinearColor(*color, 1.0))
    require(editing.connect_material_property(base, '', unreal.MaterialProperty.MP_BASE_COLOR), 'Base color connection failed')
    for value, prop, y in ((metallic, unreal.MaterialProperty.MP_METALLIC, 150),
                           (roughness, unreal.MaterialProperty.MP_ROUGHNESS, 250)):
        node = editing.create_material_expression(material, unreal.MaterialExpressionConstant, -400, y)
        node.set_editor_property('r', value)
        require(editing.connect_material_property(node, '', prop), 'Material property connection failed')
    if emission:
        glow = editing.create_material_expression(material, unreal.MaterialExpressionConstant3Vector, -400, 350)
        glow.set_editor_property('constant', unreal.LinearColor(*(channel * emission for channel in color), 1.0))
        require(editing.connect_material_property(glow, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR), 'Emission connection failed')
    editing.recompile_material(material)
    require(unreal.EditorAssetLibrary.save_loaded_asset(material, False), 'Material save failed: ' + path)


def create_map():
    mode = require(unreal.load_class(None, '/Script/PACI1.PacificGameMode'),
                   'Build PACI1Editor before creating content: native PacificGameMode was not found')
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    if unreal.EditorAssetLibrary.does_asset_exist(MAP_PATH):
        require(levels.load_level(MAP_PATH), 'Cannot load ' + MAP_PATH)
    else:
        require(levels.new_level(MAP_PATH), 'Cannot create ' + MAP_PATH)
    world = require(unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world(), 'No editor world')
    world.get_world_settings().set_editor_property('default_game_mode', mode)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    starts = [actor for actor in actors.get_all_level_actors()
              if isinstance(actor, unreal.PlayerStart) and actor.get_actor_label() == 'MechPlayerStart']
    if not starts:
        starts = [require(actors.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(-1000, 0, 320)),
                          'Cannot create PlayerStart')]
        starts[0].set_actor_label('MechPlayerStart')
    starts[0].set_actor_location(unreal.Vector(-1000, 0, 320), False, False)
    starts[0].set_actor_rotation(unreal.Rotator(0, 0, 0), False)
    # A sky and soft rear fill keep the placeholder readable from the shoulder camera.
    labels = {actor.get_actor_label() for actor in actors.get_all_level_actors()}
    if 'MechSkyAtmosphere' not in labels:
        sky = require(actors.spawn_actor_from_class(unreal.SkyAtmosphere, unreal.Vector(0, 0, 0)), 'Cannot create sky')
        sky.set_actor_label('MechSkyAtmosphere')
    if 'MechCameraFill' not in labels:
        fill = require(actors.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 2000),
                       unreal.Rotator(-30, 150, 0)), 'Cannot create fill light')
        fill.set_actor_label('MechCameraFill')
        fill.light_component.set_mobility(unreal.ComponentMobility.MOVABLE)
        fill.light_component.set_editor_property('intensity', 1.2)
        fill.light_component.set_editor_property('cast_shadows', False)
    require(levels.save_current_level(), 'Cannot save ' + MAP_PATH)


def main():
    import_audio()
    for spec in (('M_Dark', (.025, .04, .055), .7, .48, 0),
                 ('M_Blue', (.045, .16, .25), .72, .36, 0),
                 ('M_Amber', (1.0, .34, .025), .4, .4, .3),
                 ('M_Teal', (.015, .8, .72), .2, .3, 2.5),
                 ('M_Tracer', (1.0, .48, .07), 0, .4, 7.0)):
        create_material(*spec)
    create_map()
    unreal.log('MECH_CONTENT_COMPLETE: 5 SoundWaves, 5 materials, ' + MAP_PATH)


if __name__ == '__main__':
    main()
