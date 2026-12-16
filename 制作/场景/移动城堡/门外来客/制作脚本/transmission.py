"""The new mechanical trim uses the three flywheel anchors of the model
supplied with the game. Match linear speeds across the two meshing rims."""
from studio import *
from chassis import MECH,PIPES,CLOCK,hw
from mathutils.bvhtree import BVHTree
def alloys():
 return [aged(n,c,k,a,'rusty_metal_02',scale,tint,.0018,.47,.184,.046)for n,c,k,a,scale,tint in [
  ('退火紫铜','935437',.83,.37,2.65,.69),('铜齿面 · 抛光','d6aa66',.9,.314,2.64,.52),('锻铁 · 热油','423e3a',.74,.403,2.13,.63),('铬钢 · 蒸汽','a69885',.94,.28,2.4,.36),('铆钉 · 褐锈','674734',.74,.5,.95,.76)]]
def abrasion():
 # Cast metal pits under old oil, polished through on moving surfaces.
 for j,m in enumerate(alloys()):
  nt=m.node_tree;b=nt.nodes.get('Principled BSDF')
  old=b.inputs['Base Color'].links[0].from_node
  normal=b.inputs['Normal'].links[0].from_node
  u=coord(nt,1.,x=-1784,y=-810)
  a=noise(nt,u,17.7+j*.87,5,-1157,-736,.73)
  n=noise(nt,u,112.,3,-1112,-1071,.47)
  tex1=blend(nt,a,n,.294,'MIX',-845,-812)
  patina=ramp(nt,tex1,[(.324,'000000'),(.522,'171717'),(.61,'b1b1b1'),(.664,'e6e6e6')],-645,-707)
  worn=blend(nt,old,'402718' if j!=3 else '625847',patina,'MIX',-274,752)
  connect(nt,worn,b,0,'Base Color')
  nick=node(nt,'Bump',-206,-646);nick.inputs['Distance'].default_value=.00173;nick.inputs['Strength'].default_value=.39;nick.invert=True
  connect(nt,patina,nick,0,'Height');connect(nt,normal,nick,0,'Normal');connect(nt,nick,b,0,'Normal')
  factor=node(nt,'Math',-341,-876);factor.operation='MULTIPLY_ADD';factor.inputs[1].default_value=-.45;factor.inputs[2].default_value=.91
  connect(nt,patina,factor);connect(nt,factor,b,0,'Metallic')
def cog(hub,base,r,teeth,theta,a0,side=1):
 copper,brass,steel,silver,oxide=alloys()
 axis=obj('储能轴 · '+str(teeth),p=base,r=(pi/2*side,0,0),parent=hub,group=MECH)
 rotor=obj('飞轮 · '+str(teeth),parent=axis,group=MECH)
 for rr,z1,z2,m,n in [(.169,-1.46,.146,steel,48),(.301,-.115,.09,steel,48),(.263,.05,.112,brass,12),(.205,.10,.149,copper,8),(.159,.126,.18,steel,6),(.086,.148,.187,silver,6)]:
  bevel(turn('车削套筒',(0,0,0),[(rr*r,z1),(rr*r,z2)],m,n,parent=rotor,group=MECH),.008,2)
 for rr,z,w,m in [(.91,-.04,.058,steel),(.909,.053,.042,copper),(.843,.048,.016,brass),(.36,.05,.015,oxide),(.288,.075,.011,silver),(.243,.105,.011,oxide)]:
  ring('止推环',(0,0,z),r*rr,w,m,parent=rotor,n=64,group=MECH)
 turn('轮缘',(0,0,0),[(r*.82,-.052),(r*.934,-.052),(r*.934,.052),(r*.82,.052),(r*.82,-.052)],copper,96,parent=rotor,group=MECH,caps=False)
 for j in range(teeth):
  a=tau*j/teeth;x,y=r*cos(a),r*sin(a)
  # Taper the flanks towards the top. Each tooth has a rounded shoulder.
  half=pi*r/teeth*.495;verts=[]
  for z in [-.073,.062]:
   for dx,dy in [(-.089,-half),(.049,-half*.77),(.066,-half*.56),(.066,half*.56),(.049,half*.77),(-.089,half)]:
    verts.append((dx,dy,z))
  fs=[(5,4,3,2,1,0),(6,7,8,9,10,11)]+[(l,(l+1)%6,(l+1)%6+6,l+6)for l in range(6)]
  tooth=mesh('削齿',verts,fs,steel if j%3 else copper,(x,y,-.004),(0,0,a),rotor,MECH)
  tooth.data.materials.append(silver);tooth.data.polygons[4].material_index=1
  bevel(tooth,.006,2)
 count=8 if teeth>18 else 6
 for j in range(count):
  a=tau*j/count;x,y=r*cos(a),r*sin(a)
  box('铸造轮辐',(x*.55,y*.55,0),(.72*r,.137*r,.107),copper,.015,(0,0,a),rotor,MECH)
  box('轮辐脊',(x*.56,y*.56,.051),(.512*r,.049*r,.036),brass,.007,(0,0,a),rotor,MECH)
  for q in [.733,.3337]:
   rod('锁紧螺柱',(x*q,y*q,.042),(x*q,y*q,.092),.034,steel,6,.003,rotor,MECH)
   orb('中心铆头',(x*q,y*q,.092),.021,brass,rotor,MECH,10)
 for fr in range(-4,S.frame_end+9,6):
  pose(rotor,fr,r=(0,0,theta((fr-1)/24)+a0))
 return axis,rotor
def transmission(hub,t0):
 abrasion()
 copper,brass,steel,silver,oxide=alloys()
 goal=hw(.1,-2.95,3.81);goal.y=-4.92
 second=hw(-1.02,-2.6,3.81);second.y=goal.y
 pitch=(goal-second).length/38
 r=pitch*24;r2=pitch*14
 turnrate=lambda t:-.65*(t+t0)*(1.+1.7/CLOCK)-.027*sin(tau*(t+t0)/CLOCK)
 phase=atan2(second.z-goal.z,second.x-goal.x)
 axis,rotor=cog(hub,goal,r,24,turnrate,phase)
 cog(hub,second,r2,14,lambda t:-turnrate(t)*24./14.,phase+pi+pi/14.)
 cog(hub,(1.8,4.3,-4.52),1.006,30,turnrate,0,-1)
 pin=r*.548
 rod('摇柄主销',(pin,0.,.021),(pin,0.,.304),.069,silver,28,.008,rotor,MECH)
 ring('轴衬',(pin,0.,.239),.093,.034,brass,parent=rotor,group=MECH)
 length=1.73
 linkage=obj('曲柄连杆',parent=axis,group=MECH)
 box('锻制连杆',(length*.5,0.,0.),(length,.109,.093),steel,.021,parent=linkage,group=MECH)
 box('连杆筋',(length*.5,0.,.042),(length-.105,.058,.034),copper,.012,parent=linkage,group=MECH)
 for x in [0,length]:
  ring('连杆轴套',(x,0,0),.097,.036,brass,parent=linkage,group=MECH)
  rod('轴套端面',(x,0,.027),(x,0,.085),.072,steel,8,.009,linkage,MECH)
 piston=obj('十字头',parent=axis,group=MECH)
 rod('丝杆',(0,0,0),(1.42,0,0),.054,silver,32,.004,piston,MECH)
 gy=-.049
 for xx in [2.37,3.41]:
  rod('缸座',(xx,gy,-1.38),(xx,gy,.16),.13,steel,12,.012,axis,MECH)
 rod('低压缸',(2.26,gy,.238),(3.674,gy,.238),.215,copper,48,.016,axis,MECH)
 for x in [2.23,2.341,2.44,3.527,3.651]:
  rod('气封',(x-.033,gy,.238),(x+.033,gy,.238),.247,brass if x!=2.341 else steel,36,.009,axis,MECH)
 for fr in range(1,S.frame_end+1):
  angle=turnrate((fr-1)/24)+phase
  x,y=cos(angle)*pin,sin(angle)*pin
  a=math.asin((gy-y)/length)
  pose(linkage,fr,(x,y,.237),(0,0,a))
  pose(piston,fr,(x+length*cos(a),gy,.237))
 for i in range(3):
  y=-4.41-.128*i;h=-3.77+.15*i
  pipe('返汽 · 走管',[(3.35-i*.23,-5.158,-4.68),(3.34-i*.23,-5.16,h-.29),(3.27-i*.23,-5.01,h),(2.96-i*.28,y,h),(1.58-i*.20,y,h+.04),(.98-i*.22,y,h+.35),(.66-i*.22,-3.45,h+.36)],.051-i*.007,[copper,steel,brass][i],hub,PIPES)
 for j in [-1,1]:chain(hub,(-3.21,j*3.55,-4.92),(1.31,j*3.16,-5.283),.95 if j<0 else .76,j)
def chain(hub,start,end,drop,direction):
 steel=alloys()[2];rust=alloys()[-1]
 a,b=V(start),V(end)
 def path(t):return a.lerp(b,t)+V((0,direction*.65,-drop))*(4*t*(1-t))
 length=sum((path((j+1)/50)-path(j/50)).length for j in range(50))
 segments=round(length/.149)
 knots=[0.];acc=0.
 for j in range(300):
  acc+=(path((j+1)/300)-path(j/300)).length
  if acc>len(knots)*length/segments:knots.append((j+1)/300)
 for i,t in enumerate(knots):
  d=path(t+.002)-path(t-.002)
  rot=d.to_track_quat('X','Z')@Quaternion(X,pi*.5*(i%2)+.064*sin(i*1.43))
  link=ring('舷侧 · 承重链',path(t),.063,.017,steel if i%4 else rust,rot,hub,PIPES,22,7);link.scale=(1.58,.915,1.)
 for p in (a,b):rod('悬点',p,p+V((0,-direction*.67,.17)),.096,steel,16,.008,hub,PIPES)
def baffle(hub,skin):
 c,b,s,silver,rust=alloys()
 tree=BVHTree.FromPolygons([v.co[:]for v in skin.data.vertices],[p.vertices[:]for p in skin.data.polygons],all_triangles=True)
 studs=[orb('手锻铆帽',(0,0,0),1,m,hub,PIPES,12)for m in [b,s,rust]]
 for o in studs:o.hide_render=True;o.hide_set(True)
 rand=random.Random(577)
 for h in [-5.48,-5.32,-4.821,-4.108,-3.967,-3.58]:
  row=[]
  def flush():
   if len(row)>=4:pipe('铆接卷边',row,.019 if h!= -4.821 else .028,rust if h< -4.5 else s,hub,PIPES,False,False,1)
   row.clear()
  for j in range(159):
   a=tau*j/158;n=V((cos(a),sin(a),0))
   p,d,ix,dist=tree.ray_cast(tuple(n*10+Z*h),tuple(-n),8.1)
   if p is None or (p.x>4.33 and abs(p.y)<3.48) or abs(d.dot(n))<.505 or dist<4.05:
    flush();continue
   if d.dot(n)<0:d=-d
   if row and (p-V(row[-1])).length>.385:flush()
   row.append(tuple(p-d*.002))
   if j%2==0 or h<-5.4:
    rr=rand.uniform(.035,.056)
    dup(rand.choice(studs),p+d*.004,d.to_track_quat('Z','Y'),(rr,rr,rr*.694),hub,PIPES,'加强铆钉')
  flush()
 for i,(x,y,z) in enumerate([(-2.009,2.29,7.974),(-4.17,-3.61,6.824),(-4.17,3.61,6.824),(-1.91,-.263,7.711)]):
  r=[.548,.423,.423,.318][i];z+=.036
  ring('积碳 · 烟道',(x,y,z),r*.88,.056,s,parent=hub,group=PIPES)
  rod('烟道 · 内腔',(x,y,z-.14),(x,y,z-.019),r*.827,mat('炭黑','110f10',.13,.97),64,0,hub,PIPES)
  for j in range(16):
   angle=j*tau/16
   dup(studs[2],(x+r*.886*cos(angle),y+r*.886*sin(angle),z+.05),(0,0,0),(.019,.019,.012),hub,PIPES,'烟道钉')

