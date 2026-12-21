import unreal as u,json,traceback
from pathlib import Path
base='/MetaHumanCharacter/Optional/Animation/'
r=u.AssetRegistryHelpers.get_asset_registry();r.wait_for_completion();r.scan_paths_synchronous([base],force_rescan=True)
root=Path(__file__).parent
a=u.AnimPoseExtensions
opts=u.AnimPoseEvaluationOptions()
space=u.AnimPoseSpaces.WORLD
def trans(t):
    q,v=t.rotation,t.translation
    return [round(k,6) for k in (q.x,q.y,q.z,q.w,v.x,v.y,v.z)]
def sample(key,path):
    seq=u.load_asset(base+path)
    length=seq.get_play_length()
    n=round(length*30)
    result=dict(path=base+path,duration=length,frames=[])
    for i in range(n+1):
        p=a.get_anim_pose_at_time(seq,length*i/n,opts)
        if key.startswith('face'):
            if not i:names=[str(x) for x in a.get_curve_names(p) if str(x).lower().startswith('ctrl_expressions_')]
            row=[round(a.get_curve_weight(p,x),5) for x in names]
        else:
            if not i:
                names=[str(x) for x in a.get_bone_names(p) if str(x).lower().split('_')[0] in 'root pelvis spine neck head clavicle upperarm lowerarm hand thigh calf foot ball'.split() and len(str(x).split('_'))<=2]
                result['ref']=[trans(a.get_ref_bone_pose(p,x,space)) for x in names]
            row=[trans(a.get_bone_pose(p,x,space)) for x in names]
        result['frames'].append(row)
    result['names']=names
    u.log('SAMPLE '+str((key,length,n,len(names),names[:6])))
    (root/(key+'.json')).write_text(json.dumps(result,separators=(',',':')))
loop='TemplateAnimations/Technical_Loops/Idle/mhc_mh001_fmn_'
for k,path in [('face_idle',loop+'f_idle'),('face_happy','TemplateAnimations/Expression_Loops/HappyB/ue_mh002_fmn_f_facialloop_happy_m_s001'),('idle',loop+'b_idle'),('walk','UEFNAnimPreset/Locomotion/AS_MH_Neutral_Walk_Loop_F'),('run','UEFNAnimPreset/Locomotion/AS_MH_Neutral_Run_Loop_F')]:
    try:sample(k,path)
    except Exception:u.log('SAMPLE '+traceback.format_exc())
