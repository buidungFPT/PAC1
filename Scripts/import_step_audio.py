"""Replace only the generated footstep asset; leave maps/other sounds alone."""
from pathlib import Path
import unreal

source = Path(__file__).resolve().parent / 'Generated/Step.wav'
task = unreal.AssetImportTask()
task.set_editor_property('filename', str(source))
task.set_editor_property('destination_path', '/Game/Audio')
task.set_editor_property('destination_name', 'Step')
task.set_editor_property('automated', True)
task.set_editor_property('replace_existing', True)
task.set_editor_property('save', True)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
sound = unreal.load_asset('/Game/Audio/Step')
if not isinstance(sound, unreal.SoundWave):
    raise RuntimeError('Footstep import did not produce SoundWave')
sound.set_editor_property('looping', False)
if not unreal.EditorAssetLibrary.save_loaded_asset(sound, False):
    raise RuntimeError('Could not save footstep')
unreal.log('HEAVY_STEP_IMPORT_OK')
