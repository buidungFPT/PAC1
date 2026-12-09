#!/usr/bin/env bash
set -euo pipefail
project_root="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
engine_root="${UE_ROOT:-/home/hiepcao/Applications/Unreal_Engine_5.4.4}"
verification_dir="$project_root/Saved/Campaign/Verification"
mkdir -p "$verification_dir"
for test_name in control_model jaeger_motion campaign_rules; do
  c++ -std=c++17 -Wall -Wextra -Werror -pedantic "$project_root/Tests/${test_name}_test.cpp" -o "$verification_dir/$test_name"
  "$verification_dir/$test_name"
done
python3 -m unittest discover -s "$project_root/Tests" -p test_campaign_scene.py
# Calling bundled dotnet directly avoids modifying the installed engine's runtime permissions.
export DOTNET_CLI_HOME="$verification_dir/Dotnet"
export DOTNET_SYSTEM_GLOBALIZATION_INVARIANT=1
export XDG_CONFIG_HOME="${XDG_CONFIG_HOME:-$verification_dir/Config}"
exec "$engine_root/Engine/Binaries/ThirdParty/DotNet/6.0.302/linux/dotnet" \
  "$engine_root/Engine/Binaries/DotNET/UnrealBuildTool/UnrealBuildTool.dll" \
  PACI1Editor Linux Development "-Project=$project_root/PACI1.uproject" -WaitMutex -NoHotReload -DisableUnity "-Log=$verification_dir/build.log" "$@"
