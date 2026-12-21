"""Shared UE 5.9 material authoring helpers."""
from pathlib import Path
import unreal as u
root=Path(__file__).resolve().parents[2]
dest='/Game/Runtime/People'
def folder(path):
    global dest
    dest=path
    if not ed.does_directory_exist(dest):ed.make_directory(dest)
ed=u.EditorAssetLibrary; tools=u.AssetToolsHelpers.get_asset_tools(); graph=u.MaterialEditingLibrary
def settings(obj,**kw):
    for k,v in kw.items(): obj.set_editor_property(k,v)
    return obj
def save(obj):
    if not ed.save_loaded_asset(obj,False): raise RuntimeError(str(obj))
def texture(path,name,kind='color'):
    task=settings(u.AssetImportTask(),filename=str(path),destination_path=dest,destination_name=name,
        automated=True,replace_existing=True,replace_existing_settings=True,save=False)
    tools.import_asset_tasks([task])
    paths=task.get_editor_property('imported_object_paths')
    if not paths: raise RuntimeError('Import '+str(path))
    t=ed.load_asset(paths[0])
    settings(t,srgb=kind=='color',compression_settings={'color':u.TextureCompressionSettings.TC_DEFAULT,
        'normal':u.TextureCompressionSettings.TC_NORMALMAP,'mask':u.TextureCompressionSettings.TC_MASKS}[kind],
        address_x=u.TextureAddress.TA_WRAP,address_y=u.TextureAddress.TA_WRAP,never_stream=False)
    save(t)
    return t
def start(name,twosided=False):
    global mat
    if ed.does_asset_exist(dest+'/'+name):
        mat=ed.load_asset(dest+'/'+name)
        if not isinstance(mat,u.Material):raise TypeError(str(mat))
        graph.delete_all_material_expressions(mat)
    else:mat=tools.create_asset(name,dest,u.Material,u.MaterialFactoryNew())
    settings(mat,two_sided=twosided)
def node(kind,**kw):
    return settings(graph.create_material_expression(mat,getattr(u,'MaterialExpression'+kind),0,0),**kw)
def arg(src):
    if isinstance(src,tuple):return src
    if isinstance(src,(float,int)):return node('Constant',r=src),''
    return src,''
def wire(src,dst,slot=''):
    a,name=arg(src)
    if not graph.connect_material_expressions(a,name,dst,slot):raise RuntimeError('wire '+str(slot))
    return dst
def setout(src,slot):
    a,name=arg(src)
    if not graph.connect_material_property(a,name,getattr(u.MaterialProperty,'MP_'+slot)):raise RuntimeError(slot)
def custom(text,pins,dimensions=3):
    n=node('Custom',code=text,inputs=[settings(u.CustomInput(),input_name=k) for k in pins],
        output_type=getattr(u.CustomMaterialOutputType,'CMOT_FLOAT'+str(dimensions)))
    for k,v in pins.items():wire(v,n,k)
    return n
def op(key,a,b):
    n=node(key);wire(a,n,'A');return wire(b,n,'B')
def mul(a,b):return op('Multiply',a,b)
def done():
    graph.layout_material_expressions(mat);save(mat);u.log('SAO_FINISH '+mat.get_path_name())
def sampler(tex,kind='COLOR'):
    return node('TextureSample',texture=tex,sampler_type=getattr(u.MaterialSamplerType,'SAMPLERTYPE_'+kind))
def uv1(channel):
    return wire(node('TextureCoordinate',coordinate_index=1),node('ComponentMask',r=channel==0,g=channel==1,b=False,a=False))
