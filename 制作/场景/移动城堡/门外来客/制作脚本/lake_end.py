"""Second unit at the lake: water surface and the unclipped mountain light dome.
Low flying camera past the near shore."""
import os,sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
import studio
studio.reset('06 · 水面余光',5,38,-.34)
from studio import *
from alpine import lake,WATER
world(ASSETS/'lago_disola/4k-long.hdr',1.49,.364)
lake()
water=D.objects['星湖 · 水面']
# The glacial basin continues beyond the close surface.
box('湖心',(0,-615,WATER-.12),(1800,1250,.024),water.data.materials[0],group='06 冰斗湖与高岸')
for fr in range(1,121):
 t=(fr-1)/120.
 cam(fr,(3.+4.12*t,-66.-24.3*t,1.83+t*4.6),(13.+8.61*t,-135.-28.*t,2.48+8.41*t),34.+2.1*t,39.,8.,.21-.38*t,.987)
save(frame=63)
