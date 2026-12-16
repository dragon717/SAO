import sys,os
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
import studio
studio.reset('01 · 荒野之钥',11,60,-.5)
from studio import *
from lock import dial
mo='01 · 荒野之钥'
S.world.color=(.02,.022,.046)
sweep=world(ASSETS/'fouriesburg_mountain_cloudy/2k.hdr',1.22,1.18)
R=loadset('移动城堡内舱·可动.blend',['MoveEntry'])
door=R['MoveEntry']
print('HINGE',door.matrix_world,flush=True)
door.location=(-.77,0,0);door.rotation_euler=(0,0,0)
wood=aged('包浆 · 胡桃','784628',0,.39,'medieval_wood',(1.35,1.35,.77),.81,.002,.47,.17)
oak=aged('磨旧橡木','9d673a',0,.51,'wood_table_worn',(1.35,1.35,.95),.9,.002,.41,.14)
green=aged('绿漆 · 门扇','295044',.09,.4,'medieval_wood',(1.63,1.63,.86),.73,.003,.4,.19,.14)
dirty=aged('油黑 · 横梁','40281f',0,.48,'medieval_wood',1.6,.83,.003,.6,.19)
brass=aged('搬运留下的黄铜','bd8446',.87,.32,'rusty_metal_02',3.32,.55,.00027,.22,.19)
iron=aged('旧铁 · 门闩','48403c',.87,.47,'rusty_metal_02',3.57,.56,.00042,.28,.2)
for i,m in enumerate(door.data.materials):
 if m.name.startswith('03'):new=brass if i%3 else iron
 elif '1e58' in m.name or '21' in m.name or '22' in m.name or '28' in m.name or '24' in m.name:new=green
 else:new=wood
 door.data.materials[i]=new
for i in range(8):
 x=.77+(i-3.5)*.115
 box('罗盘衬板',(x,-.112,1.707),(.116,.047,1.008),green,.0027,parent=door)
for side in [-1,1]:
 for y,d in [(-.115,.027),(-.131,.012),(-.135,.006)]:
  box('十字榫 · 门筋',(.77+side*.472,y,1.71),(d,.052,1.073),oak if d==.012 else wood,.002,parent=door)
 box('挂锁框 · 镶边',(.77,-.131,1.71+.527*side),(1.009,.044,.053),wood,.008,parent=door)
 box('黄铜角线',(.77,-.152,1.71+.512*side),(.948,.007,.005),brass,.001,parent=door)
 # Washer and hinge pins
 for j in range(6):
  orb('门钉',(.77+side*.469,-.156,1.257+.18*j),(.005,.0038,.005),brass,door,n=12)
for i in range(2):rod('铰链轴',(-.77,.028,.18+i*1.855),(-.77,.028,.455+i*1.855),.034,brass,24,.004)
box('机芯 · 背板',(.77,-.142,1.689),(.613,.048,.62),dirty,.016,parent=door)
for i in [-1,1]:
 for j in [-1,1]:
  x=.77+i*.269;z=1.689+j*.273
  rod('梅花压环',(x,-.16,z),(x,-.173,z),.024,iron,8,.002,door)
  rod('黄铜十字销',(x,-.173,z),(x,-.182,z),.013,brass,6,.0018,door)
  box('暗槽',(x,-.182,z),(.02,.00045,.003),iron,.00015,(0,U(-1,1),0),door)
dial(door,(.77,-.177,1.689))
for j in range(13):
 x=.77+U(-.42,.42)
 pipe('木蜡油泪痕',[(x,-.136,1.437,.88),(x+.0006,-.136,1.366,.42),(x+.005,-.136,1.226,.052)],U(.00028,.00077),dirty,door)
# A closed dressing around the original door. Only light through the gap
# or real fixtures can reach the vestibule.
for side in [-1,1]:
 box('门廊 · 黑橡木',(1.98*side,-.02,1.6),(2.422,.265,3.4),wood,.012)
 for j in range(10):
  box('板壁',(side*(.98+j*.143),-.168,1.47),(.141,.069,3.),green if j%3 else wood,.004)
 box('门框 · 裙线',(.828*side,-.128,1.22),(.140,.23,2.46),dirty,.013)
 for i in range(3):box('门框线脚',(side*(.79+i*.068),-.24,1.225),(.035,.044,2.47),oak if i!=1 else iron,.009)
 for h in [.14,.87,2.27]:
  box('梁托',(.848*side,-.143,h),(.205,.238,.113),wood,.013)
 box('壁龛背墙',(2.02*side,-1.9,1.6),(.14,4.,3.45),wood,.008)
box('门楣',(0,-.06,2.952),(4.3,.254,1.06),wood,.013)
box('门顶横梁',(0,-.205,2.516),(2.13,.246,.169),dirty,.013)
box('天花板',(0,-2.,3.142),(6,4.1,.3),dirty)
box('摄影机身后 · 遮片',(0,-4.,1.5),(6,.18,4),dirty)
box('门槛 · 铜',(0,0,.026),(1.61,.34,.066),brass,.01)
for i in range(21):box('踏板 · 磨损',((i-10)*.211,-2.07,-.042),(.21,4.83,.083),oak if i%4 else wood,.004)
# Reflected highlights cross the lacquer as the mechanism turns.
light('钨丝灯 · 门边',(-.63,-.56,1.94),(-.11,0,1.45),19,'ffcd88',.315,height=.475)
light('狭缝 · 冷天光',(.92,-.62,2.29),(-.17,.1,1.5),30,'b0d7fb',.122,height=1.14)
light('铜圈下沿 · 炉光',(.2,-.96,.38),(0,0,1.47),6.8,'ff9957',.28,height=.2)
light('墙面回光',(-.79,-2.19,1.35),(0,0,1.44),4.2,'fee1c7',1.85)
light('逆光 · 门口',(-.86,2.8,2.),(.7,-2.,.66),104,'c7daf7',1.67)
# Moors/hills are appended below once the entrance optics are set.
if os.getenv('MOOR','1')=='1':
 from wilds import moor,weather,gusts
 weather(sweep,True);moor(True);gusts(6.12,4.64)
 # The lower ring and handle have their own abraded finish.
 hand=aged('手汗和灰 · 把手','c19d5d',.86,.342,'rusty_metal_02',9.46,.79,.0008,.59,.22)
 door.data.materials.append(hand)
 for poly in door.data.polygons:
  if poly.center.z<1.176 and door.data.materials[poly.material_index] in [brass,iron]:
   poly.material_index=len(door.data.materials)-1
else:
 box('试光地面',(0,39.,-.23),(150,78,.4),aged('土','997153',0,.83,'medieval_wood',.52))
# Damped push on the hinge, with a metal-on-wood stop.
position=[
 (0,-.185,-.735,1.94, -.021,-.239,1.886,58,6.6,-4.5),
 (1.41,-.142,-.808,1.893, -.012,-.239,1.854,55,6.2,-3.72),
 (2.87,.045,-1.233,1.708, -.064,-.232,1.737,37,5.4,-1.24),
 (3.89,.108,-1.60,1.62, -.037,-.223,1.700,32,4.8,.32),
 (4.55,.166,-1.68,1.60, -.020,-.19,1.686,31,3.95,.67),
 (5.73,.192,-2.211,1.573, .051,-.177,1.498,27.8,3.05,.8),
 (6.48,.228,-2.006,1.571, .08,.014,1.369,28.8,3.5,.5),
 (7.68,.251,-1.19,1.524, .16,1.11,1.269,28,4.31,-1.6),
 (8.83,.188,-.089,1.442, .162,3.33,1.19,25,5.,-.36),
 (10.03,.05,2.11,1.172, .48,11.,1.02,24,7,.65),
 (11.06,.043,4.81,.651, 1.56,13.11,1.34,24,8,1.7)]
for f in range(1,S.frame_end+1):
 t=(f-1)/FPS
 swing=smooth(5.74,8.76,t)
 dt=max(t-8.76,0)
 pose(door,f,r=(0,0,swing*rad(94)+.018*exp(-dt*4)*sin(dt*12)+.0026*exp(-((t-5.49)/.07)**2)))
 v=inter(t,position)
 lag=max(0,t-3.887)
 v[0]+=.0061*sin(24.1*lag)*exp(-lag*6.6)
 v[5]+=.0114*sin(29.2*lag)*exp(-lag*8.)+.00273*cos(5.1*t)
 v[8]+=.372*sin(21*lag)*exp(-lag*5.)+.164*sin(2.7*t+1.2)
 near=np.linalg.norm(v[:3]-v[3:6]);fo=mix(near,14.,smooth(7.14,8.4,t))
 fo+=.028*(1.-smooth(.25,1.17,t))-.03*exp(-((t-3.8)/.34)**2)
 cam(f,v[:3],v[3:6],v[6],fo,v[7],v[8],.37+smooth(4.,8.,t)*2.9)
 S.view_settings.exposure=-.76-.57*smooth(7.33,9.86,t)
 S.view_settings.keyframe_insert('exposure',frame=f)
for f,n in [(1,'呼吸'),(35,'棘轮啮合'),(92,'指针到位'),(139,'门轴'),(215,'跨过门槛')]:S.timeline_markers.new(n,frame=f)
save(frame=82)
