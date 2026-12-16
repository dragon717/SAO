"""Tracking photography of the existing workshop. +X is direction of travel."""
from pathlib import Path
import os,sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
import studio
TEST=int(os.getenv('CART_TEST',0))
name='02 · 山脊上的脚步'
studio.reset(name,30 if not TEST else 2,32,.04)
from studio import *
from chassis import *
from wilds import *
def setup():
 bg=world(ASSETS/'fouriesburg_mountain_cloudy/2k.hdr',1.22,1.18);weather(bg)
 if TEST:
  light('高地日光',(-8.,22.,6.1),(0,0,0),5.85,'ffcc91',.103,'SUN')
  grid('湿地',*trial(),aged('试片 · 地','765a40',0,.7,'brown_mud_rocks_01',.45))
 else:moor()
 S.view_settings.exposure=-.73
 light('云层反射 · 壳侧',(10,-14,23),(3,17,8),12100,'ffe1c3',18,height=13)
 light('天隙 · 尾缘',(-15,26,21),(1,16,6),8920,'c8d9fd',11,height=8)
 light('贴地反光',(6,4,1.1),(-1,16,3.5),1240,'f7c998',7.2,height=3.8)
def trial():
 x,y=np.meshgrid(np.linspace(-46,50,126),np.linspace(-28,58,116));return x,y,zmap(x,y)
def examine():
 for f in range(1,S.frame_end+1):
  t=(f-1)/FPS;mid=track(t+6.)
  if f<9:cam(f,mid+V((19,-31,5)),mid+V((0,0,9.04)),26,35.,5.6)
  elif f<17:cam(f,mid+V((16,26,5)),mid+V((0,0,9.04)),23,31.,5.6)
  elif f<25:cam(f,mid+V((9.3,-9.7,1.2)),mid+V((.8,0,3.1)),25,9.,7.1)
  elif f<33:cam(f,mid+V((11.21,-6.4,7.34)),mid+V((5.51,0,6.93)),29,7.6,5.6)
  elif f<41:cam(f,mid+V((2.6,-9.57,6.03)),mid+V((.5,-3.56,5.16)),32,5.,4.)
  else:cam(f,mid+V((-11.,-13.,23.)),mid+V((-1.67,0,13.38)),26,16.,6.)
setup()
hub,parts,falls=build(S.frame_end,6. if TEST else 0.)
if not TEST:
 footprint(falls);far_plate()
if not os.getenv('NO_WORKS'):
 from machinery import transmission,baffle,luminaires,billboard
 transmission(hub,6. if TEST else 0.)
 baffle(hub,parts['Cowling'])
 luminaires(hub,parts);billboard(hub,parts)
if os.getenv('AIR'):
 from effluvia import atmosphere,whistle
 atmosphere(6. if TEST else 0.,falls)
 whistle(hub,6. if TEST else 0.)
if TEST:examine()
else:
 from railway import outside
 outside(falls)
save(frame=6 if TEST else 276)
