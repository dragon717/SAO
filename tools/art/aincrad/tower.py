"""The exterior is a metric miniature at 1:100. It has its own long-focus camera and atmosphere."""
from cinema import *
from surfaces import material,lamp,Nodes
import shell
def cloud_material(name,gain):
    mat,s=material(name)
    info=s.node('VolumeInfo',-4)
    content=info.outputs['Density']
    sigma=s.math('MULTIPLY',content,gain,x=-2)
    light=s.math('MULTIPLY',content,gain*.17,x=-1)
    vol=s.node('VolumePrincipled',2,inputs={'Color':(.991,.993,.999),'Density':sigma,'Anisotropy':.41,'Emission Color':(.623,.717,.913),'Emission Strength':light})
    # We read the VDB grid explicitly, do not multiply by it a second time.
    if vol.inputs.get('Density Attribute'):vol.inputs['Density Attribute'].default_value=''
    s.output(None,5,vol=vol.outputs[0])
    return mat
def clouds(col,scene):
    rng=random.Random(451)
    variants=[]
    for i,g in enumerate((.358,.293,.076)):
        volume=bpy.data.volumes.new('Cloud')
        volume.filepath=str(WORK/'library'/f'cloud-{i:02}.vdb')
        assert volume.grids.load() and volume.grids[0].name=='density'
        volume.name=('Cumulus congestus','Sunbreak','Cirrus')[i]
        volume.materials.append(cloud_material(volume.name,g))
        volume.render.space='WORLD'
        volume.display.density=.044
        variants.append(volume)
    def one(i,x,y,z,w,squash,alpha=0,water=1.):
        a=rng.uniform(0,tau) if not alpha else alpha
        o=link(variants[i].name,variants[i],col)
        o['liquid_water']=water
        if water!=1.:
            # The same VDB can be used for the thin wet veil and the denser cloud behind it.
            override=o.material_slots[0]
            override.link='OBJECT'
            override.material=cloud_material(o.data.name+' · %.3f'%water,(.358,.293,.076)[i]*water)
        o.scale=(w,w*rng.uniform(.86,1.23),w*squash)
        o.rotation_euler=(rng.uniform(-.043,.041),rng.uniform(-.061,.05),a)
        keys(o,'location',[(1621,(x,y,z)),(2160,(x+3.46+2.*squash,y+.87,z+.29))])
        linear(o)
        return o
    # Beyond the castle's shadow, higher cumulus breaks through an unbroken haze layer.
    for i in range(36):
        t=tau*i/36
        r=rng.uniform(76.,229.)
        p=polar(t,r)
        z=rng.uniform(-55.,-36.) if p.y<0. else rng.uniform(-44.,1.)
        one(i%2,p.x,p.y,z,rng.uniform(83,146.),rng.uniform(.37,.89))
    for i in range(26):
        x=rng.uniform(-337,282);y=rng.uniform(197,393)
        height=rng.uniform(-48.,31.)
        one(i%2,x,y,height,rng.uniform(139,251),rng.uniform(.49,1.04))
    for i in range(19):
        t=tau*i/19
        r=rng.uniform(26.,118.)
        p=polar(t,r)
        one(i%2,p.x,p.y,-64.+rng.uniform(-4.,7.),rng.uniform(135,196.),.39)
    for i in range(6):
        one(2,-97.+42*i,65.+37*i,74.+7*i,174.+7*i,.17)
    one(1,-92.,-37.,-3.6,63.,.79)
    one(1,-108.,-112.,-26.,128.,.91)
    one(0,119.,-112.,-32.,162.,.76)
    one(0,-163.,-36.,13.,145.,1.13)
    one(1,189.,42.,8.,162.,.92)
    one(1,77.,-46.,12.,54.,.99)
    one(0,-77.,73.,36.,67.,.72)
    one(0,64.,34.,42.,73.,.68)
    one(2,5.,-44.,-7.,111.,.169,.13)
    one(2,-21.,-15.,33.,101.,.09,.07)
    one(2,8.,-21.,71.,75.,.077,.39)
    one(1,-122.,-76.,65.,91.,.68)
    one(2,96.,-57.,92.,110.,.23)
    # Cloud fragments approach the crags well before they reach the horizontal plane of Floor 1.
    # A shallower inversion layer breaks around the piers and catches the low sun.
    one(0, -8.,-43.,-32.8,90.,.55,.44,.867)
    one(1, 17.,-41.,-25.3,74.,.69,.57,.825)
    one(1,-27.,-61.,-19.1,78.,.43,.43,.677)
    one(0, 33.,-62.,-12.2,71.,.65,.063,.799)
    one(2,  2.,-77.,-13.6,146.,.24,.079,.86)
    one(2,-28.,-54.,-2.9,59.,.29,.394,.86)
    one(1,-43.,-55.,-12.2,45.,.74,1.268,.64)
    one(2, 38.,-50.,5.4,82.,.133,.116,.83)
    one(2,-66.,-57.,25.6,103.,.209,-.21,.743)
    one(2,  7.,-62.,34.6,82.,.273,.103,.72)
    one(2, 31.,-20.,68.9,81.,.143,1.107,.744)
    one(2, 57.,-12.,12.4,82.,.39,-1.318,.786)
    one(1, 78.,-17.,-6.5,96.,.95,1.017,.924)
    # The upper camera also encounters a few patches of rising scud.
    # Irregular heights carry them past the face of the tower during the orbit.
    one(1,57.6,3.1,8.1,65.,.951,1.33,.831)
    one(0,28.38,51.76,-.71,49.,.942,-.42,.781)
    one(1,45.25,-14.,2.7,52.1,.781,-.63,.633)
    one(2,52.81,-15.19,23.2,79.,.221,1.32,.963)
    one(2,31.3,-48.93,35.3,76.,.178,.621,.987)
    one(2,-37.2,-29.74,9.42,93.,.233,.42,.913)
    one(2,-19.82,-50.67,-2.17,96.,.206,-.129,.951)
    one(2,6.41,-30.14,52.32,64.,.221,-.27,.981)
    one(2,71.4,-68.93,91.7,127.,.104,.71,.921)
    one(2,96.26,-19.73,109.3,109.,.23,-.63,.969)
    one(1,164.61,-108.74,63.9,73.,.84,-.32,.891)
    one(0,115.69,-101.69,9.65,76.,.86,.22,.772)
    one(0,43.91,-84.23,71.91,58.,.563,.0,.693)
    # Long strips of scud on the cold flank of the different stone courses.
    # These pass in front of the lower retaining galleries, not over the entire image.
    for item in ((2,-24.1,-48.8,8.4,72.,.197,-.44,.91),
                 (2,-52.9,-21.1,-8.74,53.,.281,.91,.69),
                 (1,-31.47,-47.3,-9.73,41.3,.311,-1.034,.319),
                 (1,19.61,-46.3,8.31,47.41,.327,.134,.422),
                 (2,34.47,-24.36,29.33,68.9,.173,-.33,.643),
                 (1,34.27,-23.8,42.13,29.71,.42,.914,.317),
                 (2,-21.7,-31.4,52.4,46.88,.161,1.42,.51)):
        one(*item)
    scene.eevee.use_volumetric_shadows=True
    scene.eevee.volumetric_shadow_samples=14
def cameras(scene,rig):
    camera(scene,rig,12,[
        (0,(-72.4,-76.8,-29.61),(-14.,-27.,6.),84.,1.9,23.5,7.1),
        (.46,(-46.,-97.,-22.),(-9.,-28.,13.),83.,1.21,24.2,7.1),
        (1.,(-8.,-121.,-11.06),(0.,-26.,24.1),102.,-.52,25.4,7.1)
    ],sway=.027,bank=.064,clip=(.16,1400.),steps=5)
    camera(scene,rig,13,[
        (0.,(-129.,-222.,-.61),(-9.,0.,37.6),257.,-.451,25.1,7.1),
        (.45,(-57.,-268.,26.),(1.,0.,37.4),274.,.121,27.4,7.1),
        (1.,(53.,-284.,60.),(11.,0.,39.),296.,.383,29.6,7.1)
    ],sway=.064,bank=.027,clip=(.37,1440.),steps=5)
    camera(scene,rig,14,[
        (0,(104.,-142.,149.),(5.,0.,40.),192.,.57,22.3,6.7),
        (.41,(143.,-99.,177.),(3.,2.,43.),204.,.328,22.6,7.1),
        (1.,(169.,-36.,202.),(.0,.0,52.),220.,-.129,24.,7.1)
    ],sway=.037,bank=.021,clip=(.32,1500.),steps=5)
def create(scene):
    scene.unit_settings.scale_length=100.
    scene['metres_per_unit']=100.;scene['floors']=100
    scene['base_diameter_metres']=10000
    e=scene.eevee
    e.volumetric_end=670.;e.volumetric_start=.16;e.volumetric_tile_size='8'
    e.volumetric_samples=112;e.volumetric_sample_distribution=.071
    e.use_fast_gi=True;e.fast_gi_method='AMBIENT_OCCLUSION_ONLY';e.fast_gi_distance=1.65;e.fast_gi_ray_count=2
    e.shadow_ray_count=1;e.shadow_step_count=7;e.shadow_pool_size='512'
    e.clamp_volume_direct=10.
    scene.view_settings.exposure=.0
    world(scene,power=.684,sky='qwantani_late_afternoon_puresky',rotation=radians(-74.35))
    optics(scene,1.41,.093,.72,.016)
    col=collection('00  At 6,000 m')
    key=light(col,'Sun · glancing rim',(74.05,58.494,32.8),(0,0,0),7.14,(1.,.704,.394),angle=.71)
    key.data.shadow_filter_radius=1.68
    air(col,'Air column · water vapour',(0,0,26.),(1152,1181,722),.00049,(.537,.686,.962),.34,glow=.000024)
    shell.create()
    if os.environ.get('CLOUDS','1')!='0':clouds(collection('16  Cloud sea · VDB'),scene)
    cameras(scene,collection('17  Film · sky rig'))

