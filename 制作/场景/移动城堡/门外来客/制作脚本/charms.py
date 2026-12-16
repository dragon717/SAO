from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
import studio
studio.reset('04 · 藏在星盘后',9.5,50,-.62)
from musicroom import *
world(ASSETS/'alps_field/4k-long.hdr',.612,1.143)
moon()
amulet()
treasure()
upper_light()
keylines()
save(frame=107)
