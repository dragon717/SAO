"""Through the high fanlight. One uninterrupted twenty-second run from
the bedroom to the flower slope and the glacial lake."""
import os,sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
import studio
studio.reset('05 · 星之湖',20,26,-.07)
from studio import *
from cabin import ROOM,weather_models
from alpine import *
from wilds import hills
def threshold():
 items=loadset(ROOM,['UpperWalls','Casings','WallCords','Attic','Scholar','MovePage0','MovePage1','MoonCabinet','MoveCurtain4L','MoveCurtain4R'],'01 风窗')
 weather_models(items)
 # A real clear light between two existing wooden mullions.
 print('Gate = .940, -5.150, 5.440',flush=True)
 light('桌边 · 余温',(.42,-3.559,5.731),None,7.4,'ffb068',.241,'POINT')
 light('室内 · 窗口反射',(-.674,-2.944,5.678),(.56,-5.17,5.1),13.,'ffe0a3',1.45)
def sky():
 # Use the photographed alpine sky for both reflections and illumination.
 # A live reflecting lake and real foreground slopes replace its frozen floor.
 world(ASSETS/'lago_disola/4k-long.hdr',1.59,.398)
 sun=light('薄日',(-18,-26,28),(0,-16,0),1.48,'ffecd2',.159,'SUN')
 S.cycles.transparent_max_bounces=8
 S.cycles.volume_step_rate=4
def rail():
 cut('一线风 · 星湖',1,True)
 # Centre the measured 0.8 m clear pane at the exact crossing and find
 # the closest flower by its planted position, without retiming the lift.
 PATH=[(0.,.338,-2.742,5.092, 1.03,-5.228,5.343,34.,2.38,4.2,-1.11),
 (.998,.634,-3.664,5.283, .978,-5.432,5.383,30.,1.65,4.67,-.43),
 (1.763,.852,-4.534,5.374, .97,-5.834,5.406,26.,1.41,5.54,.28),
 (2.231,.917,-5.148,5.438, .941,-6.876,5.44,24.,8.8,6.24,.34),
 (3.411,.798,-7.711,5.124, .14,-18.92,2.34,23.,18.,7.68,.66),
 (4.868,.1,-11.614,3.157, -.86,-20.37,1.386,24.,10.2,7.16,-.23),
 (6.214,-.493,-15.02,1.87, -1.19,-19.59,1.2,26.,5.1,6.65,-1.2),
 (7.74,-.961,-17.85,1.21, -1.03,-19.763,1.001,32.,1.863,4.01,-1.44),
 (8.61,-1.053,-18.954,1.206, -1.123,-19.746,.96,39.,.696,4.32,-.243),
 (9.513,-1.172,-20.67,1.05, -1.115,-23.25,1.16,29.,1.994,4.6,.62),
 (10.47,-1.092,-23.45,1.004, -.62,-27.82,1.227,25.,3.05,4.49,.932),
 (11.747,-.384,-28.393,1.06, .051,-34.66,1.9,24.86,5.243,5.391,.545),
 (13.206,.695,-34.61,2.823, 1.784,-48.33,1.66,25.61,14.761,6.842,-.24),
 (15.443,2.923,-44.614,5.718, 7.05,-73.19,.993,26.7,28.9,7.861,-1.1),
 (17.591,5.471,-55.472,9.406, 10.18,-101.61,2.497,27.946,51.,8.642,-.46),
 (20.3,8.061,-66.74,12.73, 15.17,-121.06,4.996,28.864,74.,9.13,.23)]
 print('Hero flower',xyz(-1.14,14.481,.619))
 for f in range(1,481):
  t=(f-1)/24;q=inter(t,PATH)
  if t>4.4:
   x,d=q[0],-q[1]-5.15
   ground=g(x,d)
   # A camera undersling cannot sweep through the crest.
   base=ground+mix(.818,.968,smooth(9.54,11.431,t))
   q[2]=.5*(q[2]+base+sqrt((q[2]-base)**2+.007))
   if t<10.37:
    target=V(xyz(-1.14,14.481,.617))
    w=smooth(6.317,8.507,t)*(1.-smooth(8.632,9.088,t))
    q[5]=mix(q[5],target.z,w)
    q[7]=mix(q[7],(V(q[:3])-target).length,w)
  cam(f,q[:3],q[3:6],q[6],float(q[7]),float(q[8]),q[9],.58+1.068*smooth(2.7,5.14,t))
 for f,val in [(1,.168),(37,.297),(53,.34),(66,.166),(109,-.372),(168,-.231),(258,-.273),(376,-.484),(480,-.57)]:
  S.view_settings.exposure=val;S.view_settings.keyframe_insert('exposure',frame=f)
 for f,n in [(54,'过窗'),(206,'红花'),(322,'走出花丛'),(433,'星湖')]:S.timeline_markers.new(n,frame=f)
sky();threshold();earth();lake()
if not os.getenv('CLEAR_PASS'):
 forest();carpet();flowers()
rail();save(frame=306)

