#!/usr/bin/env bash
set -euo pipefail
project_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
engine_dir="${PACI1_ENGINE_ROOT:-/home/hiepcao/Applications/Unreal_Engine_5.4.4}"
exec "$engine_dir/Engine/Binaries/Linux/UnrealEditor" "$project_dir/PACI1.uproject" \
  '/Game/KaijuPrototype/Maps/KaijuArena?game=/Script/PACI1.DuelGameMode' \
  -game -windowed -ResX=1280 -ResY=720 -nosplash "$@"
