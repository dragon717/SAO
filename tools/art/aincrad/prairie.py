"""Floor one, in world metres. The macro set and the aerial camera use the same survey."""
from cinema import *
import fields as g
import habitat as h
import skyvault
def point(x,y,rise=0.):return (x,y,float(h.soil(x,y)+rise))
def local(o,x,y,z):return point(o[0]+x,o[1]+y,z)
def cameras(scene,rig):
    p=lambda x,y,z:local(g.GRASS,x,y,z)
    camera(scene,rig,8,[
      (0.,p(-.163,-.27,.226),p(.294,.83,.277),1.17,.57,51.,4.1),
      (.191,p(.078,.128,.243),p(.291,.912,.279),.776,.14,49.,4.3),
      (.302,p(.291,.51,.364),p(.931,1.876,.387),1.473,-.47,46.,4.6),
      (.382,p(.664,1.022,.936),p(2.473,3.69,1.15),3.6,-.65,40.,5.3),
      (.481,p(1.62,2.419,3.23),p(7.7,9.21,3.4),10.,-.19,33.,5.9),
      (.636,p(5.91,6.1,10.3),p(22.1,23.8,8.89),23.,.42,31.,6.7),
      (.808,p(11.61,12.84,19.18),p(58.7,51.03,8.),61.,.937,31.,6.7),
      (1.,p(20.42,19.38,27.29),p(122.,91.,4.94),121.,.197,32.6,6.7)
    ],sway=.0036,bank=.053,steps=2,clip=(.009,12300.))
    def walk(t,high,x=0):
        y=g.PASS[1]+t
        return point(h.path(y)+x,y,high)
    camera(scene,rig,9,[
      (0.,walk(-13.34,1.95,.64),walk(1.92,3.37),17.,1.11,27.,4.),
      (.31,walk(-5.17,1.346,.26),walk(2.11,2.726),8.8,.24,27.,4.2),
      (.66,walk(3.36,1.73,-.36),walk(13.1,2.42),10.,-1.04,29.,4.8),
      (1.,walk(11.723,2.916,-.53),walk(27.964,4.21),17.,.13,28.,5.3)
    ],sway=.021,bank=.137,steps=3,clip=(.043,12000.))
    camera(scene,rig,10,[
      (0.,(854.,1764.,8.42),(878.,1801.,4.69),41.,-.996,35.,5.6),
      (.32,(861.,1783.,10.39),(890.,1812.,4.66),46.,-.33,34.,6.7),
      (.68,(874.,1811.,19.2),(932.,1853.,5.43),85.,1.54,32.,6.7),
      (1.,(899.,1843.,31.7),(1038.,1903.,13.7),186.,1.29,33.,7.1)
    ],sway=.012,bank=.061,clip=(.11,12500.))
    camera(scene,rig,11,[
      (0.,(-249.3,9249.4,19.26),(-88.43,9510.,34.449),212.,-.23,34.,6.7),
      (.39,(-184.,9304.,19.31),(-65.76,9509.,31.7),210.,.322,33.6,6.7),
      (.604,(-128.41,9351.,29.87),(-42.79,9516.,37.4),181.,1.167,31.9,6.7),
      (.783,(-96.41,9389.,33.65),(-16.74,9518.,51.8),151.,.883,29.,6.7),
      (1.,(-64.6,9423.,42.24),(-21.,9493.,83.6),92.,.514,26.,6.3)
    ],sway=.026,bank=.048,clip=(.1,12500.))
def controls(obj,i):
    a,b=span(i)
    for f,hide in ((a-1,True),(a,False),(b,False),(b+1,True)):
        obj.hide_render=hide;putkey(obj,'hide_render',f,'Camera range')
def create(scene):
    world(scene,power=.853,sky='kloofendal_38d_partly_cloudy_puresky',rotation=radians(-23.),ceiling=.85)
    optics(scene,1.55,.112,.54,.017)
    scene.view_settings.exposure=.15
    scene.eevee.volumetric_end=1945.
    scene.eevee.volumetric_samples=96
    scene.eevee.volumetric_tile_size='8'
    scene.eevee.volumetric_start=.043
    scene.eevee.volumetric_sample_distribution=.64
    scene.eevee.volumetric_shadow_samples=9
    scene.eevee.fast_gi_ray_count=2
    scene.eevee.fast_gi_distance=4.
    scene.eevee.shadow_ray_count=1
    scene.eevee.shadow_step_count=9
    key=collection('00  Blue hour · after the rain')
    light(key,'Morning key · east at 19°',(91.8,-20.8,32.5),(0.,0.,0.),8.13,(1.,.771,.526),angle=.91)
    air(key,'Ground haze · blue light',(0,4800,134),(10600,10500,448),.00116,(.554,.712,.924),.36,glow=.000036)
    skyvault.shell(key,4800)
    h.make_ground(collection('01  First-floor survey · 16 m'))
    steps=os.environ.get('RANGE_SETS','meadow,trees,ruin,lake,maze').split(',')
    if 'meadow' in steps:h.meadow(collection('02  Meadow · an easterly wind'))
    solids=collection('98  Physics · stonework')
    if 'trees' in steps:
        import groves
        groves.create(collection('03  Woods · forest fringe'),solids)
    if 'ruin' in steps:
        import relics
        relics.ruins(collection('04  Old road · lower valley'),solids)
    if 'lake' in steps:
        import shallows
        shallows.create(collection('05  Northeast · water'),solids)
    if 'maze' in steps:
        import relics
        relics.tower(collection('06  Labyrinth · height 100 m'),solids)
    if 'meadow' in steps:
        import groundcover
        groundcover.swales(collection('07  Pasture to the horizon'))
    if 'trees' in steps:
        import woodland
        woodland.create(collection('08  第一层森林 · 次生林带'))
    for ob in scene.objects:
        if ob.get('unit'):controls(ob,int(ob['unit']))
    cameras(scene,collection('99  Cinema'))

