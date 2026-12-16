"""An original macro study: a bench-built optical coupler waking up in the dark."""
from cinema import *
from surfaces import plain, pbr, lamp, material
def create(scene,continuous=False):
    rng=random.Random(7102)
    scene.view_settings.exposure=-.28
    scene.eevee.use_raytracing=True;scene.eevee.ray_tracing_options.screen_trace_thickness=.004
    scene.eevee.ray_tracing_options.screen_trace_quality=.55
    scene.eevee.fast_gi_distance=.35
    scene.eevee.volumetric_end=1.55
    scene.eevee.bokeh_max_size=202
    scene.eevee.use_bokeh_jittered=False
    world(scene,(.063,.108,.158),.24)
    optics(scene,.84,.19,.56,.028)
    desk=collection('01  Desk · without power')
    box=collection('02  Machined housing · 74 mm')
    iris=collection('03  Objective · floating cells')
    dust=collection('04  Dust inside the hood')
    lamps=collection('05  Bench lighting')
    rig=collection('06  Probe')
    pbr('Desk','weathered_brown_planks',1.52,(.34,.24,.205),.73,normal=.72,weather=.53)
    plain('Cerakote','#292e32',.33,.73,texture='#6a6a6a',scale=2555,bump=.35)
    plain('Ebonite','#272728',.55,.08,texture='#535353',scale=1376,bump=.58)
    plain('Brushed','#84817e',.24,.91,texture='#70706c',scale=1954,bump=.34)
    plain('Burnished','#a47f54',.32,.84,texture='#4e4838',scale=622,bump=.26)
    plain('Anodised','#41474c',.33,.82,texture='#4d4d4a',scale=779,bump=.21)
    plain('Japan black','#101215',.27,.47,texture='#666665',scale=863,bump=.14,coat=.21)
    plain('Lettering','#ded3b9',.58,.32,texture='#50483d',scale=762,bump=.13)
    plain('Silica','#666761',.57,.09)
    lamp('Sodium','#ff994a',6.8)
    lamp('Gas','#8cdffa',11.)
    lamp('Die','#99eaff',1.)
    lamp('Cathode','#3180bf',1.,True)
    def pulse(name,values):
        k=next(n for n in bpy.data.materials[name].node_tree.nodes if n.type=='EMISSION')
        keys(k.inputs['Strength'],'default_value',values)
    pulse('Die',[(1,.02),(22,.03),(41,3.8),(57,2.6),(81,4.5),(99,11),(105,42),(108,141)])
    pulse('Cathode',[(1,.03),(46,.09),(68,3.4),(80,6.9),(93,3.2),(101,8.1),(108,68)])
    # The coupler sits on a worn workbench. Scale is metres even for the knurled collar.
    a=Batch()
    a.box((0,.09,-.03),(1.96,1.18,.058),'Desk')
    a.box((.06,.45,.24),(2,.056,1.1),'Ebonite')
    for j in range(12):
        x=rng.uniform(-.48,.6)
        a.box((x,.35,.051),(rng.uniform(.015,.109),.091,rng.uniform(.075,.25)),'Anodised')
        for _ in range(rng.randrange(1,6)):
            a.cyl((x+rng.uniform(-.016,.016),.302,rng.uniform(.019,.167)),.001*rng.uniform(.4,2.6),.003,rng.choice(('Sodium','Sodium','Gas')),n=18,rot=(pi/2,0,0))
    a.put('Tool shelf · out of focus',desk,.0005)
    a=Batch()
    for j in range(4):
        x0=-.067-.011*j
        a.tube([(x0-.052*sin(i*.129+j*.034),i*.0032-.20,.003+max(0.,(.068-i*.001))*abs(sin(i*.028))+j*.003) for i in range(139)],.0027,'Ebonite',n=12)
    for x in [.125,.131,.137]:
        a.tube([(x-.026*sin(i*.119),i*.0042-.217,.004+.008*abs(sin(i*.11))) for i in range(128)],.00165,'Ebonite',n=10)
    for i in range(5):
        x,y=rng.choice([-1,1])*rng.uniform(.087,.175),rng.uniform(-.129,.021)
        a.torus((x,y,.001),rng.uniform(.005,.012),.00125,'Brushed',n=44)
    a.put('Sleeved leads and washers',desk)
    a=Batch()
    a.box((.005,.069,.046),(.169,.115,.088),'Cerakote')
    a.box((.005,.067,.092),(.167,.109,.006),'Anodised')
    a.box((.005,.046,.051),(.162,.092,.084),'Japan black')
    for x in [-.063,.063]:
        a.box((x,.048,.004),(.018,.082,.008),'Ebonite')
    casing=a.put('CNC · casing',box,.0025,segments=5)
    if continuous:
        cutter=Batch()
        cutter.rod((0,-.018,.049),(0,.189,.049),.0173,'Carbon' if bpy.data.materials.get('Carbon') else 'Pitch',n=96)
        cut=cutter.put('Bore · negative',box);cut.hide_render=True;cut.display_type='WIRE'
        mod=casing.modifiers.new('Optical bore','BOOLEAN')
        mod.object=cut;mod.operation='DIFFERENCE';mod.solver='EXACT';mod.use_self=True
    a=Batch()
    for i in range(28):
        a.box((-.054+i*.00429,.08,.095),(.0018,.066,.0006),'Pitch')
    for x in [-.063,.065]:
        for z in [.013,.081]:
            a.cyl((x,.009,z),.0033,.005,'Anodised',n=36,rot=(pi/2,0,0))
            a.cyl((x,.0063,z),.00158,.0008,'Pitch',n=6,rot=(pi/2,0,0),shade=False)
        for j in range(11):
            a.box((x,.011,.03+.0031*j),(.018,.003,.0014),'Pitch')
    for j in range(3):
        a.cyl((.06+.005*j,.009,.067),.00105,.005,'Sodium' if j==2 else 'Die',n=24,rot=(pi/2,0,0))
    a.put('Louvres · recessed controls',box,.00017)
    hub=V((0,0,.049))
    norm=Euler((pi/2,0,0)).to_matrix()
    def axial():return Batch(hub,norm)
    def xyz(x,z):return (x[0],-z,x[1]+hub.z)
    def ring(b,rad,depth,thickness,top,m,n=144):
        b.lathe((0,0,0),[(depth,rad),(top,rad),(top,rad-thickness),(depth,rad-thickness),(depth,rad)],m,n,shade=False,caps=False)
    a=axial()
    ring(a,.043,-.023,.011,.025,'Japan black')
    for r,d,t,z,m in [
        (.046,-.006,.013,.002,'Cerakote'),(.045,.002,.008,.004,'Burnished'),
        (.044,.004,.008,.008,'Brushed'),(.0456,.008,.006,.020,'Ebonite'),
        (.044,.020,.004,.023,'Cerakote'),(.0445,.023,.006,.02368,'Brushed'),
        (.0426,.0239,.006,.026,'Cerakote'),(.0419,.026,.011,.033,'Anodised'),
        (.042,.033,.007,.0336,'Burnished'),(.0416,.0336,.008,.035,'Cerakote'),
        (.041,.035,.010,.036,'Japan black'),(.0404,.036,.0095,.0362,'Anodised'),
        (.0308,.034,.0012,.0364,'Brushed'),(.0301,.029,.006,.034,'Japan black'),
        (.0273,.031,.001,.0336,'Burnished')]:
        ring(a,r,d,t,z,m)
    for i in range(9):ring(a,.0276-i*.00034,.0286+i*.00053,.00048,.02909+i*.00053,'Cerakote')
    for r in [.0399,.0384,.0312,.0293,.0288]:
        a.torus((0,0,.03627 if r>.03 else .03394),r,.00011,'Brushed' if r==.0399 else 'Japan black',n=160)
    a.put('Seven rings of ground alloy',box,.000076,segments=2)
    a=axial()
    for i in range(168):
        t=i*tau/168
        a.box(polar(t,.04588)+UP*.014,(.00121,.00091,.0102),'Cerakote',(.59+.34*rng.random()),rot=t)
        a.box(polar(t,.04187)+UP*.0294,(.00048,.00058,.0051),'Japan black',rot=t)
        a.box(polar(t,.0378 if i%14 else .0372)+UP*.03629,(.00117 if i%7 else .0022,.00018,.000062),'Lettering' if i%7==0 else 'Brushed',.54,rot=t)
    for i in range(12):
        ang=i*tau/12+.09
        p=polar(ang,.0336)
        a.cyl(p+UP*.0363,.00069,.00026,'Brushed',n=20)
        a.cyl(p+UP*.03646,.00043,.00012,'Pitch',n=6,shade=False)
    for i in range(470):
        t=rng.uniform(0,tau);p=polar(t,rng.uniform(.031,.040))
        a.box(p+UP*.036285,(rng.uniform(.000031,.00077),rng.uniform(.000005,.000029),.000004),'Brushed',rng.uniform(.31,.92),rot=rng.uniform(-1,1)+t)
    # Directional wear accumulates where fingers grip either side of the retaining ring.
    wear=random.Random(31721)
    for i in range(961):
        t=wear.choice((.841,1.031,2.716,3.094,5.618))+wear.gauss(0,.117)
        r=wear.uniform(.03084,.03967)
        rr=polar(t,r)
        w=wear.uniform(.00001,.000071)
        a.box(rr+UP*.036289,(w,wear.uniform(.000047,.00089),.000009),'Brushed' if i%3 else 'Japan black',wear.uniform(.231,.83),rot=t+.234*wear.random())
    for i in range(28):
        t=2.832-i*tau/87
        a.box(polar(t,.03326)+UP*.036344,(.000914 if i%3==0 else .000409,.000127,.000022),'Lettering',.761,rot=t)
    a.put('Milled grip · registration · wear',box,.000024,segments=2)
    plain('Numeral','#d5c7a4',.61,.21,vertex=False,texture='#685947',scale=556)
    # The brass ring is an iris scale: true one-stop progression with a fixed witness mark.
    marks=('1.4','2','2.8','4','5.6','8','11','16','22','32')
    for j,t in enumerate(marks):
        a0=2.832-j*tau/29.
        data=bpy.data.curves.new(t,'FONT');data.body=t;data.size=.00187
        data.align_x='CENTER';data.align_y='CENTER';data.materials.append(bpy.data.materials['Numeral'])
        label=link('Witness '+t,data,box)
        label.rotation_euler=(norm@basis(a0-pi/2)).to_euler()
        label.location=xyz(polar(a0,.03464),.03639)
    a=axial()
    if not continuous:a.cyl((0,0,.002),.036,.003,'Pitch',n=96)
    ring(a,.0278,.003,.014,.014,'Cerakote')
    for j in range(36):
        if j in (7,8,19,20,21,28):continue
        a.lathe((0,0,0),[(.021,.02472),(.02176,.02444)],'Cathode',n=12,c=.21+.14*sin(2.5*j),shade=True,caps=False,a0=j*tau/36+.021,arc=.132)
    ring(a,.02065,.013,.00022,.01513,'Brushed')
    for j in range(22):
        rr=.0141-(j*.00046)
        ring(a,rr,.001,.00036,.002+.00038*j,'Japan black' if j%5 else 'Anodised',n=88)
    for j in range(9):
        ang=j*tau/9
        pat=[(r*cos(ang+da),r*sin(ang+da),.019-d*.001) for r,da,d in [(.0054,-.09,0),(.022,-.48,.75),(.022,.33,1),(.0054,.61,.28)]]
        a.poly(pat,'Anodised' if j%3 else 'Cerakote',rng.uniform(.2,.485))
        a.rod(pat[0],pat[1],.000046,'Brushed',.38)
    a.put('Iris · nine leaves & baffle',iris)
    a=axial()
    if not continuous:a.cyl((0,0,.008),.0036,.0001,'Die',n=88)
    for i in range(190):
        ang=tau*i/190+.063
        p=polar(ang,rng.uniform(.0065,.02295))
        radial=rng.uniform(.0002,.0027)
        # The image-side focal surface curves away at the rim.
        z=.0213+.0054*sqrt(max(0,1.-(p.length/.025)**2))
        q=p+polar(ang,radial)
        z2=.0213+.0054*sqrt(max(0,1.-(q.length/.025)**2))
        radius=rng.uniform(.000018,.000076);strength=rng.uniform(.02,.99)
        bent=(p+q)*.5+polar(ang+pi*.5,radial*.19*sin(ang*2.1+i*.11))
        if continuous:
            if (i*31)%47>18 or (1.65<ang<2.1) or (4.11<ang<4.56):continue
            radius*=.616+.241*sin(ang*5.+.55)
            strength*=.241+.573*sin(ang*.5)**2
            q=p+polar(ang+sin(i*53)*.94,radial*(.265+.187*sin(i*.436)))
            z2=.0213+.0054*sqrt(max(0,1.-(q.length/.025)**2))
            bent=(p+q)*.5+polar(ang+pi*.5,radial*.127*sin(ang*2.1+i*.11))
        if i%5 in (0,3,4):
            v=[(1-u)**2*(p+UP*z)+2*(1-u)*u*(bent+UP*((z+z2)*.5))+u*u*(q+UP*z2) for u in np.linspace(0.,1.,7)]
            a.tube(v,[radius*(.16+.75*sin(pi*u)**.6) for u in np.linspace(0.,1.,7)],'Cathode',strength*.68,n=5)
        elif i%3:
            a.sphere(p+UP*z,radius*1.62,'Cathode',strength*.91,n=7,h=4)
    for ang in [.1,2.19,4.21]:
        a.lathe((0,0,0),[(.023,.0223),(.02307,.02202)],'Die',52,shade=False,caps=False,a0=ang,arc=.38)
    ions=a.put('Cyan · optical link',iris)
    ions.data.transform(Matrix.Translation(-hub))
    ions.location=hub
    keys(ions,'rotation_euler',[(1,(0,0,0)),(51,(0,0,0)),(74,(0,-.061,0)),(107,(0,-.27,0))])
    keys(ions,'scale',[(1,(1,1,1)),(34,(1,1,1)),(72,(.982,.942,.982)),(88,(1.012,.987,1.012)),(105,(1.05,1.057,1.05))])
    # Fresnel layer. Real area-light reflections and a semi-transparent convex surface.
    m,s=material('Magnesium fluoride')
    p=s.node('TexCoord',-6).outputs['Object'];n=s.noise(p,1650,4.1,.68,-5)
    k=s.principled((.019,.078,.104),.084,.51,s.bump(n,.021,.000019),**{'Coat Weight':.94,'Coat Roughness':.061})
    tr=s.node('BsdfTransparent',4,inputs=[(.81,.913,.98)])
    fr=s.node('Fresnel',-1,inputs={'IOR':1.6}).outputs[0]
    weight=s.math('MULTIPLY_ADD',fr,.79,.25,x=1)
    if continuous:
        # The virtual entrance pupil crosses the front element. Move its specular
        # contribution off the sensor continuously over the last 18 mm of travel.
        distance=s.node('CameraData',-4).outputs['View Distance']
        fall=s.ramp(distance,[(0.,.0),(.002,.0),(.007,.081),(.012,.516),(.0215,1.)],-2)
        weight=s.math('MULTIPLY',weight,fall,x=2)
        neutral=s.mix((1.,1.,1.),(.825,.912,.984),fall,x=1)
        s.t.links.new(neutral,tr.inputs[0])
    mix=s.node('MixShader',6,inputs=[weight,tr.outputs[0],k.outputs[0]])
    s.output(mix.outputs[0],8)
    m.surface_render_method='BLENDED';m.use_transparent_shadow=False
    a=axial()
    a.lathe((0,0,0),[(.026+.006*cos(j/37*pi/2),.0261*sin(j/37*pi/2)) for j in range(37,-1,-1)],m,n=176,shade=True,caps=False)
    glass=a.put('AR coat · Fresnel',iris);glass.visible_shadow=False
    a=axial()
    for i in range(700):
        r=.0259*sqrt(rng.random());t=rng.uniform(0,tau)
        p=polar(t,r)+UP*(.026+.006*sqrt(1-(r/.0261)**2)+.00001)
        grain=.000009+rng.random()**6*.000074;density=rng.uniform(.05,.76)
        if not continuous or r>.006:a.sphere(p,grain,'Silica',density,n=5,h=3)
    a.put('Cleaning traces',iris)
    a=Batch()
    for i in range(640):
        a.sphere((rng.uniform(-.288,.28),rng.uniform(-.265,.17),rng.uniform(-.01,.35)),rng.uniform(.000016,.000103),'Silica',rng.uniform(.07,.61),n=5,h=3)
    specks=a.put('Suspension',dust)
    keys(specks,'location',[(1,(-.009,0,.002)),(110,(.008,.01,.025))])
    def key(name,loc,flux,c,w,h):
        return light(lamps,name,loc,hub,flux,c,w,h)
    key('Venetian · warm',(-.182,.052,.175),3.62,'#ffab62',.165,.035)
    key('Top · cool',(.062,-.085,.195),1.17,'#ceebff',.116,.012)
    key('Iris edge',(.082,-.042,.053),.212,'#6eaeff',.017,.083)
    key('Ribbon',(-.115,-.148,.095),.228,'#ffc388',.023,.098)
    key('Soft return',(-.065,-.18,.126),.107,'#f1faff',.19,.12)
    diode=light(lamps,'Electronic arc',(.0,-.033,.049),None,.01,'#7bddff',.006,kind='POINT',shadow=False)
    keys(diode.data,'energy',[(1,0),(24,.00003),(41,.00098),(66,.00081),(90,.0036),(102,.014),(107,.142),(110,.54)])
    for i,angle in enumerate((.29,2.38,4.4)):
        pt=polar(angle,.0229)
        led=light(lamps,'Coating bounce '+str(i+1),xyz(pt,.037),None,.001,'#47c5ff',.007,kind='POINT',shadow=False)
        led.data.specular_factor=.121
        keys(led.data,'energy',[(1,.0),(24+i*3,.0),(43+i*2,.0027),(55,.0019),(71,.0158),(81,.0131),(91,.0214),(100,.0276),(105,.057),(108,.151)])
    rim=light(lamps,'Sapphire · bezel spill',(.0,-.062,.062),hub,.0,'#36c0ff',.052,.026,shadow=False)
    rim.data.specular_factor=.132
    keys(rim.data,'energy',[(1,0.),(31,0.),(49,.0041),(65,.031),(71,.058),(79,.047),(91,.081),(102,.147),(108,.384)])
    camera(scene,rig,1,[
        (0,(-.089,-.226,.105),(.016,-.026,.051),.210,-4.1,52,4.6),
        (.31,(-.056,-.205,.079),(.009,-.026,.049),.175,-2.3,52,5.2),
        (.58,(-.027,-.169,.061),(.001,-.028,.049),.140,-1.1,52,5.5),
        (.78,(-.007,-.138,.052),(0,-.027,.049),.111,-.4,52,5.6),
        (.9,(-.001,-.103,.0495),(0,-.026,.049),.081,0,52,7.1),
        (1,(0,-.038,.049),(0,-.014,.049),.03,.13,45,11.),
    ],sway=.0001,bank=.012,clip=(.00032,5),steps=2)

