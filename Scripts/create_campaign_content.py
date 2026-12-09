"""UE5 editor importer. Updates only actors tagged PACI1_Campaign_Generated."""
from pathlib import Path
import re
import sys
import unreal
sys.path.insert(0, str(Path(__file__).resolve().parent))
from campaign_scene import MAP_IDS, MATERIALS, scene

ROOT = '/Game/Campaign'
TAG = 'PACI1_Campaign_Generated'


def require(value, message):
    if not value:
        raise RuntimeError(message)
    return value


def materials(names=None):
    """Rebuild selected names; load the remaining materials without modifying them."""
    result = {}
    edit = unreal.MaterialEditingLibrary
    for name, (color, metallic, roughness, emission) in MATERIALS.items():
        asset_name = 'M_' + name
        path = ROOT + '/Materials/' + asset_name
        mat = unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else None
        if names is not None and name not in names:
            result[name] = require(mat, 'Missing unchanged material: ' + path)
            continue
        if mat is None:
            mat = require(unreal.AssetToolsHelpers.get_asset_tools().create_asset(
                asset_name, ROOT + '/Materials', unreal.Material, unreal.MaterialFactoryNew()), path)
        edit.delete_all_material_expressions(mat)
        for value, prop, offset in ((color, unreal.MaterialProperty.MP_BASE_COLOR, 0),
                                    (tuple(c * emission for c in color), unreal.MaterialProperty.MP_EMISSIVE_COLOR, 100)):
            if name == 'Creature':
                node = edit.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, -350, offset)
                node.set_editor_property('parameter_name', 'Tint')
                node.set_editor_property('default_value', unreal.LinearColor(*color, 1))
                if prop == unreal.MaterialProperty.MP_EMISSIVE_COLOR:
                    multiply = edit.create_material_expression(mat, unreal.MaterialExpressionMultiply, -100, offset)
                    multiply.set_editor_property('const_b', emission)
                    require(edit.connect_material_expressions(node, '', multiply, 'A'), 'Tint emission failed')
                    node = multiply
            else:
                node = edit.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -350, offset)
                node.set_editor_property('constant', unreal.LinearColor(*value, 1))
            require(edit.connect_material_property(node, '', prop), 'Material connection failed')
        for value, prop, offset in ((metallic, unreal.MaterialProperty.MP_METALLIC, 200), (roughness, unreal.MaterialProperty.MP_ROUGHNESS, 300)):
            node = edit.create_material_expression(mat, unreal.MaterialExpressionConstant, -350, offset)
            node.set_editor_property('r', value)
            require(edit.connect_material_property(node, '', prop), 'Material connection failed')
        edit.recompile_material(mat)
        require(unreal.EditorAssetLibrary.save_loaded_asset(mat, False), 'Save material failed: ' + path)
        result[name] = mat
    return result


def create_map(name, mode, mats):
    data = scene(name)
    path = ROOT + '/Maps/' + name
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        require(levels.load_level(path), 'Cannot load ' + path)
    else:
        require(levels.new_level(path), 'Cannot create ' + path)
    for actor in actors.get_all_level_actors():
        if unreal.Name(TAG) in actor.tags:
            require(actors.destroy_actor(actor), 'Cannot remove generated actor')
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    world.get_world_settings().set_editor_property('default_game_mode', mode)

    def spawn(cls, label, location=(0, 0, 0), rotation=(0, 0, 0)):
        actor = require(actors.spawn_actor_from_class(cls, unreal.Vector(*location), unreal.Rotator(*rotation)), 'Cannot spawn ' + label)
        actor.set_actor_label(label)
        actor.set_editor_property('tags', [unreal.Name(TAG), unreal.Name(label)])
        return actor

    for part in data['meshes']:
        actor = spawn(unreal.StaticMeshActor, part['label'], part['location'], part['rotation'])
        comp = actor.static_mesh_component
        comp.set_static_mesh(require(unreal.load_asset('/Engine/BasicShapes/' + part['shape']), 'Missing engine primitive'))
        comp.set_material(0, mats[part['material']])
        comp.set_collision_profile_name('BlockAll' if part['collision'] else 'NoCollision')
        comp.set_collision_enabled(unreal.CollisionEnabled.QUERY_AND_PHYSICS if part['collision'] else unreal.CollisionEnabled.NO_COLLISION)
        actor.set_actor_scale3d(unreal.Vector(*(axis / 100 for axis in part['size'])))
    spawn(unreal.PlayerStart, 'CampaignPlayerStart', data['start'])
    for label, pos in data['markers'].items():
        spawn(unreal.TargetPoint, label, pos)
    spawn(unreal.CameraActor, 'CP_InspectionOverview', (-3200, -5500, 4200), (-20, 30, 0))
    spawn(unreal.CameraActor, 'CP_InspectionGate', (4000, -2500, 1800), (-8, 40, 0))
    sun = spawn(unreal.DirectionalLight, 'CampaignKeyLight', (0, 0, 4000), (-35, -30, 0))
    sun.light_component.set_mobility(unreal.ComponentMobility.MOVABLE)
    sun.light_component.set_editor_property('intensity', data['key_intensity'])
    sun.light_component.set_editor_property('light_color', unreal.Color(95, 165, 205, 255) if data['underwater'] else unreal.Color(255, 225, 190, 255))
    fill = spawn(unreal.DirectionalLight, 'CampaignFillLight', (0, 0, 2000), (-25, 150, 0))
    fill.light_component.set_mobility(unreal.ComponentMobility.MOVABLE)
    fill.light_component.set_editor_property('intensity', data['fill_intensity'])
    fill.light_component.set_editor_property('cast_shadows', False)
    if not data['underwater']:
        sun.light_component.set_editor_property('atmosphere_sun_light', True)
        spawn(unreal.SkyAtmosphere, 'CampaignAtmosphere')
        sky = spawn(unreal.SkyLight, 'CampaignSkyAmbient')
        sky.light_component.set_mobility(unreal.ComponentMobility.MOVABLE)
        sky.light_component.set_editor_property('intensity', 1.2)
        sky.light_component.set_editor_property('real_time_capture', True)
        sky.light_component.set_editor_property('lower_hemisphere_is_black', False)
        fill.light_component.set_editor_property('light_color', unreal.Color(175, 210, 255, 255))
    fog = spawn(unreal.ExponentialHeightFog, 'CampaignFog')
    fog.component.set_editor_property('fog_density', data['fog_density'])
    fog.component.set_fog_inscattering_color(unreal.LinearColor(*data['fog_color'], 1))
    fog.component.set_volumetric_fog(False)
    if data['underwater']:
        light = spawn(unreal.PointLight, 'TidegateLocalLight', (7000, 0, 1400))
        light.point_light_component.set_mobility(unreal.ComponentMobility.MOVABLE)
        light.point_light_component.set_editor_property('intensity', 160000)
        light.point_light_component.set_editor_property('attenuation_radius', 5000)
        light.point_light_component.set_editor_property('cast_shadows', False)
    require(levels.save_current_level(), 'Save failed: ' + path)
    unreal.log('CAMPAIGN_MAP_SAVED: ' + path)


def main():
    mode = require(unreal.load_class(None, '/Script/PACI1.CampaignGameMode'),
                   'CampaignGameMode missing. Build PACI1Editor with Scripts/build.sh first; campaign cannot use the training mode.')
    mats = materials()
    # Optional batching (-CampaignMaps=A,B): the headless editor can crash after many spawned actors.
    requested = re.search(r'(?:^|\s)-CampaignMaps=([\w,]+)', unreal.SystemLibrary.get_command_line())
    names = requested.group(1).split(',') if requested else list(MAP_IDS)
    for name in names:
        if name not in MAP_IDS:
            raise ValueError('Unknown campaign map: ' + name)
        create_map(name, mode, mats)
    unreal.log('CAMPAIGN_CONTENT_COMPLETE: %d scenic blockouts; prototype art' % len(names))


if __name__ == '__main__':
    main()
