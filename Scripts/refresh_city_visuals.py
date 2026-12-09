"""Refresh city environment assets only; run with UnrealEditor-Cmd Python."""
from pathlib import Path
import re
import sys
import unreal

sys.path.insert(0, str(Path(__file__).resolve().parent))
from create_content import create_material, create_map, require
from create_campaign_content import materials, create_map as create_campaign_map
from campaign_scene import MAP_IDS, MATERIALS


def main():
    requested = re.search(r'(?:^|\s)-CityMap=(\w+)', unreal.SystemLibrary.get_command_line())
    selected = requested.group(1) if requested else None
    if selected is not None and selected not in MAP_IDS[:-2]:
        raise ValueError('Unknown city map: ' + selected)
    # Keep the existing robot/weapon M_Blue/M_Dark and campaign Creature intact.
    for name, spec in MATERIALS.items():
        if name.startswith('City'):
            create_material('M_' + name, *spec)
    create_material('M_CityRoad', (.11, .14, .18), 0, .88)
    if selected is None:
        create_map()
    mats = materials({name for name in MATERIALS if name.startswith('City')})
    mode = require(unreal.load_class(None, '/Script/PACI1.CampaignGameMode'), 'Campaign mode missing')
    count = 0
    for name in MAP_IDS:
        if name not in ('TidegateTrench', 'Undervault') and (selected is None or name == selected):
            create_campaign_map(name, mode, mats)
            count += 1
    unreal.log('CITY_COLOR_REFRESH_COMPLETE: default arena materials and %d city maps saved' % count)


if __name__ == '__main__':
    main()
