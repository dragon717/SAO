"""Metric middle-distance grasses. Patches share meshes, never a camera-facing card."""
from cinema import *
from library import place
from habitat import lane,soil,trail,path
import fields as g

def pasture_strip(col,idx,unit):
    rng=random.Random(1204+91*unit+idx)
    b=Batch()
    dry=(idx%4)==2 or unit==11 and idx%4==0
    seeds=(idx%3)==1
    pale=(idx%5)==0
    foliage=[(.109,.158,.044),(.128,.176,.058),(.167,.211,.063),(.214,.236,.064),(.25,.306,.104)]
    straw=[(.218,.187,.064),(.346,.272,.103),(.294,.246,.093),(.196,.204,.071),(.327,.298,.094)]
    if unit==10:foliage=[(.053,.138,.033),(.128,.174,.032),(.137,.222,.071),(.093,.137,.054)]
    count=148 if unit==8 else 92
    # Taller tussocks grow towards the centre of a clump, with dry seed stems in isolated groups.
    for j in range(count):
        u=rng.uniform(-1.,1.);v=rng.uniform(-1.,1.)
        root=V((u,v,-.13-.088*rng.random()))
        amount=(1.-.127*(u*u+v*v))*rng.uniform(.78,1.16)
        size=rng.uniform(.316,.657)*amount
        if dry:size*=1.17
        a=rng.uniform(0,tau)
        end=polar(a,rng.uniform(.053,.127))+V((rng.uniform(.048,.161),.0,size))
        width=rng.uniform(.0121,.0472)
        side=polar(a+pi/2,width)
        c=mul(rng.choice(straw if dry else foliage),rng.uniform(.71,1.173))
        if idx%2:
            tip=root+end
            m=tip.lerp(root,.473)+V((-.026,.0,.044))
            b.poly([root-side,root+side,m+side*.717,m-side*.71],'Seed stalks · transmission',[mul(c,.121),mul(c,.126),mul(c,.791),mul(c,.761)])
            b.poly([m-side*.71,m+side*.717,tip],'Seed stalks · transmission',[mul(c,.76),mul(c,.79),c])
        else:
            b.poly([root-side,root+side,root+end],'Seed stalks · transmission',[mul(c,.18),mul(c,.18),c])
        if seeds and j%7==3 and size>.43:
            p=root+end*.67
            b.poly([p-side*.34,p+side*.34,root+end*1.25],'Seed stalks · transmission',rng.choice(straw))
        if pale and j%11==9:
            p=root+end+UP*.008
            tint=rng.choice(('#dad39f','#d5b361','#e1deb1','#a28257'))
            b.poly([p-X*.026,p-Y*.026,p+X*.026,p+Y*.026],'Dyed',tint)
    ob=b.put('Wind on the rise · '+str(idx),col)
    ob['unit']=unit
    v=np.asarray(b.v,np.float32)
    ob.shape_key_add(name='Planted')
    a,b=span(unit)
    for turn in (0.,pi/2):
        delta=v.copy()
        amplitude=np.clip(v[:,2]+.101,.0,1.)**2
        delta[:,0]+=amplitude*.219*np.cos(v[:,0]*.65+v[:,1]*.48+turn)
        delta[:,1]+=amplitude*.061*np.sin(v[:,0]*.33+turn)
        delta[:,2]-=.165*(delta[:,0]-v[:,0])
        key=ob.shape_key_add(name='Travelling gust',from_mix=False)
        key.slider_min=-1.
        key.data.foreach_set('co',delta.ravel())
        for f in range(a-7,b+11,6):
            key.value=.64*cos((f-a)/24*1.72+2.39*idx+turn)+.29*cos((f-a)/24*.84+turn)
            key.keyframe_insert(data_path='value',frame=f)
    return ob
def wind(col,unit,px,py,radius,multiplier,seed):
    rng=np.random.default_rng(seed)
    source=[pasture_strip(col,i,unit) for i in range(11)]
    x=np.asarray(px);y=np.asarray(py);n=len(x)
    height=g.sample(x,y)
    rx=np.maximum(.36,radius)
    dx=(g.sample(x+.5*rx,y)-g.sample(x-.5*rx,y))/rx
    dy=(g.sample(x,y+.5*rx)-g.sample(x,y-.5*rx))/rx
    heat=g.fieldnoise(x,y,8.15,.21)+.5*g.fieldnoise(x,y,3.86,6.3)
    clumps=g.fieldnoise(x,y,2.41)*.61+g.fieldnoise(x,y,5.31,.471)
    # Wind scars and compacted patches depend on the slope and moisture at the roots.
    # Avoid a straight transition between the dense foreground and the broader tufts.
    moisture=.66*g.fieldnoise(x,y,10.44,.115)+.31*g.fieldnoise(x,y,2.77,1.97)
    exposure=g.fieldnoise(x+.35*y,y,29.3,2.17)+.47*g.fieldnoise(x,y,7.08,-.19)
    useful=(dx*dx+dy*dy<.371)&(moisture+.46*exposure+rng.uniform(-.39,.34,n)>-.983)
    if unit==8:
        distance,offset=lane(x,y)
        edge=1.64+rx*.49+.51*clumps+.33*moisture
        useful&=(np.abs(offset)>edge)|(distance<10.)
        # Occasional short clover in the crown of the track and a broken shoulder.
        grazed=(np.abs(offset)<edge+1.66)&(distance>10.)
    else:grazed=np.zeros(n,dtype=bool)
    if unit==9:useful&=(np.abs(x-path(y))>1.86+rx*.32)
    elif unit==10:useful&=(height>2.84)
    elif unit==11:
        useful&=(np.abs(x+138.+26.*np.sin(y*.024)+.205*(y-9300))>2.77)&(np.hypot(x,y-g.LAB[1])>154.)
    used=set()
    for j in np.flatnonzero(useful):
        # Local patches bend around the road. A common eastward gust travels down the valley.
        k=int((x[j]*.227+y[j]*.341+sin(y[j]*.03)+rng.random()*.761)*1.74)%11
        if heat[j]>.416:k=int(rng.choice([1,2,5,6]))
        if heat[j]<-.16:k=int(rng.choice([0,3,4,7,8,9]))
        a=.4*sin(x[j]*1.56+y[j]*2.1)+rng.uniform(-.177,.177)
        breadth=float(rx[j])*rng.uniform(.77,1.15);depth=float(rx[j])*rng.uniform(.83,1.27)
        vigour=1.+.316*clumps[j]+.244*moisture[j]+.153*exposure[j]
        vertical=max(.26,multiplier*vigour)*rng.uniform(.66,1.22)
        if grazed[j]:vertical*=rng.uniform(.37,.86)
        # The first two basis vectors live in the local tangent plane.
        ux=V((1.,.0,dx[j])).normalized()
        nrm=V((-dx[j],-dy[j],1.)).normalized()
        m=Matrix((ux,nrm.cross(ux).normalized(),nrm)).transposed()@basis(a)
        if k not in used:o=source[k];used.add(k)
        else:o=instance(source[k],col,(0,0,0))
        o.rotation_euler=m.to_euler()
        o.scale=(breadth,depth,vertical)
        o.location=(x[j],y[j],height[j]-.037)
        o['unit']=unit
    for j,ob in enumerate(source):
        if j not in used:bpy.data.objects.remove(ob,do_unlink=True)

def swales(col):
    rng=np.random.default_rng(91739)
    # Progressive density by viewing distance. This extends the blade-level foreground
    # from the practical macro set by more than two hundred metres.
    rows=[];across=[];radii=[]
    for a,b,step,width in [(16.,54.,1.216,.96),(52.,110.,1.874,1.49),(108.,185.,2.811,2.19),(181.,291.,4.07,3.14)]:
        for lift in np.arange(a,b,step):
            for lateral in np.arange(-.74*lift-7.,.77*lift+4.,step):
                rows.append(lift+rng.uniform(-.63,.64)*step+1.77*sin(.19*lateral+.71*lift))
                across.append(lateral+rng.uniform(-.61,.64)*step+1.33*cos(.16*lift))
                radii.append(width*rng.uniform(.87,1.36))
    u=np.array(rows);v=np.array(across)
    px=g.GRASS[0]+.789*u+.615*v
    py=g.GRASS[1]+.615*u-.789*v
    wind(collection('01  Meadow · downwind',col),8,px,py,np.array(radii),1.171,8531)
    # Low groundsel in intermittent islands between the ruts. Near the shoulders,
    # the high grass is broken by protruding stones and trampled patches.
    verge=rng.uniform(20.,249.,884)
    vx=g.GRASS[0]+.789*verge
    vy=g.GRASS[1]+.615*verge
    displacement=-lane(vx,vy)[1]+rng.choice([-1.,1.],len(vx))*rng.uniform(1.27,2.93,len(vx))
    vx+=.615*displacement
    vy-=.789*displacement
    wind(collection('01b  Broken verge',col),8,vx,vy,rng.uniform(.237,.66,len(vx)),.77,13479)
    # Wildflowers occupy open pockets along the old road and never grow in its wheel ruts.
    rng2=random.Random(9256)
    b=Batch()
    for j in range(238):
        along=rng2.uniform(29.,167.)
        dx,dy=.789*along,.615*along
        _,centre=lane(g.GRASS[0]+dx,g.GRASS[1]+dy)
        across=-centre+rng2.choice([-1,1])*rng2.uniform(2.36,29.)
        x=g.GRASS[0]+dx+.615*across;y=g.GRASS[1]+dy-.789*across
        h=g.sample(x,y)
        off=lane(x,y)[1]
        if abs(off)<2.47:continue
        for k in range(rng2.randrange(16,31)):
            p=V((x+rng2.uniform(-.91,.91),y+rng2.uniform(-.89,.92),h-.11))
            tip=p+UP*rng2.uniform(.35,.937)+X*rng2.uniform(.013,.216)
            spread=polar(rng2.uniform(0,tau),.047)
            b.poly((p-spread*.51,p+spread*.51,tip),'Seed stalks · transmission',(.071,.152,.026))
            c=rng2.choice(('#cfad59','#9a8f51','#c8b980','#dfdfb2','#b9be9a','#d49d43'))
            b.poly((tip-spread,tip-Y*.036,tip+spread,tip+Y*.024+UP*.018),'Dyed',c)
    ob=b.put('Heads of yarrow and ragwort',col);ob['unit']=8
    for j in range(108):
        along=rng2.uniform(24.,202.)
        _,centre=lane(g.GRASS[0]+.789*along,g.GRASS[1]+.615*along)
        across=-centre+rng2.choice([-1,1])*rng2.uniform(1.71,14.23)
        x=g.GRASS[0]+.789*along+.615*across
        y=g.GRASS[1]+.615*along-.789*across
        if j%3==1:
            o=place(col,'rock_moss_set_01',(x,y,g.sample(x,y)-.182),rng2.uniform(0,tau),
                    rng2.uniform(.31,1.23),which=rng2.randrange(6),lod=2,tag='outcrop')
        else:
            o=place(col,'shrub_02',(x,y,g.sample(x,y)-.071),rng2.uniform(0,tau),
                    rng2.uniform(.61,2.21),which=rng2.randrange(4),lod=2,tag='undergrowth')
        o['unit']=8
    # The outer verge at the ruins and the lake has its own wetland colour.
    u=rng.uniform(-16.,27.,443)
    y=rng.uniform(1374.,1442.,443)
    wind(collection('02  The road · bank',col),9,path(y)+u,y,rng.uniform(.847,1.49,len(u)),1.113,521)
    px=[];py=[]
    for x0,y0,w,h in [(966.,1896.,46.,78.),(1089.,1932.,56.,45.),(1070.,2070.,139.,91.),(702.,2035.,60.,95.)]:
        n=int(.079*w*h)
        x=rng.uniform(-1.,1.,n);angle=rng.uniform(-pi,pi,n)
        px.extend(x0+w*np.cos(angle)*(1.+.18*x))
        py.extend(y0+h*np.sin(angle)*(1.+.151*x))
    px.extend(rng.uniform(821.,917.,628))
    py.extend(rng.uniform(1766.,1806.,628))
    wind(collection('03  Reed beds on the islands',col),10,px,py,rng.uniform(.973,2.16,len(px)),1.241,527)
    # Windmills pass above clustered catch crops. Separate boundaries follow field ownership.
    x,y=np.meshgrid(np.arange(-304.,134.,4.19),np.arange(9274.,9507.,3.73))
    x=x.ravel();y=y.ravel()
    plant=(np.sin(x*.187+y*.113)+np.cos(y*.143)>.31)
    x=x[plant];y=y[plant]
    wind(collection('04  Tolbana · the dry fields',col),11,x+rng.uniform(-1.47,1.47,len(x)),
         y+rng.uniform(-1.31,1.31,len(y)),rng.uniform(2.09,3.84,len(x)),1.412,132)

