"""Match the actual centre of each exposure in the feature to a Godot perspective camera.
Coordinates and FoV derive from the camera basis used by the renderer. No art is baked here.
"""
import argparse,json,math,os
from pathlib import Path
import numpy as np

ROOT=Path(__file__).resolve().parents[3]
R=Path(os.environ.get("AINCRAD_WORK",ROOT/'build/sky100'))
OUT=ROOT/'制作/场景/艾恩葛朗特/制作记录/表面与日照'
CAMERAS={3:('plaza4',[193,245,308,379]),4:('hall4',[440,496]),5:('shop9',[564,631,667]),
         6:('walk4',[691,776,815]),7:('town4',[891,992]),8:('grass4',[1024,1084,1152]),
         9:('forest4',[1177,1254]),10:('shoreN',[1354,1380,1462]),11:('maze4',[1477,1563,1608]),
         12:('sun4',[1631,1719]),13:('sun4',[1856,1951]),14:('sun4',[2057,2155])}

def godot(p):
    return np.asarray([p[0],p[2],-p[1]],float)
def clean(v):return np.asarray(v,float).round(8).tolist()
def translate(shot,frame,lens):
    value=np.array(lens,dtype='d')
    eye,right,up,forward=[godot(p) for p in value]
    scale=100 if shot>=12 else 1
    anchor=[0,23,3300] if shot>=12 else [0,0,334]
    position=eye+np.array(anchor)
    matrix=np.column_stack((right,up,-forward))
    if abs(float(np.linalg.det(matrix))-1.)>1.e-4:raise ValueError((frame,matrix))
    h,f,r,e=value[:,3]
    return {'shot':shot,'frame':frame,'timeline_s':round((frame-1)/24,8),
        'world_s':round((frame-1621)/24 if shot>=12 else frame/24,8),'model_m_per_unit':scale,
        'blender_world':clean(value[:,:3]),'game_position':clean(position),'game_right':clean(right),
        'game_up':clean(up),'game_back':clean(-forward),
        'hfov_deg':round(math.degrees(2*math.atan(h)),7),
        'vfov_deg':round(math.degrees(2*math.atan(h*9./16.)),7),
        'focus_units':round(f,7),'aperture_radius_authored':round(r,9),'exposure_scene_ev':round(e,5)}
def export(sources,save,complete=None):
    results=[];allframes=[];sky={}
    for shot,(label,frames) in sources.items():
        directory=R/'optical'/label
        if shot>=12:
            if not sky:sky=json.loads((directory/'lenses.json').read_text(encoding='utf-8'))
            a,b={12:(1621,1764),13:(1765,1968),14:(1969,2160)}[shot]
            data=[translate(shot,j,sky[str(j)][1]) for j in range(a,b+1)]
        else:
            m=json.loads((directory/'scene.json').read_text(encoding='utf-8'))
            lenses=np.load(directory/'animation.npz')['lens'][1:-1]
            assert m['shot']==shot and len(lenses)==m['end']+1-m['start']
            data=[translate(shot,m['start']+idx,k) for idx,k in enumerate(lenses)]
        results.extend(t for t in data if t['frame'] in frames)
        allframes.extend(data)
    assert [i['frame'] for i in allframes]==list(range(181,2161))
    assert len(results)==sum(len(f) for label,f in sources.values())
    for path,subset in ((save,results),(complete,allframes)):
        if not path:continue
        path.parent.mkdir(parents=True,exist_ok=True)
        path.write_text(json.dumps(subset,ensure_ascii=False,indent=2 if len(subset)<100 else None),encoding='utf-8')
        print(path,len(subset),'cameras')
if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('--out',type=Path,default=Path(__file__).with_name('views.json'))
    parser.add_argument('--full',type=Path)
    options=parser.parse_args()
    export(CAMERAS,options.out,options.full)

