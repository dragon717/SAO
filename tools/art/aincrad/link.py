"""Transit between two luminous interfaces. A macro dolly inside a 72 cm optical bench."""
from cinema import *
from surfaces import lamp,plain,material,pbr
def create(scene):
    rng=random.Random(947742)
    e=scene.eevee
    e.use_fast_gi=True;e.fast_gi_method='AMBIENT_OCCLUSION_ONLY';e.fast_gi_distance=.035
    e.motion_blur_steps=2;e.volumetric_end=.78;e.volumetric_start=.0012;e.volumetric_tile_size='8'
    e.volumetric_samples=84;e.use_volumetric_shadows=False
    e.bokeh_max_size=142
    scene.render.motion_blur_shutter=.615
    scene.view_settings.exposure=-.62
    world(scene,(.093,.18,.231),.37)
    optics(scene,.69,.275,.67,.061)
    plain('Black anodise','#2c333a',.25,.762,texture='#4e4a47',bump=.36,scale=917)
    plain('Optical brass','#c58c51',.254,.79,texture='#5f5349',bump=.24,scale=1223)
    plain('Sleeve','#7a878b',.218,.82,texture='#646461',bump=.21,scale=2257)
    plain('Rubber','#302f2e',.66,.08,texture='#6a6a64',bump=.36,scale=441)
    plain('Carbon','#18222b',.389,.53,texture='#929291',bump=.16,scale=1067)
    plain('Sheath','#3a6d78',.14,.61,texture='#757780',bump=.028,scale=1337,coat=.69)
    lamp('Pilot','#8ce7ff',6.,True)
    lamp('Arc gold','#ffad62',3.,True)
    lamp('Transmit','#fff1c6',5.,True)
    lamp('Spall','#9bc5dc',.91,True)
    # Per-fibre attenuation and local dirt on the glass. Do not flatten emission into an unlit line.
    for name in ('Pilot','Arc gold','Transmit'):
        m=bpy.data.materials[name]
        ns=Nodes(m.node_tree,False)
        em=next(x for x in m.node_tree.nodes if x.type=='EMISSION')
        source=em.inputs[0].links[0].from_socket
        pos=ns.node('TexCoord',-10).outputs['Object']
        rust=ns.noise(pos,352.3,3.8,.71,-7)
        pulse_gain=ns.ramp(rust,[(.19,.031),(.4,.139),(.54,.75),(.681,.96)],x=-5)
        tint2=ns.ramp(ns.noise(pos,40.1,4.,.62,-8),[(.18,(.32,.55,.71)),(.63,(.95,.85,.63)),(.89,(1.,1.,1.))],x=-5)
        gain=ns.product(pulse_gain,tint2,-4)
        ns.t.links.new(ns.product(gain,source,1),em.inputs[0])
    for name in ('Optical brass','Sleeve','Black anodise','Sheath'):
        m=bpy.data.materials[name];ns=Nodes(m.node_tree,False)
        k=next(x for x in m.node_tree.nodes if x.type=='BSDF_PRINCIPLED')
        base=k.inputs['Base Color'].links[0].from_socket
        pos=ns.node('TexCoord',-10).outputs['Object']
        scratch=ns.vec('MULTIPLY',pos,(4.5,.71,5.3),x=-9)
        g=ns.noise(scratch,386.,4.2,.63,x=-8,distortion=.29)
        chips=ns.ramp(g,[(.26,.21),(.445,.38),(.49,.96),(.697,.66),(.74,.093)],x=-7)
        norm=ns.bump(g,.143,.000047,k.inputs['Normal'].links[0].from_socket,x=2)
        nr=ns.math('MULTIPLY_ADD',g,.385,.056,x=-5)
        ns.t.links.new(norm,k.inputs['Normal']);ns.t.links.new(nr,k.inputs['Roughness'])
        ns.t.links.new(ns.product(base,chips,3),k.inputs['Base Color'])
    def pulse(name,values):
        n=next(n for n in bpy.data.materials[name].node_tree.nodes if n.type=='EMISSION')
        keys(n.inputs['Strength'],'default_value',values)
    pulse('Pilot',[(109,25.),(118,4.1),(134,10.),(158,14.2),(175,4.)])
    pulse('Transmit',[(109,.32),(142,.71),(155,1.6),(164,3.2),(172,11.),(180,53.)])
    body=collection('01  Ferrules · inspection bore')
    guide=collection('02  Glass · waveguides')
    if scene.get('stage')=='entry':clamps(collection('02b  Ceramic guides · fibre termination'))
    trace=collection('03  Refractions · light chamber')
    rig=collection('04  Probe')
    def centre(y):return V((.0062*sin(y*14.1)-.002,y,.0032*sin(y*19.+.07)))
    def at(y,t,r):return centre(y)+V((r*cos(t),0.,r*sin(t)))
    def axial(y):return Batch(centre(y),Euler((-pi/2,0.,0.)).to_matrix())
    def ring(b,depth,r,w,d,m,c=1,n=118):
        b.lathe((0.,0.,depth),[(-d*.5,r+w),(-d*.5,r+.00031),(-d*.5+.00042,r),(d*.5-.0005,r),(d*.5,r+.00036),(d*.5,r+w),(-d*.5,r+w)],m,n,c,False,False)
    def light_at(y,phi,rad,flux,c,r=.006,shadow=False):
        ob=light(trace,'Reflected spill',at(y,phi,rad),None,flux,c,r,kind='POINT',shadow=shadow)
        ob.data.specular_factor=.78
        return ob
    for j,(y,r) in enumerate([(.036,.029),(.157,.026),(.255,.028),(.451,.023),(.505,.027),(.639,.021)]):
        b=axial(y)
        ring(b,0,r,.032,.010,'Black anodise')
        ring(b,-.0054,r+.00093,.0021,.0018,'Optical brass' if j%2 else 'Sleeve')
        for i in range(7):
            ring(b,-.0072-i*.00078,r+.004+i*.00049,.00091,.00082,'Carbon' if i%3 else 'Sleeve',.72,n=96)
        for i in range(60):
            t=i*tau/60
            p=polar(t,r+.0114)+UP*(-.0071)
            b.box(p,(.0036 if i%5 else .0051,.00083,.0031),'Carbon',rng.uniform(.26,.91),rot=t)
        for i in range(8):
            t=i*tau/8+.013
            p=polar(t,r+.017)+UP*(-.0056)
            b.cyl(p,.0023,.0014,'Sleeve',n=16)
            b.cyl(p-UP*.00078,.00132,.00031,'Pitch',n=6,shade=False)
        for f in range(3):
            b.lathe((0,0,0),[(-.006,r+.00356),(-.006,r+.004)],'Pilot' if j<3 else 'Transmit',n=21,c=.5,caps=False,a0=tau*f/3+.7*j,arc=.47)
        for i in range(68):
            t=rng.random()*tau;pr=polar(t,r+rng.uniform(.001,.012))-UP*.00651
            b.rod(pr,pr+polar(t+rng.uniform(-2.3,2.3),rng.uniform(.00021,.00229)),rng.uniform(.000011,.000043),'Sleeve',rng.uniform(.18,.67),n=4)
        b.put('Lens barrel · relay %02d'%j,body,.000046,segments=1)
        light_at(y-.029,1.35*j+.09,r*.72,rng.uniform(.011,.028),'#ffbb72' if j in (1,4,5) else '#71cbff')
    b=axial(.38)
    ring(b,0,.062,.005,.798,'Carbon')
    b.put('Absorber · bore',body)
    # Cables in the void: tiny emissive cores sit in lacquered grooves.
    # Extra terminal assembly: the unlit cut-outs and individual oxidised clamps are resolved when focus reaches the ferrule.
    hardware=random.Random(35811)
    b=axial(.639)
    for idx in range(19):
        t=idx*tau/19+.018
        w=hardware.uniform(.0077,.0095)
        r=.0232+hardware.uniform(-.00028,.00061)
        if idx in (4,5,12,17):continue
        uv=(hardware.uniform(0.,.18),hardware.uniform(0,.21))
        b.box(polar(t,r)+UP*(-.00678),(.0079,w*.61,.00257),'Rubber' if idx%4 else 'Optical brass',hardware.uniform(.42,.87),rot=t,uv0=uv)
        b.box(polar(t,r-.002)+UP*(-.00791),(.00367,w*.47,.00069),'Sleeve',hardware.uniform(.47,.91),rot=t)
        b.cyl(polar(t,r+.00073)-UP*.00832,.00129,.00096,'Sleeve',n=12)
        b.cyl(polar(t,r+.00073)-UP*.00891,.000826,.00026,'Carbon',n=6)
        for side in (-1,1):
            b.rod(polar(t+side*.063,r-.0023)-UP*.0088,polar(t+side*.063,r+.0019)-UP*.0086,.000064,'Optical brass',.71,n=5)
    for i in range(130):
        t=hardware.uniform(0,tau);r=.0195+hardware.uniform(0,.009)
        p=polar(t,r)-UP*.00845
        b.rod(p,p+polar(t+hardware.uniform(-.98,.98),hardware.uniform(.00031,.00217)),hardware.uniform(.000024,.000087),'Rubber',.72,n=4)
    b.put('Release shoes · individual sockets',body,.000054,segments=2)
    for j in range(4):
        b=Batch()
        phi=.61+j*1.65
        pts=[at(.553+.071*i/32,phi+.074*sin(.28*i+j),.0252+.0076*cos(.14*i+j)) for i in range(33)]
        b.tube(pts,.00172,'Rubber',.76,n=10)
        b.tube([p+V((.00124*cos(i*2.1),0,.00124*sin(i*2.1))) for i,p in enumerate(pts)],.00059,'Sleeve',.61,n=6)
        b.put('Braided return · '+str(j),body)
    for span,(y0,y1) in enumerate([(-.006,.034),(.04,.153),(.16,.252),(.26,.449),(.456,.504),(.511,.638),(.646,.739)]):
        b=Batch()
        # Bundles are fixed into a small number of ceramic connectors; exposed
        # lengths between the connectors have different twist, sag and wall clearance.
        stars=(6,9,7,13,5,9,7)[span]
        outer=(.029,.026,.028,.023,.027,.021,.025)
        for j in range((147,117,165,116,83,151,116)[span]):
            sector=j%stars
            phi=sector*tau/stars+.317*span+.138*sin(j*14.44)+.046*cos(j*3.97)
            r0=rng.uniform(.0255,.053);r1=rng.uniform(.021,.052)
            if span in (1,3,5) and j%10==0:r0*=.67
            if span:
                r0=max(r0,outer[span-1]+.00063)
            r1=max(r1,outer[span]+.00073)
            sag=rng.uniform(-.0091,.0073)
            spin=.63*sin(span*.73+sector*1.261)+rng.uniform(-.073,.091)
            skew=rng.uniform(.82,1.24)
            def knot(u,dr):
                y=lerp(y0,y1,u)
                r=lerp(r0,r1,smooth(u))+sag*sin(u*pi)+dr
                return at(y,phi+spin*smooth(u)*skew+.061*sin(u*6.28+phi),r)
            n=37 if (y1-y0)>.074 else 16
            thick=rng.uniform(.00017,.00095) if j%5 else rng.uniform(.00131,.00231)
            hue=rng.choice(('Optical brass','Black anodise','Sleeve','Sheath','Sheath','Carbon'))
            if scene.get('stage')=='entry':
                if sector%5==1:hue='Enamel · burnt sienna' if j%3 else 'Optical brass'
                if sector%5==2 and j%4:hue='Carbon'
                if sector%5==4 and j%3==0:hue='Ceramic · ferrules'
            b.tube([knot(i/n,0.) for i in range(n+1)],[thick*(1.+.054*cos(i*.751+j)+.014*sin(i*4.5)) for i in range(n+1)],hue,rng.uniform(.37,1.),n=8)
            if j%5==1 or (j%4==0 and span in (2,3)):
                tip=knot(.0,0.)
                fwd=(knot(.061,0.)-tip).normalized()
                b.rod(tip-fwd*.00231,tip+fwd*.0033,thick*1.63,'Ceramic · ferrules' if scene.get('stage')=='entry' else 'Sleeve',rng.uniform(.37,.927),n=9)
                b.rod(tip+fwd*.0032,tip+fwd*.0038,thick*1.71,'Brushed' if scene.get('stage')=='entry' else 'Sleeve',.767,n=9)
            if j%7==1:
                mid=rng.randint(2,n-4)
                p0=knot(mid/n,0.);p1=knot((mid+1.1)/n,0.)
                b.rod(p0,p1,1.34*thick,'Sleeve',rng.uniform(.31,.95),n=12)
                b.rod(p0.lerp(p1,.1),p0.lerp(p1,.2),thick*1.46,'Optical brass',n=10)
            if j%3==0 or (j%3==2 and span==3):
                m=rng.choice(('Arc gold','Pilot','Pilot')) if span<5 else 'Transmit'
                power=rng.uniform(.053,.836)**1.867
                if scene.get("stage")=="entry" and (j%7 not in (0,2,6) or span in (2,5)):power*=.184
                v0=rng.uniform(-.1,.53)
                v1=min(1.,v0+rng.uniform(.22,.91));v0=max(0,v0)
                pts=[knot(lerp(v0,v1,i/n),-thick*.995) for i in range(n+1)]
                b.tube(pts,[thick*(.055+.141*sin(pi*i/n)) for i in range(n+1)],m,power,n=4)
                b.sphere(pts[-1],.73*thick,m,power,n=7,h=4)
            if j%4==0:
                p=knot(.05,0);q=knot(.112,0.)
                b.rod(p,q,thick*1.276,'Optical brass',n=9)
        b.put('Coated bundle %02d'%span,guide)
    # The last aperture opens in front of the camera. The overlapping iris hides the source.
    plain('Iris matte','#34414b',.72,.166,texture='#242122',scale=2051,bump=.34)
    for j in range(13):
        a=j*tau/13
        pivot=at(.694,-a,.029)
        b=Batch()
        for k in range(16):
            pts=[]
            for t,rr in ((k/16,.028),((k+1)/16,.028),((k+1)/16,.0067),(k/16,.0067)):
                h=.78*t+.24*(.028-rr)/.0213
                pts.append((rr*cos(h)-.029,rr*sin(h),.00152*t))
            b.poly(pts,'Iris matte',rng.uniform(.49,.96))
        b.rod((-.0226,.0018,0.),(-.003,-.0001,0.),.000095,'Rubber')
        ob=b.put('Exit pupil · leaf %02d'%j,body)
        ob.location=pivot
        rot=Euler((-pi/2,0.,0.)).to_matrix()@basis(a)
        ob.rotation_mode='QUATERNION'
        previous=None
        for f,t in ((108,0.),(149,.0),(165,.37),(176,.98),(181,1.22)):
            current=(rot@basis(t)).to_quaternion()
            if previous is not None and current.dot(previous)<0.:current.negate()
            ob.rotation_quaternion=current
            previous=current.copy()
            putkey(ob,'rotation_quaternion',f)
        linear(ob)
    b=axial(.722)
    ring(b,0,.026,.034,.006,'Optical brass')
    # Daylight behind ground glass. The luminance changes continuously across the Fresnel field.
    mat,s=material('Opal diffuser')
    p=s.node('TexCoord',-6).outputs['Generated']
    v=s.vec('SUBTRACT',p,(.47,.5,.56),x=-5)
    v=s.vec('MULTIPLY',v,(1.,0.,1.),x=-4)
    d=s.node('VectorMath',-3,inputs=[v],operation='LENGTH').outputs['Value']
    f=s.noise(p,36.4,3.2,.73,x=-4)
    c=s.ramp(d,[(0,1.),(.16,'#ffffe0'),(.395,'#d49251'),(.71,'#492415')],-2)
    c=s.mix(c,f,.39,'MULTIPLY',0)
    op=s.node('Emission',2,inputs=[c,1.]);s.output(op.outputs[0],4)
    keys(op.inputs[1],'default_value',[(109,.91),(134,1.94),(155,4.27),(165,12.8),(172,28.),(179,81.)])
    b.cyl((0,0,.004),.044,.003,mat,n=128)
    b.put('Dawn · diffuser',trace)
    for j in range(11):
        b=Batch()
        for _ in range(144):
            y=rng.uniform(-.02,.713);t=rng.random()*tau;r=rng.uniform(.0051,.034)
            p=at(y,t,r)
            rad=.000013+rng.random()**4*.00031
            b.sphere(p,(rad,rad*.63,rad*.91),rng.choice(('Spall','Sleeve','Carbon','Gilt','Spall')),rng.uniform(.13,.91),n=5,h=3)
        ob=b.put('Specks · %02d'%j,trace)
        keys(ob,'location',[(109,(0,0,0)),(180,(.0011*j,-.027*j,.00046*(5-j)))])
        linear(ob)
    # An ionised shaft couples the changing exposure to the metal, suspended matter and lens.
    air(trace,'Inside the instrument',(0,.39,0),(.26,1.03,.26),2.61,(.45,.54,.73),.49)
    flash=light_at(.032,-.84,.003,.0,'#9bdcff',.012)
    keys(flash.data,'energy',[(109,10.68),(111,.85),(114,.032),(119,.005),(129,.001)])
    outside=light_at(.716,.22,.003,.31,'#ffca92',.014)
    outside.data.specular_factor=.24
    keys(outside.data,'energy',[(109,.031),(155,.092),(165,.267),(171,.913),(176,3.1),(181,13.9)])
    light_at(.584,1.78,.011,.046,'#ffda91',.009)
    lamp1=light_at(.299,2.23,.009,.001,'#44baff',.007)
    keys(lamp1.data,'energy',[(110,.012),(125,.015),(137,.135),(143,.017),(156,.0049)])
    for i in range(7):light_at(.081+i*.093,i*2.39,.019,rng.uniform(.006,.024),'#7cbdf2' if i%3 else '#ffd681')
    camera(scene,rig,2,[(u,centre(y)+V((.0027*cos(19*y),0,.0021*sin(y*37))),centre(min(y+.076,.747)),f,roll,l,stop) for u,y,f,roll,l,stop in [
       (0.,-.009,.048,0.,22,3.8),(.096,.015,.045,.21,22,10.4),(.273,.084,.079,-1.3,22.,13.6),(.54,.337,.113,-5.1,18.3,12.1),(.685,.484,.147,-4.3,19.4,11.2),
       (.781,.568,.069,-3.1,19.6,11.2),(.922,.652,.045,2.,18.6,7.4),(1.,.704,.027,2.28,21.,4.1)
    ]],sway=.000062,bank=.07,steps=2,clip=(.00021,2.))


def clamps(col):
    """Fibre fan-outs terminate in ceramic guides and three split brass ferrules.
    Recessed threads, inspection slots and knurled rims set the scale of the push-in.
    """
    rng=random.Random(4971)
    def centre(y):return V((.0062*sin(y*14.1)-.002,y,.0032*sin(y*19.+.07)))
    def cylinder(y,h,r,t):
        return centre(y)+V((r*cos(t),h,r*sin(t)))
    plain('Ceramic · ferrules','#b5beb5',.367,.06,texture='#616756',bump=.317,scale=536.,coat=.093)
    plain('Enamel · burnt sienna','#7c311d',.458,.109,texture='#413326',bump=.157,scale=831.,coat=.43)
    for index,(y,theta,arc,r,height) in enumerate(((.104,-.48,1.74,.0134,.012),(.205,2.67,2.28,.018,.011),
                                                       (.344,1.43,1.38,.019,.027),(.415,-.382,1.12,.016,.053),
                                                       (.559,-.316,1.69,.01374,.011),(.601,3.47,1.47,.018,.021))):
        axis=Euler((-pi/2,0.,0.)).to_matrix()
        b=Batch(centre(y),axis)
        h=height*.5
        # Only the thicker part of the arc descends into the clear bore.
        b.lathe((0.,0.,0.),[(-h,.037),(-h-.0002,r+.0021),(-h+.001,r+.00013),(-h+.0015,r),
             (h-.0013,r+.0001),(h,r+.0021),(h,.034),(-h,.037)],'Black anodise',n=76,c=.891,shade=False,caps=False,a0=-theta-arc*.46,arc=arc)
        b.lathe((0.,0.,0.),[(-h+.00017,r+.0029),(-h-.00031,r+.0031),(-h-.00046,r+.00613),
            (-h+.00117,r+.00621)],'Optical brass',n=73,c=.83,shade=False,caps=False,a0=-theta-arc*.421,arc=arc*.91)
        for j in range(78):
            t=-theta-arc*.42+arc*.88*j/77
            pp=polar(t,r+.0057)
            b.box(pp+UP*(-h-.00054),(.00129 if j%5==3 else .00048,.000146,.000231),
                  'Rubber' if j%17 else 'Ceramic · ferrules',rng.uniform(.26,.87),rot=t)
        for j in range(8):
            t=-theta+arc*(j/8.-.391)
            b.cyl(polar(t,r+.00931)-UP*(h+.00123),.00174,.00316,'Sleeve',n=14)
            b.box(polar(t,r+.00931)-UP*(h+.00286),(.00231,.000371,.000143),'Pitch',.53,rot=rng.uniform(-pi,pi))
        for j in range(16):
            t=-theta+arc*(j/16.-.4)
            p=polar(t,r+.0012)
            b.box(p+UP*(-h+.0037),(.00341,.00137,.00527),'Ceramic · ferrules' if j//5!=2 else 'Enamel · burnt sienna',rng.uniform(.53,.98),rot=t)
            b.cyl(p-UP*(h-.001),.000415,.00112,'Optical brass',n=8)
            if not j%3:b.cyl(p-UP*(h-.000421),.000203,.00018,'Pilot',rng.uniform(.22,.66),n=6)
        for j in range(9):
            r0=r+rng.uniform(.000061,.000381)
            b.lathe((0,0,-h+.002+j*.00071),[(0.,r0),(.00021,r0-.00013),(.0004,r0)],
                'Rubber' if j%3 else 'Sleeve',n=51,c=rng.uniform(.32,.792),shade=False,caps=False,a0=-theta-arc*.46,arc=arc)
        for j in range(107):
            t=rng.uniform(-theta-arc*.36,-theta+arc*.426)
            r0=r+rng.uniform(.0033,.0062)
            p=polar(t,r0)-UP*(h+.000483)
            b.rod(p,p+polar(t+rng.uniform(-1.78,1.79),rng.uniform(.000063,.00076)),.000024,'Rubber' if j%3 else 'Sleeve',rng.uniform(.49,.93),n=4)
        b.put('Split ferrule · %02d'%index,col,.000028,segments=1)
    # A few individual cable runs stay in contact with the leading edge of the lower clamp.
    for j in range(3):
        b=Batch()
        for k in range(6):
            a=.28+j*2.3+k*.079
            path=[]
            for u in np.linspace(0.,1.,68):
                y=.043+.274*u
                t=a+.21*sin(7.15*u)+.381*u
                r=.0243-.00652*sin(pi*u)**2+.00174*k+.00321*cos(12.*u+.41*k)
                path.append(cylinder(y,0.,r,t))
            b.tube(path,.00091 if k<3 else .00146,'Enamel · burnt sienna' if k==1 else 'Rubber' if k%2 else 'Sheath',.85,n=10)
            if k==1:
                for n in range(13,63,7):
                    b.rod(path[n],path[n].lerp(path[n+1],.341),.000978,'Sleeve',.783,n=10)
        b.put('Service loop · '+str(j),col)
