#!/usr/bin/env bash
set -euo pipefail
project_root="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
engine_root="${UE_ROOT:-/home/hiepcao/Applications/Unreal_Engine_5.4.4}"
exec "$engine_root/Engine/Binaries/Linux/UnrealEditor-Cmd" "$project_root/PACI1.uproject" "-ExecutePythonScript=$project_root/Scripts/create_content.py" -unattended -nullrhi -nosplash -nop4 -stdout -FullStdOutLogOutput "$@"
