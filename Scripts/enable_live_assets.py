"""Enable UE's native source-file reimport in this running Editor.

Run from the Editor console with: py "<project>/Scripts/enable_live_assets.py"
Also loaded on subsequent Editor launches via Content/Python/init_unreal.py.
"""
from pathlib import Path
import unreal


def enable():
    root = Path(__file__).resolve().parents[1]
    settings_class = unreal.load_class(None, '/Script/UnrealEd.EditorLoadingSavingSettings')
    settings = unreal.get_default_object(settings_class)
    settings.set_editor_property('bMonitorContentDirectories', True)
    settings.set_editor_property('AutoReimportThreshold', 2.0)
    settings.set_editor_property('bAutoCreateAssets', True)
    settings.set_editor_property('bAutoDeleteAssets', False)
    settings.set_editor_property('bPromptBeforeAutoImporting', False)
    directories = list(settings.get_editor_property('AutoReimportDirectorySettings'))
    # Keep user-defined watches. Source assets without a mount point only
    # reimport existing assets: never bulk-import the downloaded source tree.
    for source, mount in (('/Game/', ''), (str(root / 'Scripts/Generated'), '/Game/Audio/'),
                          (str(root / 'AssetSources'), '')):
        if any(d.get_editor_property('SourceDirectory') == source for d in directories):
            continue
        entry = directories[0].copy()
        entry.set_editor_property('SourceDirectory', source)
        entry.set_editor_property('MountPoint', mount)
        directories.append(entry)
    settings.set_editor_property('AutoReimportDirectorySettings', directories)
    unreal.AssetRegistryHelpers.get_asset_registry().scan_paths_synchronous(['/Game'], True)
    unreal.log('PACI_LIVE_ASSETS_READY: native auto-reimport enabled (2 second debounce)')


if __name__ == '__main__':
    enable()
