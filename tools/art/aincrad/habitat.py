"""First-floor soil, canopy and wind. All root positions are resolved on the survey raster."""
from cinema import *
import fields as g
from surfaces import material,plain
from library import place,geometry,TREES
from gardening import crown
from plaza import collider
def soil(x,y):
    # Millimetres at the worn trail, leaves and roots in the verge.
    return g.sample(x,y)+.018*g.fieldnoise(x,y,.23,4.9)+.014*g.fieldnoise(x,y,.087,3.1)+.073*g.fieldnoise(x,y,2.16,1.73)
def path(y):
    t=y-g.PASS[1];return g.PASS[0]+2.7*np.sin(t*.127)+t*.235+.63*np.sin(.321*t)
def width(y):return 1.25+.237*np.cos(.36*(y-1348.1))+.12*np.sin(y*1.33)
def trail(x,y):
    return g.step(.34,1.31,np.abs(x-path(y))-width(y)+.24*g.fieldnoise(x,y,.33,1.4))
def lane(x,y):
    along=.789*(x-g.GRASS[0])+.615*(y-g.GRASS[1])
    side=.615*(x-g.GRASS[0])-.789*(y-g.GRASS[1])
    trace=side-4.1-12.91*np.sin(along*.0276)-8.41*np.sin(along*.0437)-1.411*np.cos(along*.096)
    return along,trace
def floor_surface():
    m,s=material('Pale pasture · soil / alluvium')
    p=s.node('NewGeometry',-13).outputs['Position']
    uv=s.node('TexCoord',-13).outputs['UV']
    v=s.node('SeparateColor',-11,inputs=[s.color(-13)]).outputs
    fine=s.noise(p,.085,5.,.753,-12,distortion=.36)
    field=s.noise(p,.007,6,.68,-11,distortion=.73)
    turf=s.vec('MULTIPLY',uv,(.381,.381,1.),-11)
    stones=s.vec('MULTIPLY',uv,(.446,.446,1.),-11)
    rock=s.vec('MULTIPLY',uv,(.213,.213,1.),-11)
    distant=s.vec('MULTIPLY',uv,(.0612,.0612,1.),-11)
    grass=s.tex('grass_ground','Diffuse',turf,-9)
    hue=s.ramp(fine,[(.16,(.15,.246,.078)),(.418,(.25,.391,.094)),(.64,(.614,.653,.181)),(.86,(.766,.592,.176))],-8)
    grass=s.product(grass,hue,-7)
    particle=s.tex('aerial_grass_rock','Diffuse',distant,-9)
    green=s.mix(grass,particle,.43,x=-5)
    tone=s.ramp(field,[(.194,(.33,.49,.25)),(.413,(.512,.71,.315)),(.624,(1.,1.,.61)),(.87,(1.,.84,.39))],-4)
    green=s.product(green,tone,-3)
    tussock=s.noise(p,.227,5.,.72,-9,distortion=.317)
    tips=s.ramp(tussock,[(.33,(.298,.402,.147)),(.516,(.71,.871,.495)),(.73,(1.,.917,.587))],-6)
    green=s.mix(green,tips,.57,"MULTIPLY",-2)
    high=s.tex('mossy_rock','Diffuse',rock,-9)
    bed=s.tex('stony_dirt_path','Diffuse',stones,-9)
    # Broader material transitions in damp lake sediment, with distinct near
    # and far photographs. These masks are stored on the surveyed shore mesh.
    mud=s.tex('aerial_mud_1','Diffuse',s.vec('MULTIPLY',uv,(.125,.125,1.),-11),-9)
    leaf=s.tex('forest_leaves_02','Diffuse',s.vec('MULTIPLY',uv,(.333,.333,1.),-11),-9)
    coarse=s.tex('aerial_ground_rock','Diffuse',s.vec('MULTIPLY',uv,(.05,.05,1.),-11),-9)
    band=s.math('SUBTRACT',1.,v[2],x=-5)
    forest=s.mix(leaf,coarse,.36,x=-3)
    bed=s.mix(bed,s.mix(forest,mud,band,x=-1),band,x=1)
    grit=s.mix(s.product(bed,(1.59,1.26,.98),-4),green,v[0],x=-2)
    base=s.mix(grit,high,v[1],x=0)
    # Low frequency light transport from the undulating cloud cover.
    base=s.mix(base,s.ramp(field,[(.276,.33),(.62,1.)],-2),.543,'MULTIPLY',x=1)
    grain=s.mix(s.tex('stony_dirt_path','nor_gl',stones,-9),s.tex('grass_ground','nor_gl',turf,-9),v[0],x=-5)
    grain=s.mix(grain,s.tex('mossy_rock','nor_gl',rock,-9),v[1],x=-3)
    norm=s.node('NormalMap',1,inputs={'Color':grain,'Strength':.81}).outputs[0]
    rough=s.ramp(v[2],[(0.,.311),(.67,.885)],1)
    k=s.principled(s.product(base,(1.56,1.758,1.22),3),rough,normal=norm)
    s.output(k.outputs[0])
def make_ground(col):
    floor_surface()
    patches=[(-208,400,240,304,4),(-848,1280,240,288,4),(720,1648,352,304,3),(-416,9184,800,608,1)]
    def add_grid(name,x,y,near):
        h=g.sample(x,y)
        tint=np.ones((*x.shape,3),'f')
        if near:
            # Keep a strip of unaltered raster at tile boundaries.
            fades=g.step(0,3,np.minimum(np.minimum(x-x.min(),x.max()-x),np.minimum(y-y.min(),y.max()-y)))
            h=h+(soil(x,y)-h)*fades
        if near and 'Daybreak' in name:
            u,v=lane(x,y)
            wav=g.fieldnoise(x,y,.87,.137)*.43
            wear=1.-g.step(1.27,2.53,np.abs(v)+wav)
            wheel=(1.-g.step(.12,.46,np.abs(np.abs(v)-.817)+.096*wav))
            scuff=np.clip(wear*.74+wheel*.27,0.,1.)
            tint[:,:,0]=1.-scuff*g.step(11.,26.,u)*(1.-g.step(119.,157.,u))
        elif near and 'Pass' in name:tint[:,:,0]=trail(x,y)
        elif near and 'Terrace' in name:
            p=x+138+26*np.sin(y*.024)+.205*(y-9300)
            tint[:,:,0]=g.step(1.23,3.17,np.abs(p)+.437*np.sin(y*.46))
        elif near and 'Shore' in name:
            d=h-3.
            tint[:,:,0]=g.step(.22,.77,d+g.fieldnoise(x,y,.25)*.17)
            tint[:,:,2]=g.step(-.06,.52,d)
        else:tint[:,:,0]=1.
        dy,dx=np.gradient(h,y[1,0]-y[0,0],x[0,1]-x[0,0])
        tint[:,:,1]=g.step(.269,.548,np.hypot(dy,dx))*.83
        fs=gridfaces(*x.shape)
        if not near:
            cx=x[:-1,:-1]+8;cy=y[:-1,:-1]+8
            keep=np.hypot(cx,cy-4800)<4998
            for x0,y0,w,d,_ in patches:keep&=~((cx>x0)&(cx<x0+w)&(cy>y0+14)&(cy<y0+d+14))
            fs=fs[keep.ravel()]
        o=obj_arrays(name,np.stack((x,y,h),-1),fs,col,'Pale pasture · soil / alluvium',np.stack((x,y),-1),tint)
        return o
    z,x=np.mgrid[-9600.:640.:641j,-5120.:5120.:641j]
    # y increases to the north; use the exact knots of the shared 16 m atlas.
    y=(334-z)[::-1];x=x[::-1]
    add_grid('First floor · 10,000 m',x,y,False)
    for i,(px,py,w,h,factor) in enumerate(patches):
        # Align the more densely sampled boundaries with the parent grid.
        py+=14
        y,x=np.mgrid[py:py+h:complex(0,int(h*factor/2)+1),px:px+w:complex(0,int(w*factor/2)+1)]
        tag=['Daybreak','Pass','Shore','Terrace'][i]
        ob=add_grid(tag+' · small relief',x,y,True);ob['unit']=8+i
def strands():
    mat,s=material('Seed stalks · transmission')
    p=s.node('NewGeometry',-8).outputs['Position']
    col=s.color(-5)
    noise=s.noise(p,.56,4,.57,-7)
    cloud=s.ramp(noise,[(.21,(.39,.58,.56)),(.72,(1.,1.,.91))],-4)
    shade=s.product(col,cloud,-3)
    n=s.node('NewGeometry',-8).outputs['Normal']
    b=s.principled(shade,.613,0,None,shade,.053,**{'Sheen Weight':.112},x=1)
    t=s.node('BsdfTranslucent',1,inputs={'Color':s.product(shade,(1.82,1.654,.94),0)})
    mix=s.node('MixShader',4,inputs=[.345,b.outputs[0],t.outputs[0]])
    s.output(mix.outputs[0],6)
    plain('Seed hull','#d7aa5c',.674,texture='#9c805b',scale=131,sheen=.24)
def wind_keys(ob,coords,heights,weight,unit,anchors=None):
    # Two travelling waves with incommensurate periods. Roots and support contacts are invariant.
    ob.shape_key_add(name='Unloaded')
    starts,ends=span(unit)
    bend=weight*weight*heights
    for j,(kx,ky,amplitude,period) in enumerate(((.848,.615,.31,97.),(2.76,-1.731,.114,63.))):
        roots=coords if anchors is None else anchors
        phase=roots[:,0]*kx+roots[:,1]*ky+.33*np.sin(roots[:,1]*1.57)
        for q in (0,1):
            osc=np.cos(phase+q*pi*.5)*amplitude
            key=ob.shape_key_add(name='Wind %d · %s'%(j+1,'quadrature' if q else 'in phase'),from_mix=False)
            end=coords.copy()
            end[:,0]+=bend*osc
            end[:,1]+=bend*osc*(.293 if q else -.068)
            end[:,2]-=bend*osc*.23
            key.data.foreach_set('co',end.astype('f').ravel())
            key.slider_min=-1.;key.slider_max=1.
            for f in range(starts-9,ends+14,6):
                key.value=cos(tau*(f-starts)/period+q*pi*.5)
                key.keyframe_insert(data_path='value',frame=f)
def grass(col,center,count,extents,seed,unit,near,offset=(0.,0.),exclude=0.):
    rng=np.random.default_rng(seed)
    rows=7 if near else 5
    x0,y0=center
    u=rng.uniform(-extents[0],extents[0],count)
    v=rng.uniform(-extents[1],extents[1],count)
    mask=(np.hypot(u,v)>exclude)
    x=x0+u+offset[0];y=y0+v+offset[1]
    cover=g.fieldnoise(x,y,1.437,.236)+.5*g.fieldnoise(x,y,.372,2.31)
    zone=1.+.36*cover
    if unit==9:
        road=trail(x,y);mask&=road>rng.uniform(.025,.8,len(x))
        zone*=.26+.74*road
    if unit==8:
        dist=np.hypot(x-x0,y-y0)
        dx=x-x0;dy=y-y0
        # A narrow windfall opens the first blade-level line of sight.
        zone*=.273+.727*g.step(.02,.526,np.abs(dx-.389*dy-.019))+.24*g.step(.91,1.71,dy)
    z=soil(x,y)
    if unit==10:
        mask&=z>2.96
        zone*=1.28
    mask&=rng.random(len(x))<np.clip(.87+.44*cover,.27,1.)
    x=x[mask];y=y[mask];z=z[mask];zone=zone[mask];count=len(x)
    blades=6 if near else 5
    repeat=lambda t:np.repeat(t,blades)
    x=repeat(x)+rng.normal(0,.028,count*blades);y=repeat(y)+rng.normal(0,.026,count*blades)
    z=repeat(z)-rng.uniform(.052,.086,count*blades)
    total=len(x)
    angle=rng.random(total)*tau
    c=np.cos(angle);s=np.sin(angle)
    width=rng.uniform(.0026,.0092,total)*(1. if near else 2.7)
    ht=rng.uniform(.213,.442,total)*repeat(zone)
    ht*=np.where(rng.random(len(ht))<.051,1.46,1.)
    lean=rng.uniform(.085,.583,total)
    pts=np.empty((total,rows,3),'f')
    rgb=np.empty_like(pts)
    tone=repeat(rng.uniform(.61,1.08,count))*rng.uniform(.75,1.116,total)
    dry=repeat(g.step(-.36,.714,g.fieldnoise(x[::blades],y[::blades],1.54,.814)))+.23*rng.random(total)
    for j in range(rows):
        t=(j//2)/((rows-1)*.5)
        side=1. if j%2==0 else -1.
        r=width*(1.-t*.65)*(0. if j==rows-1 else 1.)*side
        sway=ht*(t*t*.179+t*.051)
        pts[:,j,0]=x+c*r-s*lean*ht*t**1.76+sway
        pts[:,j,1]=y+s*r+c*lean*ht*t**1.76+.13*sway
        pts[:,j,2]=z+ht*(t-.214*lean*t*t)+r*.52
        value=(.17+.83*t**.68)*tone
        rgb[:,j,0]=(.079+.256*dry)*value
        rgb[:,j,1]=(.163+.193*dry)*value
        rgb[:,j,2]=(.034+.031*dry)*value
    topology=np.array([[0,1,3],[0,3,2],[2,3,5],[2,5,4],[4,5,6]] if near else [[0,1,3],[0,3,2],[2,3,4]],np.int32)
    faces=(np.arange(total,dtype=np.int32)[:,None,None]*rows+topology).reshape(-1,3)
    obj=obj_arrays('Windrow · '+str(seed),pts,faces,col,'Seed stalks · transmission',colors=rgb)
    obj['unit']=unit
    if near or unit==8:
        weight=np.tile((np.arange(rows)//2)/((rows-1)*.5),total)
        wind_keys(obj,pts.reshape(-1,3),np.repeat(ht,rows),weight,unit)
    if unit==8 and near:dew(col,obj,pts,unit)
    return obj
def dew(col,obj,pts,unit):
    """Contact lines are attached to the blade's corresponding deformed triangle."""
    mat,s=material('Dew · contact angle')
    k=s.principled((.22,.39,.17),.069,.021,trans=.91,**{'IOR':1.333,'Coat Weight':.326,'Coat Roughness':.034})
    s.output(k.outputs[0])
    rng=np.random.default_rng(93)
    b=Batch()
    # Each mapping records the blade vertices used by this bead, with barycentric weights.
    anchors=[]
    near=np.where((pts[:,0,1]>g.GRASS[1]-.21)&(pts[:,0,1]<g.GRASS[1]+2.26)&(np.abs(pts[:,0,0]-g.GRASS[0])<1.28))[0]
    pick=rng.choice(near,min(len(near),916),replace=False)
    for ix in pick:
        row=pts[ix]
        pair=int(rng.choice((2,4,4)))
        u=rng.uniform(.04,.977)
        t=rng.uniform(.021,.979)
        va,vb,vc=(pair,pair+1,pair+2)
        weights=((1.-u)*(1.-t),(1.-u)*t,u)
        anchor_index=ix*7+np.array([va,vb,vc])
        pt=V(np.dot(weights,row[[va,vb,vc]]))
        axis=V(row[vc]-row[va]).normalized()
        tangent=V(row[vb]-row[va]).normalized()
        n=axis.cross(tangent).normalized()
        if n.z<0:n=-n
        rad=.000332+.00086*rng.uniform()**2
        old=len(b.v)
        b.sphere(pt+n*(.32*rad),(rad*.867,rad,rad*rng.uniform(1.11,1.78)),mat,n=7,h=5,rot=UP.rotation_difference(axis).to_matrix())
        anchors.append((old,len(b.v),anchor_index,weights))
    o=b.put('First light · dew held on the grass',col)
    if not o:return
    o['unit']=unit
    initial=np.asarray(b.v,np.float32)
    o.shape_key_add(name='Rest')
    for source in list(obj.data.shape_keys.key_blocks)[1:]:
        target=o.shape_key_add(name=source.name,from_mix=False)
        delta=np.empty_like(pts)
        source.data.foreach_get('co',delta.ravel())
        delta=(delta-pts).reshape(-1,3)
        out=initial.copy()
        for i,j,idx,weights in anchors:out[i:j]+=np.dot(weights,delta[idx])
        target.data.foreach_set('co',out.ravel())
        target.slider_min=-1.;target.slider_max=1.
        fc=next(fc for fc in curves(obj.data.shape_keys) if fc.data_path==source.path_from_id('value'))
        for point in fc.keyframe_points:
            target.value=point.co.y
            target.keyframe_insert(data_path='value',frame=point.co.x)

def stalk(col,unit,center,n,seed,rx,ry,offset=0.):
    rng=random.Random(seed);b=Batch();stiff=[];anchors=[]
    def weight(f):
        stiff.extend([f]*(len(b.v)-len(stiff)))
    for j in range(n):
        x=center[0]+rng.uniform(-rx,rx);y=center[1]+rng.uniform(-ry,ry)+offset
        root=V((x,y,soil(x,y)-.06))
        ht=rng.uniform(.317,.754)*(.82+.21*sin(x*1.74+y*3.1))
        t=rng.uniform(-pi,pi)
        out=polar(t,.11*ht)+V((.14*ht,.0,ht))
        # An ear and its awns ride the same gust as their supporting stem.
        # Each grain starts on one ring of the curved stalk, including at the gust extrema.
        knots=(0.,.236,.496,.74,.81,.848,.886,.924,.962,1.)
        shaft=[root+out*u+V((.11*ht*(u-1)*u,0,0)) for u in knots]
        b.tube(shaft,[.00186-.00112*u for u in knots],'Seed stalks · transmission',(.212,.225,.043),n=5)
        for u in knots:stiff.extend([u]*5)
        for i in range(6):
            p=shaft[-1-i]
            v=polar(t+i*2.39,.0051+.0044*.5*(1.+sin(j*.64+i)))+V((.001,.0,.015+.0046*cos(j*.66-i)))
            b.rod(p,p+v,.00194,'Seed hull',rng.uniform(.42,.9),n=5,tip=.00065)
            b.rod(p+v,p+v*1.74,.00037,'Seed hull',.88,n=3,tip=.00009)
            weight(knots[-1-i])
        anchors.extend([(x,y)]*(len(stiff)-len(anchors)))
    o=b.put('Wild oat · '+str(seed),col);o['unit']=unit
    wind_keys(o,np.asarray(b.v,dtype='f'),np.full(len(stiff),.453,dtype='f'),np.array(stiff,dtype='f'),unit,np.asarray(anchors,'f'))
def meadow(col):
    strands()
    grass(col,g.GRASS,7800,(3.9,5.3),763,8,True,(.64,2.8))
    grass(col,g.GRASS,23900,(8.42,10.21),891,8,False,(2.18,10.5),2.)
    grass(col,g.PASS,15184,(10.,23.),172,9,False,(2.,6.4))
    grass(col,g.PASS,4441,(4.8,13.),690,9,True,(1.,3.3))
    grass(col,(866.,1781.),5892,(16.,8.),380,10,False)
    stalk(col,8,g.GRASS,327,6692,4.,5.6,2.6)
    rng=random.Random(432)
    for i in range(160):
        x,y=g.GRASS
        dx=rng.uniform(-4.2,4.3);dy=rng.uniform(-.4,7.1)
        if i<25:dx=rng.uniform(-.33,1.17);dy=rng.uniform(.48,2.05)
        key=rng.choice(('dandelion_01','celandine_01','flower_gazania','grass_medium_01'))
        if i==0:dx=.302;dy=.834;key='dandelion_01'
        px=x+dx;py=y+dy
        scale=(rng.uniform(1.26,2.116) if key!='flower_gazania' else rng.uniform(2.67,4.093))
        which=rng.randrange(4)
        if i==0:which=0;scale=2.14
        if i in (7,17):px-=.693;scale*=.56
        if i==13:px+=.47
        if key=='flower_gazania':scale*=.76
        flower=place(col,key,(px,py,soil(px,py)-.024),rng.random()*tau,scale,which,0,tag='')
        flower['unit']=8
        yaw=flower.rotation_euler.z
        for f in range(990,1168,7):
            phase=px*.848+py*.615-tau*(f-997)/97.
            flower.rotation_euler=(.046*cos(phase-1.62),.068*sin(phase)+.034*cos(phase*1.47),yaw)
            putkey(flower,'rotation_euler',f)

