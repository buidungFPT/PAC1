#!/usr/bin/env bash
set -euo pipefail
project_root="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
engine_root="${UE_ROOT:-/home/hiepcao/Applications/Unreal_Engine_5.4.4}"
mkdir -p "$project_root/Saved/Campaign"
import_log="$project_root/Saved/Campaign/import.log"
"$engine_root/Engine/Binaries/Linux/UnrealEditor-Cmd" "$project_root/PACI1.uproject" "-ExecutePythonScript=$project_root/Scripts/create_campaign_content.py" -useeventloop=false -ddc=NoZenLocalFallback "-LocalDataCachePath=$project_root/Saved/Campaign/DDC" -unattended -nullrhi -nosplash -nop4 -stdout -FullStdOutLogOutput "$@" "-abslog=$import_log"

python3 - "$import_log" <<'PYLOG'
import sys
from pathlib import Path
log = Path(sys.argv[1]).read_text()
if ('LogPython: Error' in log or 'Traceback' in log or
        log.count('CAMPAIGN_MAP_SAVED:') != 9 or
        'CAMPAIGN_CONTENT_COMPLETE:' not in log):
    sys.exit('Campaign import failed or incomplete; inspect ' + sys.argv[1])
print('Campaign import verified: 9 maps; log: ' + sys.argv[1])
PYLOG
