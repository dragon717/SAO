"""The 100 m clear height of floor 1. Actual trusses in silhouette behind aerial haze."""
from cinema import *
from surfaces import material,plain
def shell(col,center_y=4800,near_game=False):
    mat,s=material('Atmosphere · floor two underside')
    p=s.node('NewGeometry',-9)
    loc=p.outputs['Position'];normal=p.outputs['Normal']
    distance=s.node('CameraData',-9).outputs['View Distance']
    fade=s.math('MULTIPLY',distance,.0024,x=-6,clamp=True)
    fade=s.ramp(fade,[(0.,.03),(.31,.168),(.68,.42),(1.,.89)],-4)
    cloud=s.noise(loc,.0061,5.2,.627,-8)
    grain=s.noise(loc,.051,5.7,.67,-8)
    weather=s.ramp(s.math('MULTIPLY_ADD',grain,.216,cloud,x=-6),[(.18,(.18,.257,.386)),(.53,(.236,.311,.602)),(.84,(.575,.632,.815))],-5)
    copper=s.product(s.color(-6),weather,-4)
    # Scattered light veils the smaller bays much sooner than the silhouette.
    target=s.ramp(cloud,[(.24,(.357,.591,.904)),(.78,(1.18,1.21,1.227))],-3)
    colr=s.mix(copper,target,fade,x=-2)
    edge=s.node('LayerWeight',-2,inputs={'Blend':.53}).outputs[1]
    colr=s.mix(colr,(.966,.991,1.),s.math('MULTIPLY',edge,.194,x=-1),x=0)
    lit=s.node('Emission',1,inputs=[colr,.964])
    tr=s.node('BsdfTransparent',1)
    light=s.node('LightPath',-1)
    # In Aincrad the daylight function is independent of the shadow cast by the roof.
    comb=s.node('MixShader',3,inputs=[light.outputs['Is Shadow Ray'],lit.outputs[0],tr.outputs[0]])
    s.output(comb.outputs[0],4)
    mat['base']=[.26,.342,.409]
    mat.diffuse_color=(.43,.55,.64,1.)
    rng=random.Random(8260)
    c=V((0.,center_y,0.))
    r=4956.
    a=Batch(c)
    a.lathe((0,0,100.),[(-.035,r),(.713,r)],mat,n=512,c=.541,shade=False)
    # Annuli and cantilevers overlap the underside. The bottom datum remains clear at the tower.
    for j in range(34):
        rr=r-j*55.
        if center_y<0 and j<3:continue
        a.lathe((0,0,100.),[(.0,rr-6),(-1.06,rr-6),(-1.46,rr-5.46),(-1.46,rr-.72),(-.94,rr),(0.,rr)],mat,n=402,c=.575 if j%3 else .347,shade=False,caps=False)
        for k in (13.,31.,43.):
            a.lathe((0,0,100.),[(.0,rr-k-1.),(-.46,rr-k-1.),(-.46,rr-k),(.0,rr-k)],mat,n=386,c=.706,shade=False,caps=False)
    gap=tau/616
    theta=pi*.5 if center_y<0 else -pi*.5
    for j in range(-39,40):
        t=theta+gap*j
        d=polar(t)
        p=d*(r-908)+UP*99.61
        a.box(p,(1813.,3.55 if j%3==0 else 1.87,1.02),mat,.534,t)
        if j%4==0:
            a.box(p-UP*.621,(1809.,2.82,1.44),mat,.419,t)
            for h in range(12):
                u=d*(r-55*h-4)
                a.box(u+UP*98.74,(8.13,6.23,1.46),mat,.387,t)
                a.box(u+UP*97.92,(4.75,4.21,.833),mat,.497,t)
    ob=a.put('Floor 02 · ribbed iron soffit',col,game='ceiling' if near_game else None)
    ob.visible_shadow=False
    return ob
def skyline(col):
    """The hills immediately north of town and a second building silhouette at the horizon."""
    rng=random.Random(751)
    import fields as geo
    y,x=np.mgrid[312.:1944.:165j,-1740.:1740.:349j]
    height=geo.sample(x,y)
    cols=np.empty((*height.shape,3))
    shade=np.clip(.624+.221*geo.fieldnoise(x,y,39.,.74)+.084*geo.fieldnoise(x,y,11.,.317),.263,.927)
    cols[:]=shade[:,:,None]*np.array((.672,.743,.451))
    o=obj_arrays('Meadow · horizon north of town',np.stack((x,y,height),-1),
                 gridfaces(*x.shape),col,'Meadow',np.stack((x,y),-1),cols)
    from groves import sapling
    from library import place,TREES
    fringe=collection('Distant wood and rising ground',col)
    prototypes=[sapling(j,fringe) for j in range(2)]
    used=set()
    for j in range(121):
        px=rng.uniform(-889,791);py=rng.uniform(353.,1224.)
        broad=rng.uniform(7.,67.)
        tall=rng.uniform(5.4,15.7)
        deciduous=rng.random()
        for i in range(rng.randrange(9,34)):
            x=px+rng.gauss(.0,broad)
            y=py+rng.gauss(.0,broad*.617)
            if y<333. or (abs(x)<31. and y<417.):continue
            z=geo.sample(x,y)
            u=tall*rng.uniform(.47,1.38)
            c=rng.choice(((.626,.812,.503),(.663,.707,.464),(.514,.656,.476),(.826,.879,.672)))
            if i<3 and py<772.:
                species=rng.randrange(3)
                t=u/(5.01,4.53,8.739)[species]
                o=place(fringe,TREES[species],(x,y,z-.19),rng.uniform(0,tau),(t*rng.uniform(.731,1.084),t,t),
                    0,2,color=c)
            else:
                k=int(rng.random()<deciduous)
                if k not in used:o=prototypes[k];used.add(k)
                else:o=instance(prototypes[k],fringe,(x,y,z-.11))
                o.location=(x,y,z-.21);o.rotation_euler=(rng.uniform(-.084,.124),.066*sin(x*.23),rng.uniform(.0,tau))
                o.scale=(u*rng.uniform(.57,1.1),u*rng.uniform(.63,.973),u)
                o.color=(*c,1.)
            o['unit']=7
    b=Batch()
    for i in range(47):
        t=tau*i/47+.05
        r=rng.uniform(129.,288.)
        x=r*cos(t);y=r*sin(t)
        if x*x+(y+200.)**2>437**2 or abs(x)<69 or y<-68 or abs(y)<34.:continue
        h=rng.uniform(19.,31.6)
        p=V((x,y,0))
        b.cyl(p+UP*(h*.46),3.6,h*.94,'Rampart',.82,n=8,shade=False)
        b.cyl(p+UP*(h-.65),4.,2.68,'Blocks',.78,n=8,shade=False)
        for j in range(8):
            theta=j*tau/8
            b.box(p+polar(theta,3.76)+UP*(h-.51),(.443,.96,1.782),'Window',.65,rot=theta)
        b.cyl(p+UP*(h+5.1),4.39,9.19,'Slates' if i%3 else 'Tavern roof',.89,n=8,top=.08,shade=False)
        b.rod(p+UP*(h+9.1),p+UP*(h+10.94),.088,'Gilt',n=7,tip=.018)
    b.put('Dormers · landmark towers',col)

