#!/usr/bin/env bash
set -euo pipefail
project_root="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
engine_root="${UE_ROOT:-/home/hiepcao/Applications/Unreal_Engine_5.4.4}"
verification_dir="$project_root/Saved/Campaign/Verification"
mkdir -p "$verification_dir"
editor_args=("$project_root/PACI1.uproject" -unattended -nullrhi -nosound -nosplash -nop4 -useeventloop=false -ddc=NoZenLocalFallback "-LocalDataCachePath=$project_root/Saved/Campaign/DDC" -stdout -FullStdOutLogOutput)
"$engine_root/Engine/Binaries/Linux/UnrealEditor-Cmd" "${editor_args[@]}" "-ExecutePythonScript=$project_root/Scripts/verify_campaign_content.py" "-abslog=$verification_dir/content.log" > "$verification_dir/content-console.log" 2>&1
python3 - "$verification_dir/content.log" <<'PY'
import sys
from pathlib import Path
text = Path(sys.argv[1]).read_text()
assert 'LogPython: Error' not in text and 'Traceback' not in text, sys.argv[1]
assert text.count('CAMPAIGN_VALIDATED: ') == 9 and 'CAMPAIGN_VALIDATION_COMPLETE:' in text, sys.argv[1]
print('UE campaign content: 9 maps validated')
PY
runtime_status=0
"$engine_root/Engine/Binaries/Linux/UnrealEditor-Cmd" "${editor_args[@]}" '-ExecCmds=Automation RunTests PACI1.Campaign.RuntimeProgression' '-TestExit=Automation Test Queue Empty' "-abslog=$verification_dir/runtime.log" > "$verification_dir/runtime-console.log" 2>&1 || runtime_status=$?
# Linux TestExit requests a forced exit (status 1); require the actual success and queue-exit markers.
python3 - "$verification_dir/runtime.log" "$runtime_status" <<'PY'
import sys
from pathlib import Path
text = Path(sys.argv[1]).read_text()
assert int(sys.argv[2]) in (0, 1), 'Unreal process failed: ' + sys.argv[2]
assert '**** TestExit: Automation Test Queue Empty ****' in text, sys.argv[1]
assert 'Test Completed. Result={Success} Name={RuntimeProgression}' in text, sys.argv[1]
assert 'Result={Fail}' not in text and 'Fatal error!' not in text, sys.argv[1]
print('UE campaign runtime progression: passed')
PY
