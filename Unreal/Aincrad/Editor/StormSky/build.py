"""Run with UE PythonScript commandlet. Keep T_StormBank.png beside this script."""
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
name='M_StormSky'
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
tex=texture('T_StormBank')
pins=dict(EyeRay=node('CameraVectorWS'),Base=pig,Bank=node('TextureObject',texture=tex,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_MASKS))
for key in ('LocalEye','Weather'):
    pins[key]=node('VectorParameter',parameter_name=key)
pins['PhaseSec']=node('ScalarParameter',parameter_name='PhaseSec')
custom=node('Custom',code=(root/'StormSky.hlsl').read_text(),inputs=[setprops(u.CustomInput(),input_name=k) for k in pins],output_type=u.CustomMaterialOutputType.CMOT_FLOAT3)
for key,value in pins.items():wire(value,custom,key)
prop(custom,'BASE_COLOR')
prop(mul(custom,mul((pig,'A'),4.)),'EMISSIVE_COLOR')
prop(.676,'ROUGHNESS')
graph.layout_material_expressions(mat)
save(mat)
u.log('STORM CREATED')
