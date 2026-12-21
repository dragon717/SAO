import runpy
from pathlib import Path
p=Path(__file__).resolve()
for script in [p.parent/'build_finish.py',p.parents[1]/'Water/build.py']:
    runpy.run_path(str(script),run_name='__main__')
