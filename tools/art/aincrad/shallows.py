"""Broken basalt shores, refracted sky and wind-driven capillary waves."""
from cinema import *
import fields as g
from surfaces import material
from library import place
from gardening import crown
from plaza import collider
def lake_water():
    mat,s=material('Lake · dark water and reflected sky')
    pos=s.node('NewGeometry',-12)
    p=pos.outputs['Position']
    lat=s.vec('MULTIPLY',p,(1.26,.38,1.),-10)
    t=s.node('VectorMath',-9,inputs=[lat,(0,0,0)],operation='ADD')
    keys(t.inputs[1],'default_value',[(1302,(0.,0.,0.)),(1493,(1.21,.67,.05))])
    phase=s.noise(t.outputs[0],1.763,3.79,.54,-7,.368)
    ripple=s.noise(t.outputs[0],4.879,2.7,.6,-7,.347)
    cusp=s.noise(t.outputs[0],16.416,2.16,.56,-7,.14)
    n=s.bump(phase,.34,.119,x=-5)
    n=s.bump(ripple,.49,.032,n,x=-4)
    n=s.bump(cusp,.336,.009,n,x=-3)
    inc=s.vec('MULTIPLY',pos.outputs['Incoming'],(-1,-1,-1),x=-7)
    refl=s.node('VectorMath',-2,inputs=[inc,n],operation='REFLECT').outputs[0]
    rotated=s.node('VectorRotate',-1,inputs={'Vector':refl,'Angle':radians(-23.)},rotation_type='Z_AXIS').outputs[0]
    sky=bpy.data.images.load(str(SRC/'kloofendal_38d_partly_cloudy_puresky/sky.hdr'),check_existing=True)
    image=s.node('TexEnvironment',0,image=sky,inputs=[rotated]).outputs[0]
    image=s.vec('MINIMUM',image,(18.,16.,14.),x=1)
    fr=s.node('Fresnel',0,inputs={'IOR':1.334,'Normal':n}).outputs[0]
    current=s.ramp(s.noise(p,.0175,4.65,.62,-6),[(.17,'#03191f'),(.53,'#063a39'),(.92,'#2e6567')],-3)
    sky_r=s.product(image,(.71,.923,1.0),x=2)
    strength=s.math('MULTIPLY_ADD',fr,.26,.026,x=1)
    emission=s.mix(s.product(current,.32,1),sky_r,strength,x=3)
    body=s.principled(current,.083,.41,n,emission,.138,.0,**{'IOR':1.333,'Coat Weight':.87,'Coat Roughness':.036},x=5)
    s.output(body.outputs[0],7)
    mat.use_backface_culling=True
    mat['base']=[.014,.142,.167];mat['rough']=.15;mat['metallic']=.47
def reflection_settings(scene):
    e=scene.eevee
    e.use_raytracing=True
    e.ray_tracing_options.resolution_scale='2'
    e.ray_tracing_options.trace_max_roughness=.318
    e.ray_tracing_options.screen_trace_quality=.51
    e.ray_tracing_options.screen_trace_thickness=.287
    e.ray_tracing_options.use_denoise=True
def surface(col):
    lake_water()
    if '10' in os.environ.get('RAY_TEST',''):
        reflection_settings(bpy.context.scene)
    # The dense near field is both geometry and shading. Swell is travelling, not a scrolling photograph.
    y,x=np.mgrid[1712:2252:321j,731:1520:441j]
    wave=np.sin(.64*x+.29*y)*.048+np.sin(x*.432-y*.514)*.027+.018*np.sin(x*.964-y*.314)
    z=3.04+wave
    xyz=np.stack((x,y,z),axis=-1)
    ob=obj_arrays('Water · low swell',xyz,gridfaces(*x.shape),col,'Lake · dark water and reflected sky',np.stack((x,y),axis=-1))
    ob.hide_probe_plane=True
    ob.shape_key_add(name='Mean surface')
    for j in range(2):
        k=ob.shape_key_add(name='Reflected swell %d'%j,from_mix=False)
        co=xyz.copy();co[:,:,2]=3.04+np.sin(.64*x+.29*y+2.1*(j+1))*.048+np.sin(x*.432-y*.514+j*.87)*.027+.018*np.sin(x*.964-y*.314+j*.53)
        k.data.foreach_set('co',co.astype('f').ravel())
        for f in range(1290,1496,5):
            k.value=.312+.292*sin(.052*(f-1300)+2.094*j)
            k.keyframe_insert(data_path='value',frame=f)
    b=Batch()
    for x0,x1,y0,y1 in [(163,731,1672,3104),(1520,2920,1672,3104),(731,1520,1400,1712),(731,1520,2252,3104)]:
        b.poly([(x0,y0,3.045),(x1,y0,3.045),(x1,y1,3.045),(x0,y1,3.045)],'Lake · dark water and reflected sky')
    b.put('Northeastern water · far bank',col).hide_probe_plane=True
    d=bpy.data.lightprobes.new('Glancing water','PLANE')
    plane=link('Lake · reflection plane',d,col);plane.location=(1060,1952,3.076);plane.scale=(588.,411.,1.)
    d.influence_distance=5.8;d.clip_start=.12
def create(col,solids):
    rng=random.Random(736)
    surface(col)
    wetland=random.Random(72746)
    import banklife
    from relics import course
    for x,y,w,r,height in [(966.,1896.,46.,78.,8.1),(1089.,1932.,56.,45.,5.42),(1070.,2070.,139.,91.,15.7),
                           (1430.,2161.,84.,152.,25.),(702.,2035.,60.,95.,8.2),(1255.,1908.,61.,42.,6.12)]:
        for i in range(45 if x<1000. else 29):
            t=rng.uniform(.0,tau)
            radius=rng.uniform(.25,.86)
            px=x+cos(t)*w*radius;py=y+sin(t)*r*radius
            z=float(g.sample(px,py))
            if z<3.35:continue
            tall=rng.uniform(4.1,15.84)
            distance=math.hypot(px-915.,py-1854.)
            species=rng.choice([0,1,1,2,3,3]) if px<1021 else rng.choice([0,0,2,1,3])
            if species==3:tall*=.734
            if distance<161.:
                oak=banklife.growing(col,rng,px,py,tall,species,distance,solids)
            else:oak=crown(col,rng,px,py,z,tall,species,2,solids)
            if i%5 in (1,3):
                for shrub in range(wetland.randint(1,4)):
                    u=px+wetland.gauss(0.,3.14);v=py+wetland.gauss(0.,2.76)
                    datum=float(g.sample(u,v))
                    if datum<3.31:continue
                    if shrub==0 and i%3==1:
                        crown(col,wetland,u,v,datum-.063,tall*wetland.uniform(.31,.66),wetland.choice([0,1]),2,solids)
                    else:
                        place(col,'shrub_02',(u,v,datum-.092),wetland.uniform(-pi,pi),
                              wetland.uniform(.91,3.66),which=wetland.randrange(4),lod=2,tag='undergrowth')
        for i in range(12):
            t=rng.uniform(.0,tau)
            px=x+cos(t)*w*rng.uniform(.68,1.07);py=y+sin(t)*r*rng.uniform(.7,1.1)
            z=float(g.sample(px,py))
            place(col,'boulder_01',(px,py,z-.56),rng.random()*tau,rng.uniform(1.5,4.1),lod=1,tag='outcrop')
        if x in (1070.,1430.):
            for i in range(3):
                xx=x+rng.uniform(-28.,28.);yy=y+rng.uniform(-7.,8.)
                place(col,'namaqualand_cliff_01',(xx,yy,g.sample(xx,yy)-3.),rng.uniform(-.7,.73),(rng.uniform(2.2,5.83),rng.uniform(2.3,7.61),rng.uniform(2.52,6.97)),lod=1,tag='outcrop')
    for ix,iy,w,d in [(966.,1896.,46.,78.),(1089.,1932.,56.,45.),(1070.,2070.,139.,91.),(1430.,2161.,84.,152.),(702.,2035.,60.,95.),(1255.,1908.,61.,42.)]:
        for k in range(24):
            a=rng.random()*tau
            x,y=ix+w*rng.uniform(.42,.99)*cos(a),iy+d*rng.uniform(.65,.96)*sin(a)
            z=g.sample(x,y)
            if z<2.71:continue
            place(col,'shrub_02',(x,y,z-.134),rng.uniform(0,tau),rng.uniform(1.1,3.41),which=rng.randrange(4),lod=2,tag='undergrowth')
    # Ruined bridge piercing the lake. A missing span exposes the water beyond.
    base=V((904.,1823.,0.))
    yaw=.491
    for j in range(-2,6):
        b=Batch(base,yaw)
        x=j*11.26
        p=V((x,0,0))
        top=8.78 if j not in (1,2) else (5.41 if j==1 else 4.18)
        b.box((x,0,top*.5),(1.98,3.27,top),'Lichen',.717)
        # Course height and depth diverge about a continuous rubble core.
        for layer in range(13):
            base_z=3.16+.427*layer
            if base_z+.28>top:break
            for side in (-1,1):
                n=3 if (layer+j)%2==0 else 2
                for k in range(n):
                    if layer>=8 and k==0 and wetland.random()<.229:continue
                    t=x+((k+.5)/n-.5)*2.05
                    course(b,wetland,t,side*(1.589+wetland.uniform(-.017,.036)),
                           base_z,2.01/n,.211+wetland.random()*.136,.427,
                           wetland.choice(('Rock','Blocks','Lichen','Lichen')))
            if layer<6:
                course(b,wetland,x-1.012,wetland.uniform(-.061,.061),base_z,.19,3.28,.426,'Rock')
        b.box((x,0,top-.163),(2.47,3.79,.412),'Rock',.87)
        if j not in (0,1,2,5):
            b.arcade(x+5.63,0,5.67,4.66,top+2.362,2.76,'Rampart',.73,22,.945)
            b.arch(x+5.63,0,5.67,4.633,.646,3.18,'Blocks',lambda k:rng.uniform(.44,.81),19,.047,.16,.94)
            b.box((x,0,9.66),(2.,2.81,2.91),'Lichen',.81)
            b.box((x+5.63,0,11.114),(11.25,2.934,.209),'Rock',.81)
            for course_idx in range(15):
                for k in range(4):
                    cross=(k-1.5)*.747
                    if k in (0,3) and wetland.random()<.207:continue
                    course(b,wetland,x+(course_idx+.5)*.75,cross,11.15,.74,.741,
                           wetland.uniform(.119,.189),wetland.choice(('Rock','Lichen','Blocks')))
                if wetland.random()<.397:
                    even=wetland.choice((1.,-1.))
                    course(b,wetland,x+(course_idx+.41)*.75,even*1.36,11.278,.746,.377,
                           wetland.uniform(.14,.81),'Lichen')
            for a in range(9):
                height=rng.uniform(.25,.99)
                if wetland.random()<.39:continue
                course(b,wetland,x+a*1.264,1.336,11.244,1.218,.361,height,'Lichen')
        b.box((x,.0,3.432),(2.52,3.83,1.28),'Rock',.496)
        b.box((x,.0,3.134),(2.89,4.147,.438),'Lichen',.287)
        # Wet rubble, rush clumps and the timber caught in the collapsed arches.
        for bank in range(wetland.randint(4,9)):
            side=wetland.choice((-1.,1.))
            azimuth=wetland.uniform(-.611,.611)
            u=x+wetland.gauss(.0,.961);v=side*wetland.uniform(1.64,2.571)
            size=wetland.uniform(.371,1.437)
            if bank==0 and j in (1,3):
                place(col,'dead_tree_trunk_02',b.world((u,v,2.917)),yaw+azimuth,size*.73,lod=1,tag='outcrop')
            else:place(col,'rock_moss_set_02',b.world((u,v,2.83)),yaw+azimuth,size,which=wetland.randrange(7),lod=1,tag='outcrop')
            if wetland.random()>.47:continue
            for stem in range(wetland.randint(21,75)):
                root=V((u+wetland.gauss(.0,.219),v+wetland.gauss(.0,.173),2.737))
                a=wetland.uniform(.0,tau)
                head=root+polar(a,wetland.uniform(.116,.377))+UP*wetland.uniform(.31,1.269)
                wide=polar(a+pi/2,wetland.uniform(.011,.026))
                b.poly((root-wide,root+wide,head),'Seed stalks · transmission' if bpy.data.materials.get('Seed stalks · transmission') else 'Leaf',
                       wetland.choice(((.172,.231,.054),(.281,.236,.063),(.104,.133,.061))))
                if stem%6==1:b.rod(head,head+UP*.133,.018,'Timber',.62,5,tip=.012)
        for k in range(18):
            offset=polar(rng.random()*tau,rng.uniform(1.86,3.16))
            size=rng.uniform(.23,.776)
            b.sphere(p+offset+UP*(2.91+rng.uniform(-.123,.28)),(size,size*.73,size*.51),'Rock',rng.uniform(.36,.83),n=7,h=5,rot=(.17,.18,k*.86))
        if j in (-2,0,1,2,3,5):
            for k in range(7):
                z=top+rng.uniform(-.116,.338)
                b.box((x+rng.uniform(-.88,.93),rng.uniform(-1.48,1.48),z),(.837,.613,rng.uniform(.39,.915)),'Rock',rng.uniform(.39,.73),rot=(rng.uniform(-.31,.32),.28,k*.81))
        # Individual waterline courses and split voussoirs collect scum, grit and vines.
        for dz,sz in ((3.38,.26),(4.22,.18),(5.576,.147)):
            if dz<top:b.box((x,0,dz),(2.16,3.45,sz),'Lichen',rng.uniform(.31,.74))
        for k in range(5):
            b.box((x+rng.uniform(-1.,1.),rng.uniform(-.93,.641),top-.133),(.83,1.74,.526),'Lichen',rng.uniform(.36,.77),rot=(.13,.06,rng.uniform(-.1,.1)))
        if j in (-2,-1,3,4):
            from gardening import ivy
            for offset in (.4,3.6,8.):
                ivy(col,rng,b.world((x+offset,-1.59,11.48)),yaw,rng.uniform(1.23,3.87),rng.uniform(1.,1.97),'ruin')
            for k in range(4):
                p0=b.world((x+rng.uniform(.4,10.6),rng.uniform(-1.1,1.),11.31))
                place(col,'shrub_02',p0,rng.random()*tau,rng.uniform(.32,.766),which=rng.randrange(4),lod=2,tag='undergrowth')
        b.put('Abandoned causeway · '+str(j+3),col,.037,game='ruin',segments=1)
        collider(solids,'Causeway pier',b.world((x,0,top*.5)),(2.16,3.49,top),yaw)
        if j in (-2,-1,3,4):
            collider(solids,'Causeway deck',b.world((x+5.63,0,10.84)),(11.26,2.991,.941),yaw)
            for side in (-1,1):
                if side>0 or j in (3,4):
                    for clump in range(4):
                        centre=b.world((x+wetland.uniform(.57,10.91),side*wetland.uniform(1.04,1.41),11.299))
                        place(col,'grass_medium_01',centre,yaw+wetland.random()*tau,
                              wetland.uniform(.77,1.89),which=wetland.randrange(4),lod=2,tag='undergrowth')
    b=Batch()
    for i in range(2072):
        x=rng.uniform(829.,892.);y=rng.uniform(1777.,1793.)
        z=float(g.sample(x,y))
        if z<2.39 or z>3.47:continue
        t=rng.uniform(0,tau)
        p=V((x,y,z-.13))
        h=rng.uniform(.63,1.69)
        tip=p+polar(t,.155)+V((.123,.0,h))
        b.rod(p,tip,.0094,'Seed stalks · transmission' if bpy.data.materials.get('Seed stalks · transmission') else 'Leaf',(.19,.258,.047),n=4,tip=.004)
        if i%8==1:b.rod(tip,tip+UP*.22,.026,'Timber',.791,n=5,tip=.017)
    b.put('Rushes · landward',col)
    if bpy.data.materials.get('Seed stalks · transmission'):
        banklife.field(col,solids)
    for ob in col.all_objects:
        if ob.type!='EMPTY':ob['unit']=10

