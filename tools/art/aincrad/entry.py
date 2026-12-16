"""The desk and the fibre coupler on the same optical axis: a single, continuous physical take."""
from cinema import *
import room,link as transit
from geometry import link as obj
def create(scene):
    scene['stage']='entry'
    scene.frame_start=1;scene.frame_end=180
    scene.name='01–02  接入 · single take'
    room.create(scene,True)
    from lens_guard import guard
    guard(scene)
    deck=scene.world
    first=set(scene.objects)
    transit.create(scene)
    added=set(scene.objects)-first
    scene.world=deck
    # A 155 mm long insert, physically inside the metal housing.
    size=.213
    offset=V((0,.0034,.049))
    rig=collection('20  Optical bench · continuous take')
    insert=empty('Relay · axis',offset,rig)
    insert.scale=(size,)*3
    for ob in added:
        if ob.type=='CAMERA':continue
        ob.parent=insert
        if ob.type=='LIGHT':
            d=ob.data
            d.energy*=size*size
            d.shadow_soft_size*=size
            for c in curves(d):
                if c.data_path!='energy':continue
                for k in c.keyframe_points:
                    k.co.y*=size*size;k.handle_left.y*=size*size;k.handle_right.y*=size*size
            if ob.location.y<.052:
                d.animation_data_clear()
                keys(d,'energy',[(1,0.),(23,.0001),(51,.00082),(72,.00021),(99,.00049),(106,.000286),(114,.000143),(123,.00012),(134,0.)])
    m=bpy.data.materials['Inside the instrument']
    k=next(x for x in m.node_tree.nodes if x.type=='PRINCIPLED_VOLUME')
    k.inputs['Density'].default_value=1.86/size
    # Stop the bench's key lights from washing out the inside of the tube.
    for ob in first:
        if ob.type!='LIGHT':continue
        d=ob.data
        if d.type=='AREA':
            if 'Sapphire' not in d.name:
                e=d.energy
                keys(d,'energy',[(1,e),(97,e),(109,e*.63),(118,.0)])
            else:
                d.animation_data_clear()
                keys(d,'energy',[(1,0.),(28,.0),(58,.016),(86,.023),(98,.0086),(104,.00173),(108,.000634),(111,.000161),(118,.0)])
        else:
            d.animation_data_clear()
            ratio=.111 if 'Electronic' in d.name else .483
            if 'Electronic' in d.name:ob.location.x=-.0114
            keys(d,'energy',[(1,0.),(28,.0),(62,.0027*ratio),(79,.0071*ratio),(96,.00342*ratio),(105,.000691*ratio),(115,.000049*ratio),(121,0.)])
    for name,frames in [
       ('Pilot',[(1,.061),(39,.121),(71,2.3),(88,1.86),(104,2.91),(118,4.6),(134,8.4),(159,8.2),(175,2.36)]),
       ('Spall',[(1,.0),(67,.014),(96,.16),(126,.539),(144,.412),(174,.741)]),
       ('Cathode',[(1,.012),(34,.017),(53,.571),(82,1.71),(101,.922),(111,.41)]),
       ('Die',[(1,.0),(29,.02),(46,2.4),(71,1.68),(83,1.74),(104,3.3),(118,.02)])]:
        m=bpy.data.materials[name]
        m.node_tree.animation_data_clear()
        n=next(x for x in m.node_tree.nodes if x.type=='EMISSION')
        keys(n.inputs[1],'default_value',frames)
    # A sapphire-coated arced trace extends from the witness point into the barrel. The wire and
    # chamfer stay visible while focus passes from the surface contamination to the first relay.
    b=Batch()
    for i,t in enumerate((.18,2.19,4.31)):
        pts=[V((cos(t+.78*u)*(.0216-.0161*u),-.022+.025*u,.049+sin(t+.78*u)*(.0216-.0161*u))) for u in np.linspace(0.,1.,37)]
        b.tube(pts,[.000136*(1.-.55*u) for u in np.linspace(0.,1.,37)],'Brushed',.72,n=7)
        b.tube([p+V((0,-.000107,0)) for p in pts],.000034,'Cathode',.76,n=5)
    b.put('Continuous rail · blue lacquered edge',rig)
    b=Batch((0,.0028,.049),Euler((pi/2,0.,0.)).to_matrix())
    rnd=random.Random(491)
    for i in range(41):
        t=i*tau/41.
        at_r=.00414+rnd.uniform(-.0001,.000084)
        p=polar(t,at_r)
        b.box(p+UP*.00644,(.00053,.00026,.00031),'Carbon',rnd.uniform(.44,.95),rot=t)
        if not i%4:
            b.cyl(p+UP*.00663,.000099,.00018,'Optical brass',.79,n=8)
    b.put('Retaining teeth · relay',rig)
    # The final turning pass leaves tool arcs, stop lugs, amber edge oxidation
    # and a few cut marks. Keep the central 8 mm bore completely open.
    b=Batch((0,-.0102,.049),Euler((pi/2,0.,0.)).to_matrix())
    for i in range(370):
        t=rnd.random()*tau
        radius=rnd.uniform(.00439,.00917)
        h=-.00115-.44*(radius-.00439)+rnd.uniform(.0,.00026)
        arc=rnd.uniform(.012,.169)
        points=[polar(t+arc*u,radius+rnd.uniform(-.000006,.000006))+UP*h for u in np.linspace(0,1,6)]
        b.tube(points,rnd.uniform(.000002,.000016),'Rubber' if i%3 else 'Sleeve',rnd.uniform(.21,.73),n=4)
    for i in range(7):
        t=i*tau/7+.23
        b.box(polar(t,.00503)-UP*.00123,(.0019,.00127,.00114),'Rubber',rnd.uniform(.49,.73),rot=t)
        b.rod(polar(t,.00496)-UP*.00121,polar(t,.00493)-UP*.00058,.000297,'Sleeve',.88,n=9)
        b.box(polar(t,.00496)-UP*.00052,(.000476,.000083,.000039),'Pitch',.71,rot=t+1.79*i)
    b.put('Threaded retaining plate · interior',rig)
    scene.timeline_markers.clear()
    for o in [k for k in scene.objects if k.type=='CAMERA']:bpy.data.objects.remove(o,do_unlink=True)
    # Keep the horizontal view continuous while the effective active width falls from 36 to 7.7 mm.
    knots=[]
    def at(f,eye,aim,focus,roll,mm,fstop):
        knots.append(((f-1)/179.,eye,aim,focus,roll,mm,fstop))
    at(1,(-.089,-.226,.105),(.016,-.026,.051),.21,-4.1,52,4.6)
    at(34,(-.056,-.205,.079),(.009,-.026,.049),.175,-2.3,52,5.2)
    at(63,(-.027,-.169,.061),(.001,-.028,.049),.14,-1.1,52,5.5)
    at(78,(-.011,-.132,.054),(.001,-.023,.049),.108,-.68,47,6.6)
    at(92,(-.0062,-.076,.0521),(.00139,-.019,.0487),.057,-.46,38,7.9)
    at(100,(-.0031,-.048,.05065),(.00089,-.012,.04872),.031,-.27,29,9.1)
    at(106,(-.00137,-.0301,.04957),(.00019,-.006,.04888),.021,-.12,24,10.)
    at(111,(-.00048,-.018,.04933),(.0,.0039,.04916),.019,.17,21.5,9.7)
    at(116,(.00052,-.0077,.04891),(.0,.009,.04948),.0161,.28,20.,8.8)
    def centre(y):return V((.0062*sin(y*14.1)-.002,y,.0032*sin(y*19.+.07)))
    for f,y,focus,roll,mm,stop in [(121,.012,.061,-.33,21.,11.2),(125,.033,.052,-.431,22.,12.8),(130,.062,.041,.36,23.,14.1),(135,.116,.054,2.1,20.5,14.1),(140,.201,.062,.68,19.43,13.7),(145,.314,.078,-3.11,18.3,12.1),(151,.414,.086,-4.1,18.9,12.7),(158,.484,.119,-4.41,19.4,11.6),(165,.568,.067,-3.1,19.6,11.2),(174,.652,.045,2.,18.6,7.4),(180,.704,.027,2.28,21.,4.1)]:
        eye=centre(y)+V((.00262*cos(19*y),0,.00213*sin(y*37)))
        # Pass the first ferrule from just off its optical axis, then pick up the gold contact.
        shift=math.exp(-((f-131.)/5.31)**2)
        eye+=V((.0055*shift,.0,-.00247*shift))
        aim=centre(min(y+.076,.747))+V((.008*shift,.0,-.00413*shift))
        at(f,offset+size*eye,offset+size*aim,focus*size,roll,mm,stop)
    cam=camera(scene,rig,1,knots,sway=.000042,bank=.038,clip=(.000091,2.2),steps=1,interval=(1,180))
    data=cam.data
    for f in range(0,182):
        scene.frame_set(f)
        mm=data.lens
        s=lerp(1.,size,smooth((f-68)/44))
        data.sensor_width=36.*s;data.lens=mm*s
        putkey(data,'sensor_width lens',f,'Active area')
    scene.camera=cam
    scene.timeline_markers.new('Through the iris',frame=109)
    scene.eevee.volumetric_end=.243
    scene.eevee.volumetric_start=.0004
    scene.eevee.volumetric_samples=96
    scene.eevee.bokeh_max_size=196.
    scene.eevee.use_raytracing=False
    scene.view_settings.exposure=-.28
    keys(scene.view_settings,'exposure',[(1,-.28),(59,-.28),(106,-.06),(120,-.26),(163,-.58),(180,-.58)])
    scene.eevee.motion_blur_steps=2
    keys(scene.render,'motion_blur_shutter',[(1,.451),(94,.419),(116,.282),(125,.163),(136,.211),(146,.178),(162,.246),(172,.267),(179,.484)])
    optics(scene,.85,.161,.56,.018)

