"""Run with UE 5.4 PythonScript commandlet; creates missing prototype assets only."""
import unreal

material_path = '/Game/KaijuPrototype/Materials/M_Prototype'
if not unreal.EditorAssetLibrary.does_asset_exist(material_path):
    material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        'M_Prototype', '/Game/KaijuPrototype/Materials', unreal.Material, unreal.MaterialFactoryNew())
    tint = unreal.MaterialEditingLibrary.create_material_expression(material, unreal.MaterialExpressionVectorParameter, -400, 0)
    tint.set_editor_property('parameter_name', 'Tint')
    tint.set_editor_property('default_value', unreal.LinearColor(.1, .3, .4, 1))
    unreal.MaterialEditingLibrary.connect_material_property(tint, '', unreal.MaterialProperty.MP_BASE_COLOR)
    glow = unreal.MaterialEditingLibrary.create_material_expression(material, unreal.MaterialExpressionMultiply, -180, 160)
    glow.set_editor_property('const_b', .13)
    unreal.MaterialEditingLibrary.connect_material_expressions(tint, '', glow, 'A')
    unreal.MaterialEditingLibrary.connect_material_property(glow, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    rough = unreal.MaterialEditingLibrary.create_material_expression(material, unreal.MaterialExpressionConstant, -180, 320)
    rough.set_editor_property('r', .7)
    unreal.MaterialEditingLibrary.connect_material_property(rough, '', unreal.MaterialProperty.MP_ROUGHNESS)
    unreal.MaterialEditingLibrary.recompile_material(material)
    unreal.EditorAssetLibrary.save_loaded_asset(material)

map_path = '/Game/KaijuPrototype/Maps/KaijuArena'
if not unreal.EditorAssetLibrary.does_asset_exist(map_path):
    level = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    if not level.new_level(map_path):
        raise RuntimeError('Could not create KaijuArena')
    start = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).spawn_actor_from_class(
        unreal.PlayerStart, unreal.Vector(-700, 0, 225))
    if not start:
        raise RuntimeError('Could not create PlayerStart')
    if not level.save_current_level():
        raise RuntimeError('Could not save KaijuArena')
level = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
if not level.load_level(map_path):
    raise RuntimeError('Could not load KaijuArena')
mode = unreal.load_class(None, '/Script/PACI1.DuelGameMode')
if not mode:
    raise RuntimeError('Build PACI1Editor before assigning the arena game mode')
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
world.get_world_settings().set_editor_property('default_game_mode', mode)
if not level.save_current_level():
    raise RuntimeError('Could not save arena game mode')
unreal.log('PACI1: prototype assets ready')
