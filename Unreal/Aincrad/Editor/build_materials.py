"""Run with UE 5.9's PythonScript commandlet. Create the project's own two-sided materials."""
import unreal as u
from pathlib import Path

tools=u.AssetToolsHelpers.get_asset_tools()
ed=u.EditorAssetLibrary
graph=u.MaterialEditingLibrary
folder='/Game/Runtime'

def setup(name, ui=False):
    path=folder+'/'+name
    if ed.does_asset_exist(path):
        u.log('SAO REUSED '+path)
        return
    surf=tools.create_asset(name,folder,u.Material,u.MaterialFactoryNew())
    surf.set_editor_property('two_sided',True)
    def node(cls,x,y):
        return graph.create_material_expression(surf,cls,x,y)
    def prop(a,slot,which):
        if not graph.connect_material_property(a,slot,which):raise RuntimeError('Output connection failed '+str(which))
    def wire(a,key,b,port):
        if not graph.connect_material_expressions(a,key,b,port):raise RuntimeError('Invalid wire '+key+' to '+port)
    def constant(x,y,v):
        m=node(u.MaterialExpressionConstant,x,y);m.set_editor_property('r',v);return m
    if not ui:
        pigment=node(u.MaterialExpressionVertexColor,-690,0)
        prop(pigment,'',u.MaterialProperty.MP_BASE_COLOR)
        prop(constant(-300,420,.676),'',u.MaterialProperty.MP_ROUGHNESS)
        power=node(u.MaterialExpressionMultiply,-440,260)
        wire(pigment,'A',power,'A')
        wire(constant(-660,342,4.0),'',power,'B')
        emission=node(u.MaterialExpressionMultiply,-170,263)
        wire(pigment,'',emission,'A');wire(power,'',emission,'B')
        prop(emission,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
    else:
        surf.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT)
        surf.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
        color=node(u.MaterialExpressionTextureSampleParameter2D,-460,50)
        color.set_editor_property('parameter_name','Panel')
        color.set_editor_property('texture',ed.load_asset('/Engine/EngineResources/DefaultTexture'))
        prop(color,'RGB',u.MaterialProperty.MP_EMISSIVE_COLOR)
        prop(color,'A',u.MaterialProperty.MP_OPACITY)
    graph.layout_material_expressions(surf)
    # Final shaders compile on the destination platform during cook.
    if not ed.save_loaded_asset(surf,False):raise RuntimeError('could not save '+path)
    u.log('SAO CREATED '+path)

ed.make_directory(folder)
setup('M_Field');setup('M_Glass',True)
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
tasks=[]
for source in (root/'Art'/'Audio').glob('*.wav'):
    if ed.does_asset_exist('/Game/Runtime/Audio/'+source.stem):continue
    task=u.AssetImportTask()
    for k,v in dict(filename=str(source),destination_path='/Game/Runtime/Audio',automated=True,replace_existing=False,save=True).items():
        task.set_editor_property(k,v)
    tasks.append(task)
if tasks:tools.import_asset_tasks(tasks)
sounds=ed.list_assets('/Game/Runtime/Audio',recursive=True,include_folder=False)
u.log('SAO AUDIO: '+str(len(sounds)))
mf=u.load_class(None,'/Script/MetaHumanCharacter.MetaHumanCharacter')
u.log('SAO METAHUMAN CLASS: '+str(mf is not None))
all_actors=ed.list_assets('/MetaHumanCharacter/Optional/Presets',recursive=True,include_folder=False)
u.log('SAO METAHUMAN PRESETS: '+str(len(all_actors)))
for item in all_actors[:2]:
    obj=ed.load_asset(item)
    if obj:u.log('SAO PRESET LOADED: '+obj.get_class().get_name()+' | '+obj.get_name())
u.log('SAO GENERATION COMPLETE')
