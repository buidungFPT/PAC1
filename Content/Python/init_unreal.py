"""Project Editor startup: enable native asset reimport without a C++ plugin."""
from pathlib import Path
import runpy
import unreal

script = Path(unreal.Paths.project_dir()).resolve() / 'Scripts/enable_live_assets.py'
runpy.run_path(str(script), run_name='__main__')
