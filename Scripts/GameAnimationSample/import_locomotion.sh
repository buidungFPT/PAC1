#!/usr/bin/env bash
set -euo pipefail
project_root="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)"
engine_root="${UE_ROOT:-/home/hiepcao/Applications/Unreal_Engine_5.4.4}"
sample_root="${1:-/home/hiepcao/pacific/GameAnimationSample}"
mkdir -p "$project_root/Saved/GameAnimationSample"
python3 - "$sample_root" "$project_root" <<'PY'
import json
import shutil
import sys
from pathlib import Path

sample, project = map(Path, sys.argv[1:])
descriptor = json.loads((sample / 'GameAnimationSample.uproject').read_text())
if descriptor.get('EngineAssociation') != '5.4':
    raise SystemExit('A UE 5.4 sample is required; newer packages cannot be loaded by UE 5.4.')
relative = Path('Characters/UEFN_Mannequin')
source = sample / 'Content' / relative
files = [p for folder in ['Meshes', 'Materials', 'Textures'] for p in (source / folder).rglob('*.uasset')]
files += [source / 'Animations' / role / f'M_Neutral_{role}_Loop_F.uasset' for role in ['Walk', 'Run']]
manifest = project / 'Saved/GameAnimationSample/source-files.json'
owned = set(json.loads(manifest.read_text())) if manifest.exists() else set()
for path in files:
    dest = project / 'Content' / relative / path.relative_to(source)
    if dest.exists() and str(dest) not in owned and dest.read_bytes() != path.read_bytes():
        raise SystemExit(f'Unrelated asset collision: {dest}')
    if not dest.exists():
        dest.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(path, dest)
    owned.add(str(dest))
manifest.write_text(json.dumps(sorted(owned), indent=2) + '\n')
PY
flock "$project_root/Saved/ue-tool.lock" "$engine_root/Engine/Binaries/Linux/UnrealEditor-Cmd" \
    "$project_root/PACI1.uproject" "-ExecutePythonScript=$project_root/Scripts/GameAnimationSample/import_locomotion.py" \
    -unattended -nullrhi -nosplash -nop4 -stdout -FullStdOutLogOutput \
    | tee "$project_root/Saved/GameAnimationSample/import-editor.log"
# ExecutePythonScript may exit 0 even when Python raises. Require our end marker.
rg -q 'LogPython: GASP_IMPORT_COMPLETE' "$project_root/Saved/GameAnimationSample/import-editor.log"
