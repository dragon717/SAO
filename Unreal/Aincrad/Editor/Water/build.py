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
name='M_ShallowWater'
if ed.does_asset_exist(dest+'/'+name):
    mat=ed.load_asset(dest+'/'+name)
    if not isinstance(mat,u.Material):raise TypeError(str(mat))
    graph.delete_all_material_expressions(mat)
else:
    mat=tools.create_asset(name,dest,u.Material,u.MaterialFactoryNew())
setprops(mat,two_sided=True,blend_mode=u.BlendMode.BLEND_TRANSLUCENT,shading_model=u.MaterialShadingModel.MSM_UNLIT)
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
tex=texture('T_WaterNoise')
pins=dict(EyeRay=node('CameraVectorWS'),PosCm=node('WorldPosition'),ClockSec=node('Time'),Bank=node('TextureObject',texture=tex,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_MASKS))
for key,default in [('Ripple',(0,0,0,0)),('Weather',(0,0,0,0)),('SunDir',(.54,-.69,.48,0))]:
    v=node('VectorParameter',parameter_name=key,default_value=u.LinearColor(*default))
    pins[key]=op('AppendVector',v,(v,'A'))
custom=node('Custom',code=(root/'Water.hlsl').read_text(),inputs=[setprops(u.CustomInput(),input_name=k) for k in pins],output_type=u.CustomMaterialOutputType.CMOT_FLOAT4)
for key,value in pins.items():wire(value,custom,key)
prop(wire(custom,node('ComponentMask',r=True,g=True,b=True,a=False)),'EMISSIVE_COLOR')
opacity=wire(custom,node('ComponentMask',r=False,g=False,b=False,a=True))
# The original stream crosses a two-centimetre decorative sheet in the
# training meadow. A long depth fade makes it completely disappear there.
prop(mul(opacity,node('DepthFade',fade_distance_default=2.3)),'OPACITY')
graph.layout_material_expressions(mat)
save(mat)
