#!/usr/bin/env bash
# Import the prepared mechas into Content/Mechs (editor lock shared with build.sh).
set -euo pipefail
project_root="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)"
engine_root="${UE_ROOT:-/home/hiepcao/Applications/Unreal_Engine_5.4.4}"
mkdir -p "$project_root/Saved"
flock "$project_root/Saved/ue-tool.lock" "$engine_root/Engine/Binaries/Linux/UnrealEditor-Cmd" "$project_root/PACI1.uproject" "-ExecutePythonScript=$project_root/Scripts/MechImport/import_mechs.py" -unattended -nullrhi -nosplash -nop4 -stdout -FullStdOutLogOutput
