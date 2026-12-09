#!/usr/bin/env bash
set -euo pipefail
project_root="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
engine_root="${UE_ROOT:-/home/hiepcao/Applications/Unreal_Engine_5.4.4}"
campaign_map="${1:-TidegateTrench}"
if (($#)); then shift; fi
case "$campaign_map" in
  LisbonBridge|LagosStreets|BusanArchive|TromsoCoast|ValparaisoBarrier|SingaporePort|SingaporeCity|TidegateTrench|Undervault) ;;
  *) echo "Unknown campaign map: $campaign_map" >&2; exit 2 ;;
esac
if [[ ! -f "$project_root/Content/Campaign/Maps/$campaign_map.umap" ]]; then
  echo 'Campaign map missing; build PACI1Editor then run Scripts/create_campaign_content.sh.' >&2
  exit 1
fi
exec "$engine_root/Engine/Binaries/Linux/UnrealEditor" "$project_root/PACI1.uproject" "/Game/Campaign/Maps/$campaign_map?resume" -game -windowed -ResX=1280 -ResY=720 -log -useeventloop=false -ddc=NoZenLocalFallback "-LocalDataCachePath=$project_root/Saved/Campaign/DDC" "$@"
