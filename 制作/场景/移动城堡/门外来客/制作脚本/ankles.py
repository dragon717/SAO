"""Oil seals, bearing caps and broken-in shins on the existing link axes.
Attached by the same rotation as the skinned segments, in rest coordinates.
"""
from studio import *
from transmission import alloys
G='11 足部 · 轴承与检修盖'
def mount(i,joint,upper,shin,hub):
 iron=aged('锰钢 · 旧漆','574a3d',.68,.57,'rusty_metal_02',3.73,.89,.0035,.54,.22)
 zinc=aged('打磨过的鞋箍','a5967d',.93,.35,'rusty_metal_02',2.1,.54,.0015,.39,.14)
 lampblack=aged('足下的煤灰','40332b',.47,.69,'rust_coarse_01',2.18,.77,.002,.46,.124)
 copper,brass,steel,silver,oxide=alloys()
 lower=obj('下节 · '+str(i+1),parent=hub,group=G)
 L=shin.length;q=shin.normalized().to_track_quat('Z','Y')
 axis=obj('活塞筒 · '+str(i+1),r=q,parent=lower,group=G)
 foot=obj('趾根 · '+str(i+1),parent=hub,group=G)
 side=1 if i%2==0 else -1
 qh=upper.normalized().to_track_quat('Z','Y')
 thigh=obj('上节 · '+str(i+1),parent=hub,group=G)
 # The shin section has a rubber buffer and a telescopic polished journal.
 turn('雨套',(0,0,0),[(.36,.35),(.425,.39),(.427,.454),(.394,.487),(.378,.731),(.362,.795),(.352,.812)],iron,56,parent=axis,group=G)
 turn('镀铬颈',(0,0,0),[(.328,.792),(.355,.81),(.356,1.04),(.33,1.058)],silver,60,parent=axis,group=G)
 for u,r,h,m in [(.354,.418,.061,steel),(.386,.422,.013,zinc),(.498,.39,.025,copper),(.728,.384,.035,steel),(.757,.37,.013,zinc),(.83,.358,.023,steel),(.962,.382,.027,lampblack),(.99,.395,.047,iron),(1.04,.416,.036,oxide),(1.081,.402,.025,steel),(1.124,.382,.022,zinc)]:
  ring('退火箍',(0,0,u),r,h,m,parent=axis,group=G,n=46,k=8)
 for j in range(15):
  a=tau*j/15;dir=V((cos(a),sin(a),0))
  rod('锻铆',dir*.383+Z*.543,dir*.417+Z*.543,.026,steel,6,.003,axis,G)
  orb('锻头',dir*.421+Z*.543,.017,zinc,axis,G,n=10)
 # Capture the articulation below the shin. The hinge axis is parallel
 # to the crosspin on the existing casting, not to the floor.
 for s in [-1,1]:
  axle=Y*s
  for d0,d1,r,m,N in [(.145,.43,.384,iron,42),(.38,.475,.335,steel,44),(.472,.509,.264,oxide,42),(.49,.528,.151,zinc,8),(.504,.563,.107,steel,6),(.561,.581,.043,copper,12)]:
   rod('膝 · 横销',axle*d0,axle*d1,r,m,N,.01,lower,G)
  ring('油封垫圈',axle*.492,.275,.021,brass,(pi*.5,0,0),lower,G,n=48,k=8)
  for j in range(9):
   a=tau*j/9
   p=V((.21*cos(a),0,.21*sin(a)))
   rod('六角 · 端盖',p+axle*.5,p+axle*.548,.028,steel if j%3 else zinc,6,.004,lower,G)
 ring('骨架 · 润滑环',(0,0,-.157),.363,.051,steel,parent=foot,group=G,n=56)
 ring('泥线 · 趾根',(0,0,-.191),.391,.021,copper,parent=foot,group=G,n=56)
 for j in range(14):
  angle=tau*j/14;d=V((cos(angle),sin(angle),0))
  orb('趾根 · 固定钉',d*.376-Z*.161,.039,oxide if j%3 else zinc,foot,G,10)
 for u,r,h,m in [(.65,.429,.048,steel),(.693,.42,.022,zinc),(.746,.419,.041,iron)]:
  ring('大腿 · 防护箍',upper*u,r,h,m,qh,thigh,G,n=52,k=9)
 return thigh,lower,foot


def shoes(parts,rig):
 # Trace the real six claws on each foot. Fit a stamped toe guard and
 # two socket bolts above each knuckle; never replace the original sole.
 from mathutils.bvhtree import BVHTree
 from chassis import links
 me=parts['Bore'].data
 n=len(me.vertices);coords=np.empty((n,3),np.float32)
 me.vertices.foreach_get('co',coords.ravel())
 indices=np.empty((len(me.polygons),3),'i')
 me.polygons.foreach_get('vertices',indices.ravel())
 tree=BVHTree.FromPolygons(coords.tolist(),indices.tolist(),all_triangles=True)
 copper,brass,iron,steel,rust=alloys()
 bronze=aged('鞋甲 · 铁锈','826047',.685,.49,'rusty_metal_02',3.23,.86,.0022,.703,.231)
 caps=aged('钩爪 · 钨钢','75665b',.822,.329,'rusty_metal_02',4.14,.671,.0018,.519,.24)
 bearings=[[-177,-128,-72,10,65,109],[-112,-63,-8,60,130,169],[-175,-96,-46,24,84,128],[-140,-81,-11,43,130,171]]
 palms=[(-.03,.20),(-.04,-.17),(.10,.12),(.135,-.045)]
 for i,(_,__,sole,h) in enumerate(links):
  foot=rig[i][2]
  for j,deg in enumerate(bearings[i]):
   a=-rad(deg);along=V((cos(a),sin(a),0));side=Z.cross(along)
   origin=sole+V((*palms[i],0.))
   def point(u,v):
    p=origin+along*u+side*v
    pos,norm,idx,l=tree.ray_cast(tuple(p+Z*.024),tuple(-Z),h+.07)
    if pos is None or norm.z<.135 or l<.083:return None
    return pos-sole,norm
   for k in range(2):
    # Copper seam. Rolls are slightly inset at exposed edges.
    u=.664+.269*k
    run=[]
    for q in range(17):
     hit=point(u-.043*(q/8-1.)**2,(q-8)*(.028 if not k else .022))
     if hit is None:continue
     pos,normal=hit
     if run and (pos-V(run[-1])).length>.177:break
     run.append(tuple(pos+normal*.003))
     if q in (4,12) and not k:
      rod('趾盖 · 边铆',pos-normal*.014,pos+normal*.024,.022,steel,8,.0019,foot,G)
    if len(run)>=6:pipe('趾甲 · 接缝',run,.017 if not k else .012,bronze if not k else steel,foot,G,False,False,1)
   vs=[];fs=[]
   for row in range(6):
    u=.682+.243*row/5
    for cc in range(9):
     v=(cc-4)*(.038-.005*row/5)
     hit=point(u,v)
     vs.append(None if hit is None else hit[0]+hit[1]*.012)
     a0=len(vs)-1
     if row and cc:
      cells=[a0-10,a0-1,a0,a0-9]
      if any(vs[n] is None for n in cells) or any((vs[n]-vs[a0]).length>.119 for n in cells):continue
      fs.append(cells)
   if len(fs)>=24:
    mesh('上箍 · 旧铜片',[(0.,0.,0.) if x is None else tuple(x) for x in vs],fs,bronze if (i+j)%3 else caps,parent=foot,group=G,smooth=True)

