"""Surface detail: dyed pennants, lantern glass, contact shade and a local reflection probe."""
from cinema import *
from surfaces import material,plain,lamp
def guild():
    mat,s=material('Woad banner')
    pt=s.node('TexCoord',-11).outputs['UV'];uv=s.node('SeparateXYZ',-10,inputs=[pt]).outputs
    u=s.math('SUBTRACT',uv[0],.5,x=-8);az=s.math('SUBTRACT',uv[1],.44,x=-8)
    x=s.math('ABSOLUTE',u,x=-7);y=s.math('MULTIPLY',az,2.93,x=-7)
    d=s.node('CombineXYZ',-6,inputs=[u,y,0.]).outputs[0]
    r=s.node('VectorMath',-5,inputs=[d],operation='LENGTH').outputs['Value']
    medal=s.ramp(r,[(0.,.0),(.095,.0),(.101,.74),(.114,1.),(.123,0),(.268,.0),(.272,1.),(.292,1.),(.297,.0),(.321,.0),(.324,1.),(.329,0.)],-4)
    border=s.ramp(x,[(0.,0.),(.407,0.),(.414,1.),(.428,.94),(.432,.0),(.459,0.),(.47,.81),(.478,.82),(.485,0)],-5)
    diamond=s.math('ADD',s.math('MULTIPLY',x,2.51,x=-6),s.math('ABSOLUTE',y,x=-6),x=-5)
    vert=s.ramp(diamond,[(.0,1.),(.032,.8),(.042,0.),(.473,0.),(.48,1.),(.526,1.),(.531,0.)],-4)
    emblem=s.math('MAXIMUM',border,s.math('MAXIMUM',medal,vert,x=-3),x=-2)
    stitch=s.noise(pt,218,2.7,.51,x=-6)
    grain=s.ramp(stitch,[(.16,.31),(.75,1.)],x=-2)
    c=s.mix(s.color(-3),'#dbac54',emblem,x=0)
    fade=s.ramp(s.noise(pt,4.6,4.8,.71,x=-6),[(.3,.267),(.721,1.)],-2)
    c=s.product(s.product(c,grain,1),fade,2)
    norm=s.bump(stitch,.41,.005,x=3)
    k=s.principled(c,.708,.12,norm,**{'Sheen Weight':.133})
    s.output(k.outputs[0])
    mat['base']=[.86,.84,.78]
def glass_lamp():
    m,s=material('Lamp · hand blown')
    pt=s.node('TexCoord',-7).outputs['Object']
    noise=s.noise(pt,19.8,5,.67,x=-6)
    lower=s.ramp(noise,[(.18,'#67331b'),(.53,'#e2a853'),(.776,'#fff2c6')],-4)
    fr=s.node('Fresnel',-2,inputs={'IOR':1.49}).outputs[0]
    base=s.mix(lower,'#57351e',fr,x=0)
    light=s.principled(base,.27,.22,s.bump(noise,.22,.008),base,.68,**{'Coat Weight':.421})
    s.output(light.outputs[0]);m['base']=[.74,.413,.19];m['glow']=.27
def crystal():
    probe=WORK/'library/square.exr'
    if not probe.exists():return
    img=bpy.data.images.load(str(probe),check_existing=True)
    m=bpy.data.materials['Aqua beryl']
    s=Nodes(m.node_tree)
    pos=s.node('TexCoord',-13).outputs['Generated']
    geo=s.node('NewGeometry',-12)
    normal=geo.outputs['Normal']
    incident=s.vec('MULTIPLY',geo.outputs['Incoming'],(-1.,-1.,-1.),-10)
    z=s.node('SeparateXYZ',-10,inputs=[pos]).outputs[2]
    # Sapphire absorption length and a faint cleft at the girdle.
    snowy=s.noise(pos,6.172,7,.72,-11,distortion=.48)
    ribs=s.noise(pos,82.,3.4,.76,-10,distortion=.86)
    curl=s.node('TexNoise',-11,inputs={'Vector':pos,'Scale':7.66,'Detail':6.,'Roughness':.71,'Distortion':.62}).outputs['Color']
    warp=s.vec('ADD',pos,s.vec('MULTIPLY',curl,(.134,.153,.069),-10),-9)
    caustic=s.node('TexVoronoi',-8,feature='DISTANCE_TO_EDGE',inputs={'Vector':warp,'Scale':7.67}).outputs['Distance']
    clefts=s.ramp(caustic,[(0.,1.),(.0024,.48),(.0091,.0)],-7)
    clefts=s.math('MULTIPLY',clefts,s.ramp(snowy,[(.489,.0),(.645,.967)],-7),x=-5)
    irr=s.math('MULTIPLY_ADD',ribs,.023,snowy,x=-7)
    norm=s.bump(irr,.24,.054,normal,x=-6)
    reflected=s.node('VectorMath',-5,inputs=[incident,norm],operation='REFLECT').outputs[0]
    bent=s.node('VectorMath',-5,inputs={0:incident,1:norm,'Scale':.641},operation='REFRACT').outputs[0]
    faceted=s.vec('ADD',s.vec('MULTIPLY',norm,(.621,.721,.73),-5),bent,-4)
    mirror=s.node('TexEnvironment',-4,'Local reflection',inputs=[reflected],image=img).outputs[0]
    depth=s.node('TexEnvironment',-3,'Entrance refraction',inputs=[faceted],image=img).outputs[0]
    disperse=s.node('TexEnvironment',-3,'Double image',inputs=[s.vec('ADD',bent,(-.013,.009,.007),-4)],image=img).outputs[0]
    depth=s.mix(depth,disperse,.326,x=-2)
    depth=s.vec('MINIMUM',depth,(17.,17.,17.),x=-1)
    mirror=s.vec('MINIMUM',mirror,(39.,39.,39.),x=-1)
    tint=s.ramp(z,[(.0,'#214974'),(.19,'#1a6185'),(.432,'#3ca1bd'),(.498,'#def9ff'),(.502,'#eefbff'),(.56,'#3ab8ce'),(.78,'#196b9e'),(1.,'#193142')],x=-3)
    var=s.product(s.ramp(snowy,[(.291,.20),(.476,.7),(.623,.965),(.782,.39)],x=-1),s.color(-1),0)
    body=s.product(s.mix(depth,(.56,.83,1.),.254,x=0),s.product(tint,var,1),2)
    whisper=s.mix(body,(.61,.948,1.),s.math('MULTIPLY',clefts,.228,x=1),x=3)
    f=s.node('Fresnel',0,inputs={'IOR':1.583,'Normal':norm}).outputs[0]
    power=s.math('MULTIPLY_ADD',f,.771,.132,x=1,clamp=True)
    glitter=s.ramp(snowy,[(.513,0.),(.592,.016),(.68,.19),(.81,.58)],1)
    opening=s.math('POWER',s.ramp(z,[(.15,.0),(.481,1.),(.8,.0)],2),3.5,x=3)
    dust=s.product(s.math('MULTIPLY',opening,glitter,x=4),(.29,2.15,2.53),x=5)
    whisper=s.mix(whisper,dust,1.,'ADD',x=6)
    color=s.mix(whisper,s.product(mirror,(.56,.83,.978),2),power,x=4)
    spec=s.principled(s.product(tint,.33,3),s.math('MULTIPLY_ADD',ribs,.09,.075,x=2),.46,norm,color,2.9,**{'IOR':1.585,'Coat Weight':.75,'Coat Roughness':.065},x=5)
    s.output(spec.outputs[0],7)

