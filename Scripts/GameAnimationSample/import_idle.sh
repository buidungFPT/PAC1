#!/usr/bin/env bash
set -euo pipefail
project_root="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)"
engine_root="${UE_ROOT:-/home/hiepcao/Applications/Unreal_Engine_5.4.4}"
sample_root="${1:-/home/hiepcao/pacific/GameAnimationSample}"
python3 - "$sample_root" "$project_root" <<'PY'
import json
import shutil
import sys
from pathlib import Path
sample, project = map(Path, sys.argv[1:])
if json.loads((sample/'GameAnimationSample.uproject').read_text()).get('EngineAssociation') != '5.4':
    raise SystemExit('A UE 5.4 source is required')
relative = Path('Characters/UEFN_Mannequin/Animations/Idle/M_Neutral_Stand_Idle_Loop.uasset')
source, dest = sample/'Content'/relative, project/'Content'/relative
manifest = project/'Saved/GameAnimationSample/source-files.json'
owned = set(json.loads(manifest.read_text())) if manifest.exists() else set()
if dest.exists() and str(dest) not in owned and dest.read_bytes() != source.read_bytes():
    raise SystemExit('Unrelated asset collision: '+str(dest))
if not dest.exists():
    dest.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(source, dest)
owned.add(str(dest))
manifest.parent.mkdir(parents=True, exist_ok=True)
manifest.write_text(json.dumps(sorted(owned), indent=2)+'\n')
PY
flock "$project_root/Saved/ue-tool.lock" "$engine_root/Engine/Binaries/Linux/UnrealEditor-Cmd" \
    "$project_root/PACI1.uproject" "-ExecutePythonScript=$project_root/Scripts/GameAnimationSample/import_idle.py" \
    -unattended -nullrhi -nosplash -nop4 -stdout -FullStdOutLogOutput -useeventloop=false \
    | tee "$project_root/Saved/GameAnimationSample/import-idle.log"
rg -q 'LogPython: GASP_IDLE_IMPORT_COMPLETE' "$project_root/Saved/GameAnimationSample/import-idle.log"
