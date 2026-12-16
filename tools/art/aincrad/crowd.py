"""Unidentified background extras. Articulated steps are sampled into editable pose keys."""
from cinema import *
from surfaces import plain
PALETTE=['#273e4c','#994c30','#5c4935','#7c765c','#36483b','#403735','#b19066','#9b8064','#753e37','#384856','#4c5354','#805a2e','#686652','#4d6362','#794531','#576069']
# Measured costume and motion variants on shared meshes.
import wardrobe,costuming
SETS=['medieval-monk-in-brown-robe','medieval-peasant-woman','medieval-archer-character','female-knight-in-armor',
      'medieval-merchant-character','medieval-innkeeper-character','medieval-peasant-farmer','fantasy-bard-character']
CUTS=(0,1,2,0,1,2,3,0,4,2,4,6,1,2,6,0,1,1,0,1,2,3,4,5,6,7,5,0,4,1,6,0,2,3,1,6)
WALKERS=18
def stride(i):
    rng=random.Random(i*23+730)
    pace=rng.uniform(.926,1.342)
    period=int(round(27.36/pace**.48+rng.uniform(-1.62,1.43)))
    return pace,period,rng.random()
def step(lo,hi,x):
    a=np.clip((x-lo)/(hi-lo),0,1)
    return a*a*(3.-2*a)
def pose(v,i,t,walking,k):
    rng=random.Random(9017+i)
    speed,period,phi=stride(i)
    x,y,z=v.T
    u=(t+phi)%1.;a=u*tau
    amp=1. if walking else .125
    # Latitude masks blend the free hem to the motion of the pelvis.
    robes=k in (0,1,4)
    skirt=(1.-step(.61,.97,z))*(step(.077,.152,z) if k==0 else step(.045,.115,z)) if robes else 0
    side=np.where(x<0,-1.,1.)
    hip=step(.17,.96,z)
    shirt=step(.47,1.,z)*(1.-step(1.33,1.56,z))
    arm=step(.15,.294,abs(x))*step(.632,.841,z)*(1.-step(1.309,1.467,z))
    head=step(1.408,1.589,z)
    weight=step(.04,.69,z)
    # On each support half, d(foot offset)/dt exactly cancels the root speed.
    phase=np.where(x<0,u,(u+.5)%1.)
    plant=.574+.017*sin(i)
    swing=np.clip((phase-plant)/(1.-plant),0.,1.)
    support=np.where(phase<plant,phase/plant,1.-step(.0,1.,swing))-.5
    length=support*(period/FPS)*speed*plant if walking else np.zeros_like(x)
    # A pair of linked 44 cm segments solve the sagittal knee and ankle.
    # The planted toe is held as the heel rises; the foot then clears the tread.
    heel=step(.424,.609,phase)*(1.-step(.619,.769,phase)) if walking else np.zeros_like(x)
    raise_toe=(step(.82,.994,phase)+1.-step(.0,.093,phase)) if walking else np.zeros_like(x)
    lift=(.089+.011*sin(i))*np.sin(swing*pi)**1.357+.041*heel
    turn=(.341*heel-.141*raise_toe)*(1.-step(.069,.218,z))
    crossing=cos(2.*a-.317)
    dz=(-.034-.029*crossing if walking else -.006+.0042*cos(a+.19*i))
    height=.837+dz-lift
    stride_y=length+.047
    reach=np.maximum(.01,np.hypot(height,stride_y))
    bend=np.sqrt(np.maximum(.0003,.437**2-.25*reach**2))
    knee_y=.5*length-.88*height*bend/reach
    knee_z=.5*(dz+lift)-stride_y*bend/reach
    high=1.-step(.091,.884,z)
    hock=1.-step(.11,.503,z)
    thigh=step(.463,.913,z)
    calf=1.-thigh-hock
    gait=hock*length+calf*knee_y if walking else np.zeros_like(x)
    vertical=hock*lift+calf*knee_z+thigh*dz if walking else hip*dz
    sway=-(.029+.009*cos(i))*sin(a-.26)*amp+.011*sin(a+.36)
    cloth=np.arctan2(y,x)
    step_side=np.clip(x/.116,-1.,1.)
    out=v.copy()
    out[:,0]+=sway*weight-.025*side*high*(1-skirt)
    out[:,1]+=gait*(1.-skirt)*(1.-arm)
    out[:,2]+=vertical*(1.-skirt)+hip*dz*skirt+turn*(y+.079)
    if walking:
        out[:,2]+=.0061*step(.66,1.24,z)*side*sin(a-.17)
        out[:,0]+=.0171*np.minimum(1.,hip)*sin(a+.71)
        out[:,1]+=.027*step(.0,.93,z)*np.sin(y*.73+a*2.)*.43
    if robes:
        amount=.616 if k==0 else .538
        out[:,1]+=skirt*(.012+.029*(1.-z)+amount*length*np.abs(step_side)+.126*np.abs(length)*(y*4.))
        out[:,0]+=skirt*(.017*np.sin(8*cloth+z*2.+phase*.24+i)+.009*np.sin(17*cloth-z*13.+a*.42))
        out[:,2]+=skirt*(.012+.043*np.maximum(0.,np.cos(a+cloth*1.78))+.011*np.cos(7*cloth+z*phase))
    twist=((.105+.033*sin(i))*cos(a+.28) if walking else .129*sin(a)+.146*sin(i))*(shirt+.23*hip)
    if not walking:
        # Weight shift, speaking gesture and listening pause are phase-offset among the group.
        nod=.5+.5*cos(a-.671*i)
        out[:,0]+=.0391*hip*(nod-.471)*sin(i*2.769)
        out[:,1]-=.043*step(.54,1.51,z)*nod**3
        out[:,2]+=head*(.078*sin(a+.97*i))*(y+.039)
    out[:,0]-=y*twist
    out[:,1]+=x*twist-.041*hip
    # Ease the sleeves in towards the ribs. When standing a free hand makes a small conversational gesture.
    idle_span=.123 if k!=1 else .067
    turn_arm=(.259*side*cos(a+.125)+.067) if walking else (idle_span+.127*(1.+np.sin(i*.78+a*.83))*step(.72,1.15,1.59-z)*(side==-1))
    pull=.76 if k==1 else 1.
    fall=np.clip(1.-(z-.75)/.59,0.,1.)
    if k in (4,5,6,7):turn_arm*=.276
    out[:,1]-=arm*turn_arm*fall*pull
    out[:,2]+=arm*(turn_arm**2*.72+.011)*fall
    out[:,0]-=arm*side*(.026+.046*fall)
    look=rng.uniform(-.24,.21)+(.091 if walking else .243)*sin(a+.56)+(.0 if walking else .061)*cos(2*a+1.33)
    out[:,0]+=head*(x*(cos(look)-1.)-y*sin(look))
    out[:,1]+=head*(x*sin(look)+y*(cos(look)-1.)-.036)
    # Creasing follows the raised side. Do not displace faces, footwear or jewellery.
    wool=np.minimum(.015, .012*(.5+np.abs(y)))*(shirt+(skirt*.66 if robes else 0.))
    offset=wool*(np.sin(z*57+3*np.cos(4*cloth)+.49*sin(a)+i)+np.cos(21*cloth+z*19.+.23*cos(a)))
    out[:,0]+=offset*np.cos(cloth)
    out[:,1]+=offset*np.sin(cloth)
    return out
def animated(col,i,walk):
    k=CUTS[i]
    name=SETS[k]
    v,q,uv,norm,paths=wardrobe.read(name)
    v,q,uv=costuming.fit(v,q,uv,k,i)
    v,q,uv,extra=costuming.additions(v,q,uv,k,i)
    mat=wardrobe.surface(name,tuple(paths))
    ob=obj_arrays(('Walker ' if walk else 'Vendor ')+str(i),pose(v,i,0.,walk,k),q,col,mat,uv,game='traveller')
    costuming.stitch(ob.data,extra)
    ob['wardrobe']=k
    speed,period,_=stride(i)
    ob['pace']=speed if walk else 0.;ob['period']=period if walk else 67+(i*17)%63
    ob.shape_key_add(name='Bind')
    n=19 if walk else 9
    bearings=[]
    for j in range(n):
        key=ob.shape_key_add(name='Step %02d'%j,from_mix=False)
        points=pose(v,i,j/n,walk,k)
        sole=points[points[:,2]<.175]
        wear=sole[sole[:,2]<sole[:,2].min()+.011]
        bearings.append([float(wear[:,0].mean()),float(wear[:,1].mean()),float(sole[:,2].min())])
        key.data.foreach_set('co',points.ravel().astype('f'))
        span=ob['period']
        for t in (-1,0,1):
            key.value=1. if t==0 else 0.
            key.keyframe_insert(data_path='value',frame=span*(j+t)/n)
        key.value=0.
        key.keyframe_insert(data_path='value',frame=span*(j+n-1)/n)
    ob['footfall']=[k for sole in bearings for k in sole]
    for fc in curves(ob.data.shape_keys):fc.modifiers.new('CYCLES')
    linear(ob.data.shape_keys)
    return ob
def birds(col):
    rng=random.Random(74)
    for i in range(17):
        b=Batch()
        c=rng.choice(('#3e4143','#c5bdaa','#636562','#a19b85'))
        b.sphere((0,0,0),(.049,.128,.047),'Wool',c,n=9,h=5)
        b.sphere((0,-.092,.039),(.037,.054,.036),'Wool',c,n=8,h=5)
        b.rod((0,-.138,.041),(0,-.172,.036),.016,'Timber',n=6,tip=.001)
        b.poly([(-.056,.063,.01),(.056,.063,.01),(.079,.201,.016),(-.079,.201,.016)],'Wool',c)
        for side in (-1,1):
            for j in range(8):
                xo=.028+j*.031;dy=-.055+.0023*j*j
                b.poly([(side*xo,dy,.03),(side*(xo+.032),dy+.026,.03),(side*(xo+.072),dy+.127,.017),(side*(xo+.004),dy+.14,.013)],'Wool',c)
        o=b.put('Dove %02d'%i,col)
        o.shape_key_add(name='Glide')
        k=o.shape_key_add(name='Stroke')
        for p in k.data:
            if abs(p.co.x)>.022:p.co.z+=max(0.,abs(p.co.x)-.032)**1.2*1.13
        for f in range(258,460,2):
            k.value=.5+.48*sin(.991*f+i*2.17)
            k.keyframe_insert(data_path='value',frame=f)
        x=rng.uniform(-46.,-23.);y=rng.uniform(3.6,18.8);z=rng.uniform(.364,2.42)
        s=rng.uniform(.81,1.31);o.scale=(s,s,s);o.rotation_euler.z=pi*.58
        for f,u in [(205,0),(287,.39),(342,.58),(410,1.)]:
            o.location=(x+u*66,y+u*7.5,z+u**2*13)
            putkey(o,'location',f)
        o.hide_render=True;o.keyframe_insert(data_path='hide_render',frame=416)
        o.hide_render=False;o.keyframe_insert(data_path='hide_render',frame=415)
def create(col,solids):
    plain('Wool','#eadfce',.76,texture='#7c7168',bump=.43,scale=86,sheen=.133)
    rng=random.Random(4171)
    sources=[animated(col,i,i<WALKERS) for i in range(len(CUTS))]
    calls=[];paths=[];used_shapes=[]
    def surface(x,y):
        # The larger treads begin 30 mm above the datum. The far paving is 10 mm below it.
        near=-17.<x<17. and -24.<y<7.
        h=.001 if near else -.010
        r=math.hypot(x,y)
        for base,w in ((2.35,.34),(3.1,.26),(4.01,.64),(5.2,.29),(7,.4),(7.5,.19),
                       (12.2,.38),(12.8,.21),(22,.56),(34,.53),(43.4,.84)):
            gap=abs(r-base-w*.5)-w*.5
            if gap<.133:h=max(h,.029-.039*smooth((gap+.026)/.159))
        return h
    used=set()
    def figure(x,y,heading,walk=False,f=297,duration=198,kind=None):
        option=rng.randrange(WALKERS) if walk else rng.randrange(WALKERS,len(CUTS))
        specific=random.Random(101111+len(calls)*301)
        same={k for x0,y0,k in calls if (x-x0)**2+(y-y0)**2<8.61**2}
        allowed=list(range(WALKERS)) if walk else list(range(WALKERS,len(CUTS)))
        if x<40. and y<42.:
            allowed=[j for j in allowed if CUTS[j] not in (3,7) or math.hypot(x,y)>22.]
        if x<40. and y>=42.:allowed=[j for j in allowed if CUTS[j] not in (7,5)]
        if x>65. and abs(y)<8. and (x<126. or walk):
            allowed=[j for j in allowed if CUTS[j] not in (3,7)]
        if sum(int(role==7) for _,_,role in calls)>1:allowed=[j for j in allowed if CUTS[j]!=7]
        fresh=[j for j in allowed if CUTS[j] not in same]
        role=fresh or allowed
        # Match silhouettes across the camera axis as well as at each group.
        # Avoid putting the same wide brim in a row, even at different depths.
        nearby={number for cx,cy,number in used_shapes if abs(x-cx)+abs(y-cy)*1.71<19.2}
        distinct=[choice for choice in role if choice not in nearby]
        role=distinct or role
        j=kind if kind is not None else option if option in role else specific.choice(role)
        used_shapes.append((x,y,j))
        calls.append((x,y,CUTS[j]))
        ref=sources[j]
        if j in used:
            o=instance(ref,col,(x,y,.006))
            o['pace']=ref['pace'];o['period']=ref['period']
        else:o=ref;used.add(j)
        o.rotation_euler.z=heading
        dyes=random.Random(int(x*1091+y*101)+23)
        tone=dyes.choice(('#b6c9e5','#ceb478','#dbbb97','#afd0be','#a58e7e','#d19266','#7993ac','#834b40','#e1d6bc','#7f6b55'))
        o.color=(*sRGB(tone),1.)
        o['variation']=j
        o['wardrobe']=ref['wardrobe']
        sz=rng.uniform(.887,1.074)
        o.scale=(sz*rng.uniform(.934,1.074),sz,sz)
        direction=V((sin(heading),-cos(heading)))
        side=V((cos(heading),sin(heading)))
        vel=direction*(o['pace']*sz)
        choices=[(0.,.0)]
        if walk:
            for reach in (.376,.739,1.119,1.53,2.06,2.84):
                for j2 in range(12):
                    a=j2*tau/12+.31
                    choices.append((reach*cos(a),reach*sin(a)))
        else:
            for reach in (.324,.713,1.13,1.79):
                for j2 in range(7):
                    a=j2*tau/7
                    choices.append((reach*cos(a),reach*sin(a)))
        best=V((x,y));score=-1.e6
        zone=6 if x>48. and abs(y)<10. else 4 if y>46. else 3
        for dx,dy in choices:
            loc=V((x,y))+dx*side+dy*direction
            if zone==6 and walk and (abs(loc.y)>2.71 or abs(loc.y)<.39):continue
            if zone==4 and abs(loc.x)>5.61:continue
            if zone==3 and loc.length<4.2:continue
            nearest=10.
            for category,previous,otherpace in paths:
                if category!=zone:continue
                off=loc-previous
                if off.length>16.:continue
                race=vel-otherpace
                closest=max(-4.917,min(4.917,-off.dot(race)/max(.0001,race.length_squared)))
                nearest=min(nearest,(off+closest*race).length)
            value=min(nearest,.943)-.087*math.hypot(dx,dy)
            if value>score:score=value;best=loc
            if nearest>.934:break
        x,y=best;paths.append((zone,best,vel))
        p=V((x,y,surface(x,y)-.0017))
        o.location=p
        if walk:
            forward=V((sin(heading),-cos(heading),0))
            tangent=V((cos(heading),sin(heading),0))
            bend=specific.uniform(-.168,.19)
            keyset=ref['footfall']
            n=len(keyset)//3
            for fr in range(int(f-duration*.5)-17,int(f+duration*.5)+18,3):
                m=(fr-f)/FPS
                goal=p+forward*(m*o['pace']*sz)+tangent*bend*(1.-cos(.741*m))
                j1=round(n*fr/ref['period'])%n
                sole=V(keyset[3*j1:3*j1+3])*sz
                sole=basis(heading)@sole
                goal.z=surface(goal.x+sole.x,goal.y+sole.y)-sole.z-.00274
                o.location=goal
                putkey(o,'location',fr)
            # Linear travel, with eased root height on the boundaries of individual treads.
            for curve in curves(o):
                for key in curve.keyframe_points:key.interpolation='BEZIER' if curve.array_index==2 else 'LINEAR'
        o['route']=[x,y,heading,f,duration]
    # A clear radius around the stone. People cross the camera at several depths.
    for j in range(22):
        a=tau*j/22+rng.uniform(-.096,.096)
        r=rng.uniform(15.3,27.9)
        x,y=r*cos(a),r*sin(a)
        if (y<0 and abs(x)<14.7) or abs(x)<4.3:continue
        angle=rng.uniform(0,tau)
        for k in range(rng.choice([2,2,3,4])):
            t=angle+2.43*k
            figure(x+.917*cos(t),y+.917*sin(t),t-pi*.5+rng.uniform(-.39,.42))
    for j in range(15):
        side=(-1)**j
        x=rng.uniform(-14.,14.)
        y=5.+1.32*j
        figure(x,y,side*pi/2+rng.uniform(-.147,.147),True)
        if j%3==0:figure(x-.6,y+.87,side*pi/2,True)
    for side in (-1,1):
        for x,y in ((side*9.4,-1.2),(side*12.35,-4.5),(side*6.2,12.08)):
            figure(x,y,0. if side==1 else pi,True)
        for k in range(9):
            y=61.3+k*3.67+rng.uniform(-1.12,1.031)
            x=rng.uniform(1.52,5.26)*side
            figure(x,y,.08 if side==1 else pi,True,464,184)
        for k in range(12):
            x=rng.uniform(66.,125.)
            if 70<x<93:continue
            figure(x,side*rng.uniform(1.89,2.41),pi if side==1 else 0.)
        for j in range(8):
            x=99.2+j*5.17+side*1.31+rng.uniform(-1.55,1.55)+1.43*sin(1.27*j+side*2.41)
            figure(x,side*rng.uniform(.59,2.191),pi/2*side+rng.uniform(-.144,.156),True,760,192)
        for x in (56.,60.,65.5,70.87,76.,81.2,84.217,91.,95.3):
            if (side==-1 and 58<x<69) or 76<x<84:continue
            figure(x,4.37*side,rng.uniform(-.6,.6) if side>0 else pi+rng.uniform(-.65,.65))
    for i in range(17):
        x=rng.uniform(-5.,5.);y=rng.uniform(99.,115.)
        figure(x,y,rng.uniform(0,tau))
    for idx,actor in enumerate(sources):
        if idx not in used:bpy.data.objects.remove(actor,do_unlink=True)
    birds(col)

