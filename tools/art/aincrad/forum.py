"""First floor, at the southern rim. The plaza model is shared by the documentary and Godot."""
from cinema import *
import plaza
def create(scene):
    rng=random.Random(41)
    world(scene,power=.765,sky='qwantani_late_afternoon_puresky',rotation=radians(-27.1),ceiling=.73)
    optics(scene,1.6,.11,.64,.011)
    scene.view_settings.exposure=.06
    keys(scene.view_settings,'exposure',[(181,7.11),(184,2.73),(188,.79),(194,.07),(212,.06),(996,.06)])
    scene.eevee.volumetric_end=416.;scene.eevee.volumetric_start=.26
    scene.eevee.volumetric_samples=91
    scene.eevee.fast_gi_distance=7.7;scene.eevee.fast_gi_thickness_near=.56
    scene.eevee.shadow_pool_size='512'
    s=collection('00  Light · 19° through the rim')
    key=light(s,'Sun · break in the outer wall',(93.32,-14.62,32.8),(0,0,0),8.3,(1.,.747,.485),angle=.86)
    key.data.shadow_filter_radius=1.3
    air(s,'Low mist · reflected skylight',(0,20,57),(1300,1000,158),.00119,(.52,.678,.853),.41,glow=.000007)
    solids=collection('98  Physics · proxies')
    cam=collection('99  Cinema')
    import finish
    finish.guild();finish.glass_lamp()
    plaza.create(collection('01  转移门广场'),solids)
    finish.crystal()
    steps=os.environ.get('BLOCKS','palace,town,green,market,crowd,vault').split(',')
    if 'vault' in steps:
        import skyvault
        skyvault.shell(s,4800,True);skyvault.skyline(s)
    if 'palace' in steps:import palace;palace.create(collection('02  黑铁宫'),solids)
    if 'town' in steps:import town;town.create(collection('03  半木骨街区'),solids)
    if 'market' in steps:import market;market.create(collection('04  早市'),solids)
    if 'green' in steps:import gardening;gardening.create(collection('05  林荫步道'),solids)
    if 'crowd' in steps:import crowd;crowd.create(collection('06  旅人'),solids)
    camera(scene,cam,3,[
        (0.,(-2.2,-5.,7.8),(-.9,-3.2,.07),7.4,5.,25,4.),
        (.09,(-2.53,-7.43,2.38),(-1.6,-3.96,.27),4.5,1.7,28.,4.),
        (.22,(-2.62,-9.21,.86),(-.7,-2.03,.9),6.3,.57,32.,2.27),
        (.38,(-2.19,-10.56,1.18),(-.24,.05,2.41),10.73,.26,33.,1.73),
        (.63,(.12,-13.71,1.74),(1.02,.32,3.),13.9,0,33.5,1.42),
        (.86,(3.54,-15.81,2.51),(1.53,1.35,3.72),16.44,-.1,32.,1.65),
        (1.,(6.28,-16.81,2.89),(1.93,1.11,4.28),18.43,-.36,31.,2.19)
    ],sway=.0091,bank=.038,clip=(.035,12500),ratio=1.163,steps=3)
    camera(scene,cam,4,[(0.,(-2.38,41.63,1.44),(-.43,112.,15.8),81.,.35,23.4,3.4),(.48,(-1.81,47.44,2.29),(.2,115.,19.7),69.,.34,22.5,3.8),(1.,(1.82,52.14,3.2),(.35,116.,25.05),78.,-.16,22.4,5.6)],sway=.0071,clip=(.037,12500))
    camera(scene,cam,5,[(0,(62.834,-1.81,1.574),(63.41,-3.225,1.061),1.622,-.52,52.,5.21),(.37,(63.38,-1.72,1.422),(64.06,-3.249,1.244),1.688,-.11,52.,5.81),(.62,(63.87,-1.734,1.321),(64.607,-3.234,1.205),1.579,.1,53.,5.65),(.83,(64.21,-1.838,1.293),(65.05,-3.188,1.081),1.512,.15,53.,5.02),(1.,(64.47,-1.961,1.303),(65.31,-3.213,1.097),1.529,.11,54.,4.88)],sway=.0037,bank=.036)
    camera(scene,cam,6,[
        (0,(72.88,1.22,1.67),(88.37,-1.79,2.71),9.82,.31,31.,3.41),
        (.234,(77.37,.611,1.84),(93.91,-.138,3.38),11.71,.573,30.6,3.91),
        (.513,(80.361,-.456,2.031),(98.784,.334,4.87),17.91,-.51,29.1,3.24),
        (.738,(84.413,-.914,2.331),(102.93,1.146,5.43),21.82,-.643,28.06,3.71),
        (1,(90.73,-1.01,3.34),(109.32,1.479,5.416),19.83,-.13,29.,3.83)
    ],sway=.033,bank=.152,steps=3,clip=(.045,12500))
    camera(scene,cam,7,[(0.,(-129,-103.,20.1),(1.,52.,12.8),176.,.62,38,5.1),(.5,(-96,-122,42.),(8.,48.,11.),198.,.55,35,6.3),(1.,(-61.4,-151,67.),(12.,51.,13.),208.,.22,32,8)],sway=.026,bank=.051,clip=(.1,12500))

