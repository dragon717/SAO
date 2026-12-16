"""Read-only measurement pass over an already modelled Blender stage.

The resulting JSON stores the editable, authored state separately from the native
renderer coefficients and the game read-back. Avoid absolute workstation paths.
"""
import bpy,sys,os,math,json,hashlib,argparse
from pathlib import Path
from collections import Counter
sys.path.insert(0,str(Path(__file__).resolve().parent))
from cinema import curves,activate,span,shot_for,WORK,SHOTS
from mathutils import Vector

def plain(value):
    if value is None or isinstance(value,(bool,int,str)):return value
    if isinstance(value,float):return round(value,9) if math.isfinite(value) else None
    if isinstance(value,bpy.types.ID):return value.name
    if hasattr(value,'items'):return {k:plain(v) for k,v in value.items()}
    try:return [plain(a) for a in value]
    except TypeError:return str(value)

def settings(obj,params):
    return {key:plain(getattr(obj,key)) for key in params.split() if hasattr(obj,key)}
def digest(path):
    with path.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
def custom(x):
    return {k:plain(v) for k,v in x.items() if not k.startswith('_')}
def animation(block):
    result=[]
    for fc in curves(block):
        result.append({'rna':fc.data_path,'component':fc.array_index,
          'points':[[round(k.co.x,5),round(k.co.y,9),k.interpolation] for k in fc.keyframe_points],
          'modifiers':[f.type for f in fc.modifiers]})
    return result
def pack_path(path):
    p=Path(bpy.path.abspath(path))
    return p.relative_to(WORK).as_posix() if p.is_relative_to(WORK) else p.name
def media(block):
    checksum=None
    if block.packed_file:checksum=hashlib.sha256(block.packed_file.data).hexdigest()
    elif block.filepath:
        path=Path(bpy.path.abspath(block.filepath))
        if path.is_file():checksum=digest(path)
    if block.filepath and not checksum:raise FileNotFoundError(block.filepath)
    out={'path':pack_path(block.filepath),'sha256':checksum}
    if isinstance(block,bpy.types.Image):
        out['color_space']=block.colorspace_settings.name
        out['size_px']=list(block.size)
        out['source']=block.source
        out['alpha_mode']=block.alpha_mode
    return out

def network(tree):
    entries=[]
    if tree is None:return {}
    names={n:i for i,n in enumerate(tree.nodes)}
    for node,i in names.items():
        n={'id':i,'type':node.bl_idname,'name':node.name}
        if node.label:n['label']=node.label
        if getattr(node,'image',None):n['image']=node.image.name
        opts=settings(node,'operation blend_type interpolation extension projection projection_blend noise_dimensions noise_type normalize distribution feature distance rotation_type convert_from convert_to space uv_map layer_name gradient_type vector_type direction_type mode clamp_type use_clamp')
        if opts:n['parameters']=opts
        if hasattr(node,'color_ramp'):
            n['ramp']={'method':node.color_ramp.interpolation,'stops':[[round(e.position,8),plain(e.color)] for e in node.color_ramp.elements]}
        parameters={}
        for idx,p in enumerate(node.inputs):
            key=f'{idx} {p.name}'
            if p.is_linked:
                parameters[key]={'links':[[names[v.from_node],v.from_socket.identifier] for v in p.links]}
            elif p.enabled and hasattr(p,'default_value'):
                parameters[key]=plain(p.default_value)
        if parameters:n['inputs']=parameters
        entries.append(n)
    return {'nodes':entries,'animation':animation(tree)}
def lamp(l):
    d=l.data
    m=l.matrix_world
    row={'name':l.name,'type':d.type,'position':plain(m.translation),'local_z_world':plain(m.col[2].xyz.normalized()),
         'color_linear':plain(d.color),'power':round(d.energy,7),'power_unit':'W/m²' if d.type=='SUN' else 'W',
         'world_transform':plain(m),'hidden':bool(l.hide_render)}
    row.update(settings(d,'angle shadow_soft_size shape size size_y spot_size spot_blend cutoff_distance spread use_shadow use_custom_distance use_temperature temperature diffuse_factor specular_factor volume_factor'))
    if d.type=='SUN':
        row['angle_deg']=round(math.degrees(d.angle),7)
        x,y,z=m.col[2].xyz.normalized()
        row['godot_to_sun']=[x,z,-y]
        row['altitude_deg']=round(math.degrees(math.asin(z)),5)
    row['object_keys']=animation(l);row['data_keys']=animation(d)
    return row

def describe(scene,folder):
    stage=scene.get('stage')
    assert stage in ('entry','forum','prairie','tower')
    reference={'entry':55,'forum':308,'prairie':1177,'tower':1856}[stage]
    bpy.context.window.scene=scene
    activate(scene,reference)
    materials=Counter()
    camera=[];lights=[];volumes=[]
    for ob in scene.objects:
        if ob.type=='LIGHT':lights.append(lamp(ob))
        if ob.type=='CAMERA':
            cam=ob.data
            camera.append({'name':ob.name,'shot':ob.get('shot',1),
              **settings(cam,'type sensor_width sensor_height sensor_fit clip_start clip_end lens shift_x shift_y'),
              'dof':settings(cam.dof,'use_dof focus_distance aperture_fstop aperture_blades aperture_ratio aperture_rotation'),
              'object_keys':animation(ob),'data_keys':animation(cam)})
        if ob.type in ('MESH','CURVE','FONT','VOLUME'):
            for slot in ob.material_slots:
                if slot.material:materials[slot.material]+=1
        if ob.type=='VOLUME':
            volumes.append({'name':ob.name,'grid':ob.data.name,'matrix':plain(ob.matrix_world),
                'properties':custom(ob),'materials':[p.material.name for p in ob.material_slots if p.material],
                'animation':animation(ob)})
    # Materials are sorted by datablock name, never by their export index.
    doc={'stage':stage,'blender_version':bpy.app.version_string,
         'source_sha256':digest(Path(bpy.data.filepath)),'snapshot_frame':reference,
         'metres_per_unit':scene.unit_settings.scale_length,
         'frame_range':[scene.frame_start,scene.frame_end],'objects':len(scene.objects),
         'scene':settings(scene.render,'engine fps fps_base resolution_x resolution_y resolution_percentage film_transparent use_motion_blur motion_blur_shutter motion_blur_position'),
         'color_management':settings(scene.view_settings,'view_transform look exposure gamma'),
         'eevee':settings(scene.eevee,'taa_render_samples shadow_ray_count shadow_step_count shadow_pool_size volumetric_start volumetric_end volumetric_tile_size volumetric_samples use_volumetric_shadows volumetric_shadow_samples volumetric_sample_distribution use_raytracing use_fast_gi fast_gi_method fast_gi_distance fast_gi_ray_count'),
         'scene_keys':animation(scene),'lights':lights,'cameras':camera,
         'world':network(scene.world.node_tree) if scene.world else {},
         'volume_files':{v.name:media(v) for v in bpy.data.volumes if v.users},
         'volume_instances':volumes,
         'materials':[{'name':m.name,'slot_count':count,'display_rgba':plain(m.diffuse_color),'properties':custom(m),
                       'network':network(m.node_tree)} for m,count in sorted(materials.items(),key=lambda x:x[0].name)],
         'images':{im.name:media(im) for im in bpy.data.images if im.users and im.source=='FILE' and im.filepath}}
    folder.mkdir(parents=True,exist_ok=True)
    (folder/(stage+'.json')).write_text(json.dumps(doc,ensure_ascii=False,indent=1,allow_nan=False),encoding='utf-8')
    print('ART LOG',stage,len(materials),'materials',len(lights),'lights',len(camera),'cameras',len(volumes),'cloud instances',len(doc['images']),'files',flush=True)
    if stage=='entry':
        meta=[]
        for f in range(1,181):
            activate(scene,f)
            camera=scene.camera
            d=camera.data
            meta.append({'frame':f,'shot':shot_for(f),'matrix_world':plain(camera.matrix_world),
                'focal_length_mm':d.lens,'sensor_width_mm':d.sensor_width,'focus_distance':d.dof.focus_distance,
                'fstop':d.dof.aperture_fstop,'shutter':scene.render.motion_blur_shutter,
                'exposure':scene.view_settings.exposure})
        (folder/'entry_lens.json').write_text(json.dumps(meta,ensure_ascii=False,indent=1,allow_nan=False),encoding='utf-8')
if __name__=='__main__':
    ap=argparse.ArgumentParser()
    ap.add_argument('destination',type=Path)
    opts=ap.parse_args(sys.argv[sys.argv.index('--')+1:])
    describe(bpy.context.scene,opts.destination)

