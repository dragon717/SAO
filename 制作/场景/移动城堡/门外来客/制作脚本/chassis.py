"""Photographic double made from the editable, skinned SAO workshop.
No retopology on the cast hull. The original four weights per vertex are
read from the POINT attributes, rather than binding the feet by proximity.
"""
from studio import *
from wilds import height
from mathutils.bvhtree import BVHTree
GRP='01 · 铸件原模'
MECH='02 · 飞轮与传动'
RIG='03 · 四足步态'
PIPES='04 · 热管与仪表'
BIRD='移动城堡外壳与升降舱.blend'
def rzup(a):return V((a[0],-a[2],a[1]))
def hw(x,y,z):return rzup((x*1.125,y*1.125-1.,z*1.125))
vents=[hw(-1.78,7.97,-2.05),hw(-3.82,6.87,3.2),hw(-3.82,6.87,-3.2),hw(-1.73,7.77,.19)]
parse=json.loads((GAME/'art/world/howl/anchors.json').read_text())['joints']
links=[tuple(rzup(v) for v in row[:3])+(row[2][1]-row[-1],) for row in parse]
def set_materials(objects):
 # Keep all mapped ornament on the 8K enamel. Re-evaluate it under
 # specular, oxide, soot and weathering layers independent of the baked hue.
 main=objects['Cowling'].data.materials[0]
 nt=main.node_tree;nt.nodes.clear()
 alb=img(nt,tex(GAME/'art/world/howl/enamel-8k.webp'),-1430,460)
 tint=node(nt,'HueSaturation',-1130,520);connect(nt,alb,tint,0,'Color')
 tint.inputs['Saturation'].default_value=.84;tint.inputs['Value'].default_value=1.18
 xyz=node(nt,'TexCoord',-1610,-99)
 pos=node(nt,'VectorMath',-1363,-71);pos.operation='MULTIPLY';pos.inputs[1].default_value=(7.3,7.3,8.8);connect(nt,xyz,pos,'Generated')
 rust=img(nt,tex(ASSETS/'rusty_metal_02/Diffuse.jpg'),-1043,18,pos,'BOX')
 rust_gloss=img(nt,tex(ASSETS/'rusty_metal_02/Rough.jpg',True),-1039,-388,pos,'BOX')
 scaled=node(nt,'VectorMath',-704,95);scaled.operation='SCALE';scaled.inputs['Scale'].default_value=1.6;connect(nt,rust,scaled)
 paint=blend(nt,tint,scaled,.532,x=-425,y=501)
 q=noise(nt,pos,8.3,4,-1003,-797,.24)
 mask=ramp(nt,rust_gloss,[(.24,'b5b5b5'),(.35,'808080'),(.54,'343434'),(.79,'212121')],-672,-315)
 rough=ramp(nt,rust_gloss,[(.19,(.29,)*3),(.38,(.398,)*3),(.58,(.617,)*3),(.84,(.745,)*3)],-654,-571)
 micro=node(nt,'Bump',-418,-438);micro.inputs['Distance'].default_value=.018;micro.inputs['Strength'].default_value=.64
 connect(nt,rust_gloss,micro,0,'Height')
 texture=node(nt,'Bump',-370,-166);texture.inputs['Distance'].default_value=.021;texture.inputs['Strength'].default_value=.52
 connect(nt,alb,texture,0,'Height');connect(nt,micro,texture,0,'Normal')
 # Add cold oxide to crevices, with the first layer still visible.
 patina=ramp(nt,q,[(.45,'000000'),(.684,'7b7b7b'),(.83,'bcbcbc')],-620,-839)
 stain=blend(nt,paint,'35514a',patina,'MIX',-126,350)
 shader=node(nt,'BsdfPrincipled',169,219)
 for a,key in [(stain,'Base Color'),(texture,'Normal'),(mask,'Metallic'),(rough,'Roughness')]:connect(nt,a,shader,0,key)
 shader.inputs['Coat Weight'].default_value=.075
 connect(nt,shader,node(nt,'OutputMaterial',502,230))
 palette={}
 for o in objects.values():
  if o.type!='MESH':continue
  for i,old in enumerate(o.data.materials):
   if old==main:continue
   if not old:continue
   key=old.name
   if key not in palette:
    a,_,b=key.partition('-')
    if not a.isdigit():continue
    k=int(a);color=tuple(old.diffuse_color);kk='甲板 · '+key
    if k in (3,4):
     m=aged(kk,color,.835 if k==3 else .73,.34 if k==3 else .51,'rusty_metal_02',.89,.73,.003,.47,.155)
    elif k==10:
     m=mat(kk,color,.17,.153,.2,0,2.42)
    elif k==1:
     m=aged(kk,color,.03,.64,'medieval_wood',.68,.8,.004,.46,.18)
    elif k in (5,14):
     m=mat(kk,color,.53,.17,.73,0,.13)
    else:
     m=aged(kk,color,.12,.58,'rust_coarse_01',.56,.6,.0021,.44,.15)
    palette[key]=m
   o.data.materials[i]=palette[key]
def bind(meshob,points,hub,label):
 me=meshob.data;n=len(me.vertices)
 data=D.armatures.new(label)
 bones=obj(label,data,parent=hub,group=RIG);bones.show_in_front=True;data.display_type='STICK'
 bpy.context.view_layer.objects.active=bones
 bpy.ops.object.mode_set(mode='EDIT')
 for a,(name,start,end) in enumerate(points):
  b=data.edit_bones.new(name);b.head=start;b.tail=end
 bpy.ops.object.mode_set(mode='OBJECT')
 ids=np.empty((4,n),dtype='i');weights=np.empty((4,n),dtype='f')
 for k in range(4):
  me.attributes['bind'+str(k)].data.foreach_get('value',ids[k])
  me.attributes['weight'+str(k)].data.foreach_get('value',weights[k])
 print('Bind',meshob.name,n,int(ids[weights>.0001].max()),'max weight drift',np.max(abs(weights.sum(axis=0)-1)),flush=True)
 for a,(name,start,end) in enumerate(points):
  group=meshob.vertex_groups.new(name=name)
  influence=np.sum(np.where(ids==a,weights,0),axis=0)
  # Keep the original single precision coefficients.
  ix=np.flatnonzero(influence>0.)
  if not len(ix):continue
  ix=ix[np.argsort(influence[ix])];cuts=np.flatnonzero(np.diff(influence[ix]))+1
  for chunk in np.split(ix,cuts):
   group.add(chunk.tolist(),float(influence[chunk[0]]),'REPLACE')
 mod=meshob.modifiers.new(label,'ARMATURE');mod.object=bones
 return [(b,b.bone.matrix_local.copy(),b.bone.matrix_local.inverted())for b in bones.pose.bones]
def joint(rig,j,tr,fr):
 pb,rest,inv=rig[j];mat1=inv@tr@rest
 rot=mat1.to_quaternion()
 if rot.dot(pb.rotation_quaternion)<0:rot.negate()
 pb.rotation_quaternion=rot;pb.location=mat1.to_translation()
 pb.keyframe_insert('location',frame=fr,group=pb.name);pb.keyframe_insert('rotation_quaternion',frame=fr,group=pb.name)
def swing(orig,dest,q):return Matrix.Translation(dest)@q.to_matrix().to_4x4()@Matrix.Translation(-orig)
def skin(parts,hub):
 targets=[('承重龙骨',V((0,0,0)),V((0,0,1)))]
 for i,(a,b,c,_) in enumerate(links):
  tag=['左后','右后','左前','右前'][i]
  targets.extend([(tag+' · 髋',a,b),(tag+' · 膝',b,c),(tag+' · 足',c,c-Z*.7)])
 legs=bind(parts['Bore'],targets,hub,'四足 · 原始 13 骨')
 face=rzup((4.11,-2.399,.47));brow=rzup((5.19,-.98,.47));jaw=rzup((4.79,-4.13,.47))
 pivots=[V((0,0,0)),hw(-4.18,-1.37,-3.11),hw(-5.38,-1.03,-4.43),hw(-4.18,-1.37,3.11),hw(-5.38,-1.03,4.43),face,brow,jaw,rzup((6.764,-4.547,.46-1.508)),rzup((6.764,-4.547,.46+1.508))]
 tags=['承台','左翼','左翼尖','右翼','右翼尖','面甲','前额','嘴角','左颊','右颊']
 shells=bind(parts['Cowling'],[(n,v,v+Z*.44)for n,v in zip(tags,pivots)],hub,'外壳 · 原始 10 骨')
 return legs,shells,pivots
CLOCK=2.76
VELOCITY=1.27
STRIDE=VELOCITY*CLOCK
PHASE=(.549,.034,.791,.288)
LIFT=.37
def track(t):
 return V(((t-6.38)*VELOCITY,16.,0.))
def foot_target(i,beat):
 a,b,c,d=links[i]
 u=beat-PHASE[i]+LIFT+(1-LIFT)*.5
 where=track(u*CLOCK)
 lead=a.lerp(c,.63);where.x+=lead.x;where.y+=mix(a.y,c.y,.85)
 x,y=where.x,where.y
 normal=V((height(x-.61,y)-height(x+.61,y),height(x,y-.61)-height(x,y+.61),1.22)).normalized()
 # Local sole support is the best tangent plane through its six toes.
 normal=normal.lerp(Z,.24).normalized()
 # Fit the six weight-bearing ends, not the empty centre of a pad.
 contacts=[]
 for j in range(6):
  dx=cos(tau*j/6)*.98;dy=sin(tau*j/6)*.98
  contacts.append(height(x+dx,y+dy)+(normal.x*dx+normal.y*dy)/normal.z)
 where.z=.42*height(x,y)+.58*sum(contacts)/6+d-.021
 up=Z.rotation_difference(normal);return where,up
def gait(i,t):
 u=t/CLOCK+PHASE[i];k=math.floor(u);t1=u-k
 toe,angle=foot_target(i,k)
 if t1<LIFT:
  a,aa=foot_target(i,k-1);q=t1/LIFT;fraction=smooth(0,1,q)
  toe=a.lerp(toe,fraction)+Z*(1.012*sin(pi*q)**1.72)
  angle=aa.slerp(angle,fraction)@Quaternion(Y,.226*sin(tau*q)*sin(pi*q))
 return toe,angle
def support(t):
 mid=track(t);stride=t/CLOCK*tau
 p=[gait(i,t)[0] for i in range(4)]
 # A short downward load followed by a damped rebound at the loaded
 # corner. Start each response at zero, without displacing the planted toe.
 compression=0.;side_torque=0.;fore_torque=0.
 for i in range(4):
  age=(t/CLOCK+PHASE[i]-LIFT)%1.*CLOCK
  wave=sin(10.28*age)*exp(-4.24*age)
  compression+=.273*wave
  side_torque+=(-1. if i%2==0 else 1.)*wave*.049
  fore_torque+=(1. if i>1 else -1.)*wave*.073
 # Solve the gradual body pitch from the ridge, not from a raised toe.
 slope=(height(mid.x-3.,16)-height(mid.x+3.,16))/6.
 cross=(height(mid.x,20.)-height(mid.x,12.))/8.
 roll=.046*sin(stride+.21)+.015*sin(2*stride-1.)+cross*.54+side_torque
 pitch=.032*sin(2*stride-.61)+slope*.59+.012*cos(stride)+fore_torque
 yaw=-.028*sin(stride-.71)
 rot=Euler((roll,pitch,yaw)).to_quaternion()
 mid.y+=.203*sin(stride-.17)
 # Planned clearance is limited by each supporting leg's maximum reach.
 highest=[]
 for i,(a,b,c,d) in enumerate(links):
  length=(a-b).length+(b-c).length
  off=p[i]-mid-rot@a
  highest.append(off.z+sqrt(max(.01,(length-.052)**2-off.x**2-off.y**2)))
 floor=sum(height(mid.x+j,16+k)for j in (-3.,3.)for k in (-3.,3.))*.25
 desired=9.319+floor+.122*sin(stride*2-1.15)-compression
 threshold=min(highest)
 mid.z=.5*(desired+threshold-sqrt((desired-threshold)**2+.011))
 return mid,rot
def articulated(parts,hub,seq,t0=0.,sample=1):
 legs,carapace,pivots=skin(parts,hub)
 from ankles import mount,shoes
 clasps=[mount(i,a,b-a,c-b,hub) for i,(a,b,c,d) in enumerate(links)]
 shoes(parts,clasps)
 for i in range(2):
  plate=parts['Iris'+str(i)]
  plate.location.x-=.147
  plate.location.y+=.256 if not i else -.266
  plate.location.z-=.038
 trim={'Iris0':5,'Iris1':5,'Dimple0':8,'Dimple1':9,'Jawplate':7,'StarPort0':6,'StarPort1':6}
 mounts={k:parts[k].matrix_basis.copy() for k in trim if k in parts}
 min_clearance=10.;max_stretch=0.;footfall=[]
 for i in range(4):
  for j in range(-1,20):
   at=(j-PHASE[i]+LIFT)*CLOCK-t0
   if -1.6<=at<=seq/FPS:
    pt,ang=foot_target(i,j);pt.z-=links[i][3]
    footfall.append((at,i,tuple(pt)))
 for fr in range(1,seq+1,sample):
  t=(fr-1)/FPS+t0;pos,q=support(t);f=tau*t/CLOCK
  pose(hub,fr,pos,q)
  for i,(a,b,c,d) in enumerate(links):
   toe,pad=gait(i,t);target=q.inverted()@(toe-pos)
   upper=b-a;lower=c-b;axis=(target-a).normalized()
   pole=(b-a)-(c-a).normalized()*(b-a).dot((c-a).normalized())
   pole=(pole-axis*pole.dot(axis)).normalized()
   total=(target-a).length
   along=(total*total+upper.length_squared-lower.length_squared)/(2*total)
   knee=a+axis*along+pole*sqrt(max(.0,upper.length_squared-along*along))
   max_stretch=max(max_stretch,abs((knee-a).length-upper.length),abs((target-knee).length-lower.length))
   joint(legs,i*3+1,swing(a,a,upper.rotation_difference(knee-a)),fr)
   joint(legs,i*3+2,swing(b,knee,lower.rotation_difference(target-knee)),fr)
   joint(legs,i*3+3,swing(c,target,q.inverted()@pad),fr)
   thigh,lower_mount,heel=clasps[i]
   pose(thigh,fr,a,upper.rotation_difference(knee-a))
   pose(lower_mount,fr,knee,lower.rotation_difference(target-knee))
   pose(heel,fr,target,q.inverted()@pad)
  # The lens is noticed. The face plate turns first, followed by the eyes.
  notice=smooth(22.7,24.3,t)*(1.-smooth(26.3,28.1,t))
  turn=-.041*sin(f*.65)-.143*notice
  bow=-.036*sin(1.54*t)-.011*cos(f*2)+.117*notice
  head=swing(pivots[5],pivots[5]+Z*(.024*sin(t*1.5)),Euler((0,bow,turn)).to_quaternion())
  poses={5:head}
  for i in [1,3]:
   v=1. if i==1 else -1.
   poses[i]=swing(pivots[i],pivots[i],Quaternion(X,v*.066*sin(f*2-.4)))
   poses[i+1]=poses[i]@swing(pivots[i+1],pivots[i+1],Quaternion(X,v*.048*sin(f*2-1.5)))
  for j in [6,7,8,9]:
   v=pivots[j];a=.024*sin(f-.23)+.041*notice
   if j==6:r1=Quaternion(Z,-.049*sin(t*1.3))
   elif j==7:r1=Quaternion(Y,.024+a)
   else:r1=Quaternion(X,a*(1 if j==8 else -1))
   poses[j]=head@swing(v,v+Z*(a if j>7 else 0),r1)
  for j,m in poses.items():joint(carapace,j,m,fr)
  for n,m in mounts.items():
   tr=poses[trim[n]]@m
   if n.startswith('Iris'):
    blink=1.-smooth(.017,.149,abs((t+2.07)%5.25-1.11))
    tr=tr@Matrix.Diagonal((1.,1.,1.-.74*blink,1.))
   loc,rr,scale=tr.decompose();pose(parts[n],fr,loc,rr,scale)
 print('RIG · max rigid link error',max_stretch,flush=True)
 S['足音触点']=json.dumps(sorted(footfall))
 for t,i,v in footfall:
  if t>=0:S.timeline_markers.new('落地 · '+str(i+1),frame=1+round(t*FPS))
 return footfall
def build(length,t0=0):
 src=loadset(BIRD,group=GRP)
 hub=obj('城堡鸟 · 重心',group=RIG)
 for name in list(src):
  o=src[name]
  if o.type!='MESH' or o.hide_render:
   del src[name];D.objects.remove(o,do_unlink=True);continue
  o.parent=hub
 set_materials(src)
 falls=articulated(src,hub,length,t0)
 bpy.context.view_layer.update()
 return hub,src,falls
