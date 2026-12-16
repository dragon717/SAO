"""Shared measured surfaces. Albedo is sRGB. Normals, height and roughness are data."""
from geometry import *
def wire(tree,socket,value):
    if value is None:return
    if hasattr(value,'is_output'):tree.links.new(value,socket)
    elif socket.type=='RGBA':socket.default_value=(*tint(value)[:3],1.)
    else:socket.default_value=value

class Nodes:
    def __init__(self,tree,reset=True):
        self.t=tree
        if reset:self.t.nodes.clear()
        self.row={}
    def node(self,kind,x=0,label='',inputs=None,**props):
        n=self.t.nodes.new('ShaderNode'+kind if not kind.startswith(('CompositorNode','Node','GeometryNode')) else kind)
        n.location=(255*x,-self.row.get(x,0))
        self.row[x]=self.row.get(x,0)+{'TexImage':370,'TexNoise':455,'BsdfPrincipled':625,'TexCoord':390,'ValToRGB':335}.get(kind,245)
        if label:n.label=label
        for key,v in props.items():setattr(n,key,v)
        if inputs is not None:
            for k,v in (inputs.items() if isinstance(inputs,dict) else enumerate(inputs)):
                wire(self.t,n.inputs[k],v)
        return n
    def math(self,op,a,b=None,d=None,x=0,clamp=False):
        return self.node('Math',x,inputs=[a,b,d],operation=op,use_clamp=clamp).outputs[0]
    def vec(self,op,a,b=None,x=0):
        return self.node('VectorMath',x,inputs=[a,b],operation=op).outputs[0]
    def mix(self,a,b,f=1.,kind='MIX',x=0):
        return self.node('MixRGB',x,inputs=[f,a,b],blend_type=kind).outputs[0]
    def product(self,a,b,x=0):return self.mix(a,b,1,'MULTIPLY',x)
    def ramp(self,value,stops,x=0):
        n=self.node('ValToRGB',x,inputs=[value])
        cr=n.color_ramp
        for i,(pos,col) in enumerate(stops):
            e=cr.elements[i] if i<2 else cr.elements.new(float(pos))
            e.position=float(pos);e.color=(*tint(col),1.)
        return n.outputs[0]
    def noise(self,vector,scale,detail=3.,rough=.61,x=-4,distortion=0):
        return self.node('TexNoise',x,inputs={'Vector':vector,'Scale':scale,'Detail':detail,'Roughness':rough,'Distortion':distortion}).outputs['Fac']
    def bump(self,fac,strength,dist,normal=None,x=2):
        return self.node('Bump',x,inputs={'Height':fac,'Strength':strength,'Distance':dist,'Normal':normal}).outputs['Normal']
    def tex(self,key,name,vector,x=-3):
        fn=SRC/key/(name+'.jpg')
        if not fn.exists():raise FileNotFoundError(str(fn))
        img=bpy.data.images.load(str(fn),check_existing=True)
        if name!='Diffuse':img.colorspace_settings.name='Non-Color'
        return self.node('TexImage',x,name,inputs=[vector],image=img).outputs[0]
    def color(self,x=-3):return self.node('VertexColor',x,'Tint · linear',layer_name='Tint').outputs['Color']
    def principled(self,base,rough=.6,metal=0,normal=None,emit=None,strength=None,trans=0.,x=4,**kw):
        inputs={'Base Color':base,'Roughness':rough,'Metallic':metal,'Normal':normal,
                'Emission Color':emit,'Emission Strength':strength,'Transmission Weight':trans}
        inputs.update(kw)
        return self.node('BsdfPrincipled',x,inputs=inputs)
    def output(self,sh,x=6,vol=None):
        return self.node('OutputMaterial',x,inputs={'Surface':sh,'Volume':vol})
def material(name):
    mat=bpy.data.materials.new(name)
    mat.use_nodes=True
    return mat,Nodes(mat.node_tree)
def plain(name,col,rough=.55,metal=0,emit=0,vertex=True,texture=None,bump=.1,scale=35,sheen=0,trans=0,coat=0):
    mat,s=material(name)
    base=s.product(s.color(-1),col,1) if vertex else col
    normal=None
    if texture:
        p=s.node('TexCoord',-6).outputs['Object']
        freckles=s.noise(p,scale,4.5,.66,x=-5)
        base=s.product(s.ramp(freckles,[(.18,texture),(.82,1.)],-2),base,2)
        normal=s.bump(freckles,bump,1/max(scale,1)*.08,x=0)
        if isinstance(rough,(float,int)):rough=s.math('MULTIPLY_ADD',freckles,.27,max(.025,rough-.135),x=1)
    k=s.principled(base,rough,metal,normal,base if emit else None,emit,trans,**{'Sheen Weight':sheen,'Coat Weight':coat})
    s.output(k.outputs[0]);mat.diffuse_color=(*tint(col),1.)
    mat['base']=list(tint(col));mat['metallic']=float(metal);mat['rough']=k.inputs['Roughness'].default_value
    return mat
def pbr(name,key,size,color=WHITE,rough=1.,metal=0.,normal=.8,weather=.25,damp=False,displace=0.,kind='mineral',turn=0):
    mat,s=material(name)
    xy=(size,size) if isinstance(size,(float,int)) else size
    coords=s.node('TexCoord',-9)
    uv=coords.outputs['UV']
    if turn:
        uv=s.node('VectorRotate',-8,inputs={'Vector':uv,'Angle':turn},rotation_type='Z_AXIS').outputs[0]
    uv=s.vec('MULTIPLY',uv,(1/xy[0],1/xy[1],1.),x=-7)
    albedo=s.tex(key,'Diffuse',uv,x=-6)
    shade=s.product(s.color(-6),color,-5)
    if weather or damp:
        position=s.node('NewGeometry',-9).outputs['Position']
        grime=s.noise(position,.68 if kind!='metal' else .075,5.,.71,-8)
        value=s.ramp(grime,[(.21,(.18,.145,.10)),(.48,(.62,.6,.556)),(.75,1.)],-5)
        shade=s.mix(shade,value,weather,'MULTIPLY',-4)
    base=s.product(albedo,shade,-3)
    nmap=s.tex(key,'nor_gl',uv,-6)
    norm=s.node('NormalMap',-3,inputs={'Strength':normal,'Color':nmap},space='TANGENT').outputs['Normal']
    r=s.tex(key,'Rough',uv,-6) if (SRC/key/'Rough.jpg').exists() else .72
    r=s.math('MULTIPLY',r,rough,x=-3)
    if displace:
        elev=s.tex(key,'Displacement',uv,-6)
        norm=s.bump(elev,.37,displace,norm,x=1)
    coat=0.
    if damp:
        spatter=s.noise(position,5.3,4.,.6,x=-7)
        basin=s.math('MULTIPLY_ADD',spatter,.16,grime,x=-4)
        wet=s.ramp(basin,[(.471,1.),(.57,.02),(.71,0.)],-2)
        base=s.mix(base,(.47,.5,.51),wet,'MULTIPLY',0)
        r=s.mix(r,.195,wet,'MIX',1)
        coat=s.math('MULTIPLY',wet,.6,x=1)
    k=s.principled(base,r,metal,norm,**{'Coat Weight':coat,'Coat Roughness':.21})
    s.output(k.outputs[0])
    mat['scan']=key;mat['tiling']=list(xy);mat['turn']=float(turn)
    mat['base']=list(tint(color));mat['metallic']=float(metal);mat['rough']=float(rough);mat['normal_strength']=float(normal)
    mat.diffuse_color=(*[min(1.,v*.35) for v in tint(color)],1)
    return mat
def lamp(name,col,strength=1,vertex=False):
    mat,s=material(name)
    base=s.product(s.color(0),col,1) if vertex else col
    em=s.node('Emission',2,inputs=[base,strength])
    s.output(em.outputs[0],4)
    mat['glow']=float(strength);mat['base']=list(tint(col));mat.diffuse_color=(*tint(col),1.)
    mat.cycles.emission_sampling='NONE'
    return mat
def window(name='Window'):
    mat,s=material(name)
    p=s.node('TexCoord',-4).outputs['Object']
    f=s.noise(p,2,5,.5,-3)
    b=s.bump(f,.26,.039)
    k=s.principled(s.product(s.color(-1),(.034,.061,.073),1),.159,.63,b,**{'Coat Weight':.57})
    s.output(k.outputs[0]);mat['base']=[.024,.055,.068];mat['rough']=.15;mat['metallic']=.67
    return mat
def specs(group):
    plain('Pitch','#1b1b18',.79)
    plain('Gunmetal','#3e454a',.39,.84,texture='#79705f',bump=.17,scale=22)
    plain('Verde','#578679',.53,.52,texture='#332823',bump=.28,scale=3.6)
    plain('Gilt','#c29754',.34,.79,texture='#76543b',bump=.17,scale=38)
    plain('Brass','#93704c',.41,.73,texture='#423624',bump=.15,scale=18)
    plain('Rain','#455c61',.079,.38,coat=.64)
    plain('Lime','#dbc6a3',.77,texture='#796e54',bump=.41,scale=13)
    plain('Tuff','#b6aaa0',.81,texture='#5a5444',bump=.4,scale=7)
    plain('Brick','#a95e39',.73,texture='#503d30',bump=.5,scale=9)
    plain('Basalt','#373d42',.61,texture='#595349',bump=.4,scale=9)
    plain('Timber','#543927',.65,texture='#775034',bump=.36,scale=16)
    plain('Sailcloth','#ece0c9',.74,texture='#a68a68',bump=.45,scale=100,sheen=.2)
    plain('Dyed','#d6cfc2',.78,texture='#989797',bump=.32,scale=76,sheen=.13)
    plain('Leaf','#92ad56',.52,texture='#445429',bump=.18,scale=14)
    window()
    lamp('Glow','#ffab50',3.8,True)
    if group in ('forum','prairie','tower'):
        pbr('Blocks','medieval_blocks_03',2.43,(1.39,1.35,1.33),.87,normal=.8,weather=.6,displace=.009)
        pbr('Rampart','old_stone_wall_02',4.35,(1.,.955,.88),.91,normal=.85,weather=.86)
        pbr('Lichen','mossy_stone_wall',2.68,(1.33,1.28,1.16),.84,normal=.88,weather=.37,damp=True)
        pbr('Patina','rusty_metal_02',(3.9,4.2),(.25,.31,.32),.63,.73,.6,.67,kind='metal')
        pbr('Slates','roof_slates_02',3.12,(.47,.52,.61),.75,.16,.92,.47)
        pbr('Black iron','medieval_blocks_03',3.23,(.245,.283,.341),.62,.48,.84,.52,kind='metal')
        pbr('Sawn','medieval_wood',(1.9,3.1),(.68,.52,.415),.88,0.,.74,.65)
    if group in ('forum','prairie'):
        pbr('Tavern roof','clay_roof_tiles_02',2.53,(.68,.66,.62),.94,normal=1.,weather=.68)
        pbr('Plaster','rough_plaster_brick_04',3.23,(1.91,1.87,1.81),.94,normal=.64,weather=.38)
        pbr('Bark','jolcham_oak_bark_01',(1.04,2.1),(.75,.66,.54),.89,normal=.86,weather=.63)
        pbr('Pavement','cobblestone_floor_08',1.72,(.99,.947,.87),.8,normal=.81,weather=.76,damp=True,displace=.017)
        pbr('Stones','monastery_stone_floor',1.93,(1.33,1.35,1.36),.78,normal=.78,weather=.54,damp=True)
        pbr('Wall','medieval_blocks_02',2.34,(.91,.85,.79),.9,normal=.91,weather=.76)
        pbr('Shingle','weathered_brown_planks',1.92,(.84,.79,.72),.91,normal=.74,weather=.71)
        pbr('Rock','mossy_rock',3.45,(.95,.93,.88),.84,normal=.91,weather=.47)
        pbr('Meadow','aerial_grass_rock',11.,(1.,1.29,.81),.83,normal=.78,weather=.21)
        pbr('Gravel','stony_dirt_path',2.5,(1.,.91,.82),.88,normal=.77,weather=.64)

