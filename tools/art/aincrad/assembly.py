"""Assemble an editable 90-second cut from four current .blend stages.
Run in Blender. All linked source data become local, including sky maps and cloud volumes.
No source file is overwritten. The cut uses scene strips, not a pre-rendered movie.
"""
import sys,os,bpy,argparse,json,hashlib
from pathlib import Path
sys.path.insert(0,str(Path(__file__).parent))
from cinema import SHOTS,span,FPS,TOTAL,inspect_view
from geometry import WORK,ROOT,DELIVERY
NAMES={'entry':'01  接入 · 暗室与光纤','forum':'02  起始之城镇 · 转移门与东街',
       'prairie':'03  第一层 · 草坡至迷宫','tower':'04  浮游城 · 云海外景'}
KEYS={'entry':55,'forum':309,'prairie':1182,'tower':1856}
INFO="""艾恩葛朗特 · 潜行

剪辑场景 00 包含 14 段摄影安排，共 2,160 帧。场景下拉菜单中的 01 至 04 是可编辑的 Blender 制作场景。
选中一处场景，在时间轴点到标记之间即可切换摄影机。小键盘 0 进出相机视图，Home 框选场景。
各段使用同一套绝对帧号。动画可在曲线编辑器与形态键面板修改。第 01 场镜头从桌面一直进入光圈，没有镜头切换。
起始之城镇以广场中央为水平原点，北为 +Y，东为 +X。内景每单位一米，外景每单位一百米。
百层板按实际编号分组。上层宫殿与倒悬岩体是独立可编辑物体。每个云体为 OpenVDB 体积实例。
使用 F12 可从 Blender 场景本身渲染预览。电影母版另经原生光线追踪、体积光照和镜头处理，详见目录中的制作说明。
影片与模型使用作者提供的项目参考，城镇细部和镜头均为本次创作。场景地图与艺术推定列在考据文档里。
"""
def presentation(scene):
    scene.frame_set(KEYS[scene['stage']])
    scene.render.resolution_x=3840;scene.render.resolution_y=2160
    scene.render.resolution_percentage=100
    scene.render.filepath='//renders/'+scene['stage']+'/'
    scene.render.fps=FPS
    scene.sync_mode='FRAME_DROP'
    scene.name=NAMES[scene['stage']]
    scene.use_fake_user=True

def reset_path(block):
    # Packed bytes are written first. Replace the absolute source name by a unique,
    # relative unpacking destination so that e.g. two Diffuse.jpg files never collide.
    p=Path(bpy.path.abspath(block.filepath))
    if p.is_relative_to(WORK):
        if hasattr(block,'filepath_raw'):block.filepath_raw='//media/'+p.relative_to(WORK).as_posix()
def package(dest,stages,audio):
    # Open the largest scene directly. Making thousands of instances local via append
    # is needlessly quadratic on some Blender versions.
    bpy.ops.wm.open_mainfile(filepath=str(stages[2].resolve()),load_ui=False,use_scripts=False)
    window=bpy.context.window
    pasture=window.scene
    master=bpy.data.scenes.new('Cut')
    window.scene=master
    master.name='00  潜行 · 90 秒剪辑'
    master['stage']='cut'
    master.frame_start=1;master.frame_end=TOTAL
    master.render.resolution_x=3840;master.render.resolution_y=2160;master.render.resolution_percentage=100
    master.render.fps=FPS;master.render.fps_base=1.
    master.render.image_settings.file_format='PNG'
    master.render.image_settings.color_mode='RGB'
    master.render.filepath='//renders/cut/'
    master.render.use_sequencer=True
    master.sync_mode='FRAME_DROP'
    master.view_settings.view_transform='AgX'
    master.view_settings.look='AgX - Medium High Contrast'
    master.use_fake_user=True
    edit=master.sequence_editor_create()
    sheets={}
    record={}
    for i,(stage,path) in enumerate(zip(NAMES,stages)):
        if i==2:sc=pasture
        else:
            with bpy.data.libraries.load(str(path),link=False,relative=False) as (origin,new):
                assert len(origin.scenes)==1,(path,origin.scenes)
                new.scenes=list(origin.scenes)
            sc=new.scenes[0]
        assert sc.get('stage')==stage
        sheets[stage]=sc
        window.scene=sc
        presentation(sc)
        window.scene=master
        strip=edit.strips.new_scene(sc.name,sc,1,sc.frame_start)
        if hasattr(strip,'scene_input'):strip.scene_input='CAMERA'
        assert strip.frame_final_start==sc.frame_start and strip.frame_final_end==sc.frame_end+1,(strip.name,strip.frame_final_start,strip.frame_final_end)
        record[stage]={'name':sc.name,'range':[sc.frame_start,sc.frame_end],'objects':len(sc.objects),
            'cameras':len([k for k in sc.objects if k.type=='CAMERA'])}
        print('SOURCE SCENE',stage,record[stage],flush=True)
    for i,k in enumerate(SHOTS):
        master.timeline_markers.new(k[3],frame=span(i+1)[0])
    if audio:
        strip=edit.strips.new_sound('原声 · 48 kHz',str(audio.resolve()),2,1)
        assert strip.frame_final_duration==TOTAL,(strip.frame_final_duration,TOTAL)
    bpy.data.texts.new('00 · 请先阅读').write(INFO+'\n\n'+'\n'.join('%04d – %04d   %s'%(*span(j+1),k[3]) for j,k in enumerate(SHOTS)))
    bpy.data.texts.new('剪辑与比例.json').write(json.dumps(record,ensure_ascii=False,indent=2))
    update_calibration()
    bpy.data.texts.new('02 · 配乐和节拍').write((DELIVERY/'制作记录/音乐/编排与混音.md').read_text(encoding='utf-8'))
    bpy.data.texts.new('03 · 场景考据').write((ROOT/'docs/浮游城/考据与取景.md').read_text(encoding='utf-8'))
    bpy.data.orphans_purge(do_recursive=True)
    canonical={}
    for im in list(bpy.data.images):
        if im.source!='FILE' or not im.filepath:continue
        key=(bpy.path.abspath(im.filepath),im.colorspace_settings.name,im.alpha_mode)
        if key in canonical:
            im.user_remap(canonical[key])
            bpy.data.images.remove(im)
        else:canonical[key]=im
    bpy.ops.file.pack_all()
    # Confirm actual media storage. Unused images with no external file are ignored.
    for im in bpy.data.images:
        if im.users>0 and im.source in ('FILE','SEQUENCE') and im.filepath:
            assert im.packed_file,('not packed',im.name,im.filepath)
            reset_path(im)
    for vol in bpy.data.volumes:
        assert vol.packed_file,('not packed',vol.name,vol.filepath)
    for sound in bpy.data.sounds:
        assert sound.packed_file,('not packed',sound.name)
    print('MEDIA PACKED',len(bpy.data.images),'pictures',len(bpy.data.volumes),'clouds',len(bpy.data.sounds),'recordings',flush=True)
    window.scene=sheets['forum']
    inspect_view(window.scene)
    for screen in bpy.data.screens:
        for area in screen.areas:
            if area.type=='VIEW_3D':
                space=area.spaces.active
                space.region_3d.view_camera_zoom=7.
                space.shading.type='SOLID'
                space.shading.show_cavity=False
    bpy.context.preferences.filepaths.save_version=0
    dest.parent.mkdir(parents=True,exist_ok=True)
    bpy.ops.wm.save_as_mainfile(filepath=str(dest.resolve()),relative_remap=False,compress=True)

def update_calibration():
    notes=DELIVERY/'制作记录/表面与日照'
    readings={
        '01 · 实机光线与材质.tres':ROOT/'art/world/aincrad/film_look.tres',
        '04 · 实机调校':notes/'实机调校.md',
        '05 · 灯具与日光.csv':notes/'灯光.csv',
        '06 · 材质槽与贴图层.csv':notes/'表面材质.csv',
    }
    for name,path in readings.items():
        if not path.is_file():continue
        doc=bpy.data.texts.get(name) or bpy.data.texts.new(name)
        doc.clear()
        doc.write(path.read_text(encoding='utf-8-sig'))
        doc.cursor_set(0,character=0)
        doc.use_fake_user=True
    print('Current optical and runtime settings saved',flush=True)

def inspect(path):
    names={s.get('stage'):s for s in bpy.data.scenes}
    assert set(names)==set(NAMES)|{'cut'}
    s=names['cut'];assert s.frame_start==1 and s.frame_end==TOTAL and len(s.timeline_markers)==len(SHOTS)
    ordered=sorted((st for st in s.sequence_editor.strips if st.type=='SCENE'),key=lambda st:st.frame_final_start)
    assert len(ordered)==4 and all(a.frame_final_end==b.frame_final_start for a,b in zip(ordered,ordered[1:]))
    assert ordered[0].frame_final_start==1 and ordered[-1].frame_final_end==TOTAL+1
    assert all(not ob.library for ob in bpy.data.objects)
    lost=[p for p in bpy.utils.blend_paths(packed=False,absolute=True) if p and not p.endswith('/') and not Path(p).is_file()]
    if lost:print('EXTERNAL',lost[:7],flush=True)
    for im in bpy.data.images:
        if im.source=='FILE' and im.filepath and im.users:assert im.packed_file,im.filepath
    for v in bpy.data.volumes:
        assert v.packed_file,v.filepath
        assert v.grids.load() and v.grids[0].name=='density',v.name
    for a in bpy.data.sounds:assert a.packed_file
    sounds=[x for x in s.sequence_editor.strips if x.type=='SOUND']
    if sounds:assert len(sounds)==1 and sounds[0].frame_final_start==1 and sounds[0].frame_final_end==TOTAL+1
    assert sorted([int(o['floor']) for o in names['tower'].objects if o.get('floor')])==list(range(1,101))
    for i,shot in enumerate(SHOTS,1):
        scene=names[shot[2] if i>2 else 'entry']
        for f in span(i):
            scene.frame_set(f)
            assert scene.camera and scene.camera.get('shot')==(1 if i==2 else i),(f,scene.camera.name,scene.camera.get('shot'),i)
        assert (scene.render.resolution_x,scene.render.resolution_y,scene.render.resolution_percentage,scene.render.fps)==(3840,2160,100,24)
    print('INSPECTION COMPLETE',len(bpy.data.objects),'objects,',len(bpy.data.meshes),'meshes,',len(bpy.data.images),'textures,',len(bpy.data.sounds),'sound, 100 floors,',len(lost),'missing resources',flush=True)
    if lost:raise RuntimeError('Missing dependencies')
if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('--source',type=Path,nargs=4)
    p.add_argument('--destination',type=Path)
    p.add_argument('--audio',type=Path)
    p.add_argument('--inspect',action='store_true')
    p.add_argument('--update-calibration',action='store_true')
    opts=p.parse_args(sys.argv[sys.argv.index('--')+1:])
    if opts.update_calibration:
        assert opts.destination and opts.destination.resolve()!=Path(bpy.data.filepath).resolve()
        update_calibration()
        bpy.context.preferences.filepaths.save_version=0
        bpy.ops.wm.save_as_mainfile(filepath=str(opts.destination.resolve()),relative_remap=False,compress=True)
    elif opts.inspect:
        inspect(bpy.data.filepath)
        preset=bpy.data.texts['01 · 实机光线与材质.tres'].as_string()
        assert preset.strip()==(ROOT/'art/world/aincrad/film_look.tres').read_text(encoding='utf-8').strip()
        print('Runtime look matches project',flush=True)
    else:package(opts.destination,opts.source,opts.audio)
