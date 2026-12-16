"""Avoid a degenerate transparent Fresnel surface when the camera crosses the coating."""
import bpy,os,sys
from pathlib import Path
def guard(scene):
    shell=[o for o in scene.objects if o.name.startswith(('AR coat · Fresnel','Cleaning traces'))]
    assert len(shell)==2
    for o in shell:
        for frame,value in ((1.,False),(106.,False),(106.52,True),(180.,True)):
            o.hide_render=value
            o.keyframe_insert(data_path='hide_render',frame=frame,group='Inside entrance pupil')
    return shell
if __name__=='__main__':
    initial=bpy.context.window.scene
    s=next(t for t in bpy.data.scenes if t.get('stage')=='entry')
    bpy.context.window.scene=s
    shell=guard(s)
    for n in [55,106,107,108,143]:
        s.frame_set(n)
        print('PUPIL',n,[o.hide_render for o in shell],flush=True)
        assert all(o.hide_render==(n>=107) for o in shell)
    s.frame_set(55)
    bpy.context.window.scene=initial
    r=Path(os.environ['R'])
    bpy.context.preferences.filepaths.save_version=0
    bpy.ops.wm.save_as_mainfile(filepath=str(r/'assemblies/cutLens.blend'),relative_remap=False,compress=True)
    bpy.context.window.scene=s
    s.render.resolution_x=3840;s.render.resolution_y=2160;s.render.resolution_percentage=100
    s.render.image_settings.file_format='JPEG';s.render.image_settings.quality=99
    s.frame_set(107)
    s.render.filepath=str(r/'reprint-entry/0107.jpg')
    bpy.ops.render.render(write_still=True,scene=s.name)

