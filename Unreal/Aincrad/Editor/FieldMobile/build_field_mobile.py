"""Run with UE PythonScript commandlet. Keep both PNG files beside this script."""
from pathlib import Path
import unreal as u
root=Path(__file__).resolve().parent
dest='/Game/Runtime'
ed=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
graph=u.MaterialEditingLibrary
ed.make_directory(dest)
def setprops(obj,**kw):
    for k,v in kw.items():obj.set_editor_property(k,v)
    return obj
def save(obj):
    if not ed.save_loaded_asset(obj,False):raise RuntimeError(str(obj))
def texture(name):
    task=setprops(u.AssetImportTask(),filename=str(root/(name+'.png')),destination_path=dest,
                  automated=True,replace_existing=True,save=False)
    tools.import_asset_tasks([task])
    if not task.get_editor_property('imported_object_paths'):raise RuntimeError('Import failed '+name)
    tex=ed.load_asset(dest+'/'+name)
    setprops(tex,compression_settings=u.TextureCompressionSettings.TC_MASKS,srgb=False,
             address_x=u.TextureAddress.TA_WRAP,address_y=u.TextureAddress.TA_WRAP)
    save(tex)
    return tex
maps=[texture(t) for t in ('T_FieldMasonry','T_FieldGrain')]
name='M_FieldMobile'
if ed.does_asset_exist(dest+'/'+name):
    mat=ed.load_asset(dest+'/'+name)
    if not isinstance(mat,u.Material):raise TypeError(str(mat))
    graph.delete_all_material_expressions(mat)
else:
    mat=tools.create_asset(name,dest,u.Material,u.MaterialFactoryNew())
setprops(mat,two_sided=True)
def node(kind,**kw):
    return setprops(graph.create_material_expression(mat,getattr(u,'MaterialExpression'+kind),0,0),**kw)
def output(src):
    if isinstance(src,tuple):return src
    if isinstance(src,(float,int)):src=node('Constant',r=float(src))
    return src,''
def wire(src,dst,pin=''):
    a,key=output(src)
    if not graph.connect_material_expressions(a,key,dst,pin):raise RuntimeError(str((a,key,dst,pin)))
    return dst
def prop(src,slot):
    a,key=output(src)
    if not graph.connect_material_property(a,key,getattr(u.MaterialProperty,'MP_'+slot)):raise RuntimeError(slot)
def op(kind,a,b):
    dst=node(kind)
    wire(a,dst,'A')
    return wire(b,dst,'B')
def add(a,b):return op('Add',a,b)
def mul(a,b):return op('Multiply',a,b)
def sat(a):return wire(a,node('Saturate'))
pig=node('VertexColor')
uv=node('TextureCoordinate',coordinate_index=1)
idx=wire(uv,node('ComponentMask',r=True,g=False,b=False,a=False))
rough=wire(uv,node('ComponentMask',r=False,g=True,b=False,a=False))
samples=[node('TextureSample',texture=t,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_MASKS) for t in maps]
# Triangular basis, constant across each triangle. UV0 repeats through the standard sampler.
detail=0.
for i in range(5):
    weight=sat(op('Subtract',1.,wire(op('Subtract',idx,i+1),node('Abs'))))
    delta=add(mul((samples[i//3],'RGB'[i%3]),1.275),-1.)
    detail=add(detail,mul(weight,delta))
prop(sat(mul(pig,add(1.,detail))),'BASE_COLOR')
prop(mul(pig,mul((pig,'A'),4.)),'EMISSIVE_COLOR')
base=add(rough,mul(.676,op('Subtract',1.,sat(mul(rough,1024.)))))
prop(sat(add(base,mul(detail,-.32))),'ROUGHNESS')
graph.layout_material_expressions(mat)
# The headless editor has no renderer. Cook compiles the saved graph for
# the visionOS Metal target using the project's actual permutation set.
save(mat)
u.log('SAO CREATED '+dest+'/'+name)

for wav in (root.parents[1]/'Art'/'LegacySound').glob('Legacy_*.wav'):
    if ed.does_asset_exist(dest+'/Audio/'+wav.stem):continue
    ingest=setprops(u.AssetImportTask(),filename=str(wav),destination_path=dest+'/Audio',automated=True,replace_existing=False,save=True)
    tools.import_asset_tasks([ingest])
    if not ingest.get_editor_property('imported_object_paths'):raise RuntimeError('Missing sound '+wav.stem)
u.log('SAO Legacy audio ready')
