"""Mesh and shader instancing for the set dressings shared by the movie and landscape."""
from geometry import *
from surfaces import Nodes,material,wire
import scan_data
from functools import lru_cache

TREES=('island_tree_01','tree_small_02','fir_sapling_medium','island_tree_02','pine_sapling_small')
PLANTS=('shrub_02','grass_medium_01','fern_02','dandelion_01','flower_gazania','celandine_01')
ASSEMBLIES=('wooden_lantern_01','wooden_bucket_02','wine_barrel_01','wooden_crate_01','wooden_crate_02','pocket_watch','large_castle_door')
@lru_cache(None)
def capture(key,mi):
    j=scan_data.info(key);desc=j['materials'][mi]
    name=desc['name']
    mat,s=material('Scan · '+name)
    mat['source']=key;mat['primitive']=int(mi)
    def read(node,data=False):
        name=j['images'][j['textures'][node['index']]['source']]['uri']
        img=bpy.data.images.load(str(SRC/key/name),check_existing=True)
        if data:img.colorspace_settings.name='Non-Color'
        return s.node('TexImage',-6,inputs={},image=img).outputs[0]
    pbr=desc['pbrMetallicRoughness']
    diffuse=read(pbr['baseColorTexture'])
    nrm=s.node('NormalMap',-3,inputs={'Strength':.73,'Color':read(desc['normalTexture'],True)}).outputs['Normal'] if 'normalTexture' in desc else None
    rough=.55;metal=pbr.get('metallicFactor',0.)
    if pbr.get('metallicRoughnessTexture'):
        arm=s.node('SeparateColor',-4,inputs=[read(pbr['metallicRoughnessTexture'],True)])
        diffuse=s.mix(diffuse,arm.outputs[0],.52,'MULTIPLY',-3)
        rough=s.math('MULTIPLY_ADD',arm.outputs[1],.92,.027,x=-3,clamp=True)
        metal=s.math('MULTIPLY',arm.outputs[2],metal,x=-3)
    oi=s.node('ObjectInfo',-5)
    scatter=oi.outputs['Random']
    factor=s.math('MULTIPLY_ADD',scatter,.425,.765,x=-2)
    color=s.product(s.product(diffuse,factor,-1),oi.outputs['Color'],x=0)
    alpha=None
    if (SRC/key/'cutout.png').exists() and desc.get('alphaMode') in ('MASK','BLEND'):
        m=bpy.data.images.load(str(SRC/key/'cutout.png'),check_existing=True);m.colorspace_settings.name='Non-Color'
        alpha=s.node('TexImage',-3,inputs={},image=m).outputs[0]
        alpha=s.math('GREATER_THAN',alpha,.198 if key in TREES else .36,x=0)
    plant=key in PLANTS or (key in TREES and alpha is not None)
    if plant:
        # A thin wax coating spreads the glint; most of the surface is diffuse leaf tissue.
        rough=s.math('MAXIMUM',rough,.543 if key in TREES else .437,x=-1)
        metal=0.
        leaf=s.ramp(scatter,[(.06,(.79,.93,.78)),(.45,(.94,1.,.84)),(.86,(1.,.91,.65))],x=-2)
        color=s.product(s.product(color,leaf,x=1),(1.65,1.74,1.32) if key in TREES else (1.33,1.46,.93),x=2)
    if 'glass' in name:
        color=s.product(color,(1.,.615,.223),x=2)
    node=s.principled(color,rough,metal,nrm,color if 'glass' in name else None,3.1 if 'glass' in name else 0.,**{'Alpha':alpha})
    sh=node.outputs[0]
    if plant:
        node.inputs['Specular IOR Level'].default_value=.235
        # A weak backlit component for leaf tissue. Alpha still clips both lobes.
        translucent=s.node('BsdfTranslucent',4,inputs={'Color':s.product(color,alpha if alpha is not None else 1.,x=2),'Normal':nrm})
        if alpha is not None:
            hole=s.node('BsdfTransparent',3)
            tr=s.node('MixShader',5,inputs=[alpha,hole.outputs[0],translucent.outputs[0]]).outputs[0]
        else:tr=translucent.outputs[0]
        sh=s.node('MixShader',6,inputs=[.235,sh,tr]).outputs[0]
    s.output(sh,x=8)
    return mat
@lru_cache(None)
def geometry(key,which,lod):
    src=[]
    if key in TREES:
        with np.load(WORK/'library'/f'{key}-{which}-{lod}.npz') as a:
            for i in range(len(scan_data.info(key)['materials'])):
                s=str(i)
                if 'v'+s in a:src.append((a['v'+s],a['f'+s],a['u'+s],a['n'+s],i))
            if 'v9' in a:src.append((a['v9'],a['f9'],a['u9'],a['n9'],9))
    else:
        for v,q,uv,n,mi in scan_data.raw(key,which,key in ASSEMBLIES):
            if lod and len(q)>3400 and key not in PLANTS:
                size=(v.max(0)-v.min(0)).max()/(43 if lod==1 else 24)
                v,q,uv,n=scan_data.cluster(v,q,uv,n,size)
            src.append((v,q,uv,n,mi))
    size=sum(len(item[0]) for item in src)
    verts=np.concatenate([i[0] for i in src],axis=0)
    normal=np.concatenate([i[3] for i in src],axis=0)
    uv=np.concatenate([i[2] for i in src],axis=0)
    faces=[];slot=[];first=0
    mesh=bpy.data.meshes.new(f'{key} · {which:02} · L{lod}')
    for k,(v,q,tex,n,mi) in enumerate(src):
        mesh.materials.append(capture('fir_sapling_medium' if key in ('fir_sapling_medium','pine_sapling_small') else 'tree_small_02',1) if mi==9 else capture(key,mi))
        faces.append(q+first);first+=len(v)
        slot.extend([k]*len(q))
    faces=np.ascontiguousarray(np.concatenate(faces,axis=0),dtype=np.int32)
    mesh.vertices.add(size);mesh.vertices.foreach_set('co',verts.astype('f').ravel())
    mesh.loops.add(faces.size);mesh.loops.foreach_set('vertex_index',faces.ravel())
    mesh.polygons.add(len(faces));mesh.polygons.foreach_set('loop_start',np.arange(0,faces.size,3,dtype=np.int32))
    mesh.polygons.foreach_set('material_index',np.asarray(slot,dtype=np.int32))
    mesh.polygons.foreach_set('use_smooth',np.ones(len(faces),dtype=np.bool_))
    mesh.uv_layers.new(name='UVMap').data.foreach_set('uv',uv[faces.ravel()].astype('f').ravel())
    mesh.update(calc_edges=True)
    if len(verts)<300000:mesh.normals_split_custom_set_from_vertices(normal)
    mesh['source']=key;mesh['lod']=lod
    return mesh
def place(col,key,where,yaw=0,scale=1.,which=0,lod=0,color=WHITE,tag='',name=None):
    mesh=geometry(key,which,lod)
    ob=link(name or mesh.name,mesh,col)
    ob.location=where
    ob.rotation_euler=(0,0,yaw) if isinstance(yaw,(float,int)) else yaw
    ob.scale=tint(scale)
    ob.color=(*tint(color),1.)
    return mark(ob,tag)

