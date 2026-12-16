"""Load the selected CC0 stock costumes in the reference pose. No external I/O in the runtime."""
from geometry import *
from surfaces import Nodes,material
import struct
from functools import lru_cache
EXTRAS=SRC/'extras'
def read(name):
    raw=(EXTRAS/(name+'.glb')).read_bytes()
    assert raw[:4]==b'glTF' and int.from_bytes(raw[8:12],'little')==len(raw)
    n=int.from_bytes(raw[12:16],'little')
    data=json.loads(raw[20:20+n])
    def view(i):
        j=data['bufferViews'][i]
        p=28+n+j.get('byteOffset',0)
        return raw[p:p+j['byteLength']]
    def access(i):
        a=data['accessors'][i]
        dtype={5126:'<f4',5125:'<u4',5123:'<u2'}[a['componentType']]
        return np.frombuffer(view(a['bufferView']),dtype=dtype,offset=a.get('byteOffset',0)).reshape(a['count'],-1)
    prim=data['meshes'][0]['primitives'][0]
    att=prim['attributes']
    v=access(att['POSITION'])[:,[0,2,1]].copy();v[:,1]*=-1
    norm=access(att['NORMAL'])[:,[0,2,1]].copy();norm[:,1]*=-1
    q=access(prim['indices']).reshape(-1,3).astype(np.int32)
    uv=access(att['TEXCOORD_0']).copy()
    uv[:,1]=1.-uv[:,1]
    images=[]
    for k,img in enumerate(data['images']):
        fname=WORK/'library'/(name+str(k)+'.'+img['mimeType'].split('/')[-1])
        if not fname.exists():fname.write_bytes(view(img['bufferView']))
        images.append(fname)
    return v,q,uv,norm,images
@lru_cache(None)
def surface(name,paths):
    m,s=material('Costume · '+name)
    colors=[]
    for k,p in enumerate(paths):
        img=bpy.data.images.load(str(p),check_existing=True)
        if k!=0:img.colorspace_settings.name='Non-Color'
        colors.append(s.node('TexImage',-5,image=img).outputs[0])
    raw=s.node('ObjectInfo',-4).outputs['Color']
    p=s.node('TexCoord',-6).outputs['Object']
    h=s.node('SeparateXYZ',-4,inputs=[p]).outputs[2]
    mask=s.ramp(s.math('MULTIPLY',h,.56,x=-3),[(0,.15),(.095,.83),(.47,.88),(.75,.793),(.827,.77),(.913,.04),(.945,.1),(1.,.67)],-2)
    dye=s.mix((1.,1.,1.),raw,mask,x=-1)
    # The clothing takes the dye. Add a different tone to the head covering,
    # preserving the face and hands and softening saturated dyed wool in shade.
    base=s.product(colors[0],dye,0)
    cloth=s.node('HueSaturation',1,inputs={'Color':base,'Saturation':.649,'Value':.96}).outputs[0]
    if name=='medieval-peasant-woman':
        linen=s.ramp(h,[(1.31,.071),(1.474,.36),(1.61,.167),(1.671,.734)],0)
        dye2=s.mix((1.,1.,1.),raw,linen,x=1)
        base=s.product(cloth,dye2,2)
    else:base=cloth
    dust=s.ramp(s.noise(p,5.9,4.6,.73,-3),[(.12,.263),(.72,1.)],-1)
    base=s.mix(base,dust,.36,'MULTIPLY',1)
    arm=s.node('SeparateColor',-2,inputs=[colors[1]])
    rough=s.math('MULTIPLY_ADD',arm.outputs[1],.73,.25,x=0,clamp=True)
    metallic=s.math('MULTIPLY',arm.outputs[2],.66,x=0)
    norm=s.node('NormalMap',2,inputs={'Strength':.61,'Color':colors[2]}).outputs[0]
    thread=s.noise(p,266.,3.27,.681,x=-4)
    age=s.ramp(thread,[(.123,.41),(.43,.75),(.72,1.)],0)
    grit=s.bump(thread,.19,.00053,norm,x=3)
    k=s.principled(s.product(base,age,3),rough,metallic,grit,**{'Sheen Weight':.113,'Specular IOR Level':.34})
    s.output(k.outputs[0])
    m['costume']=name;m['base']=[.91,.86,.74]
    return m
def plates():
    from cinema import world,light,target
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc=bpy.context.scene
    c=collection('Costumes · test')
    names=[]
    for f in sorted(EXTRAS.glob('*.glb')):
        try:v,q,uv,n,paths=read(f.stem)
        except (AssertionError,KeyError):continue
        names.append(f.stem)
        v[:,2]-=v[:,2].min();v*=1.83/v[:,2].max()
        print(len(names),f.stem,len(q),v.min(0).round(3),v.max(0).round(3),flush=True)
        mat=surface(f.stem,tuple(paths))
        obj=obj_arrays(f.stem,v,q,c,mat,uv)
        obj.data.normals_split_custom_set_from_vertices(n)
        for k in range(4):
            ob=obj if k==0 else instance(obj,c,(0,0,0))
            ob.location.x=(k-1.5)*1.45
            ob.location.z=-(len(names)-1)*2.04
            ob.rotation_euler.z=(0,.75,pi*.5,pi)[k]
    world(sc,(.422,.468,.506),.89)
    light(c,'Key',(-4,-6,3),(0,0,-len(names)),973,'#ffddc5',6.1,16)
    light(c,'Rim',(4,3.,4),(0,0,-len(names)),866,'#d3eaff',4.,12)
    cam=bpy.data.cameras.new('Lens');ob=link('Lens',cam,c)
    sc.camera=ob;cam.type='ORTHO';cam.ortho_scale=max(5.91,len(names)*2.04)
    ob.location=(0,-13,1.935-len(names)*1.02);target(ob,(0,0,ob.location.z))
    sc.render.resolution_x=896;sc.render.resolution_y=round(306*len(names));sc.render.resolution_percentage=100
    sc.render.engine='BLENDER_EEVEE';sc.eevee.taa_render_samples=7
    sc.render.filepath=str(WORK/'inspect/costumes.jpg');sc.render.image_settings.file_format='JPEG';sc.render.image_settings.quality=96
    bpy.ops.render.render(write_still=True)

