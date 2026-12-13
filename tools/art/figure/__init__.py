"""Two fabrication routes share measurements and the avatar motion contract."""
from .surface import Figure,smooth
from . import anatomy,locks,tailor

def make(direct=False):
    figure=Figure(direct)
    anatomy.skeleton(figure)
    anatomy.skull(figure)
    anatomy.gloves(figure)
    locks.style(figure)
    tailor.upper(figure)
    tailor.lower(figure)
    tailor.mantle(figure)
    # The collar is mounted on the upper chest. Shorten the exposed neck
    # while preserving inter-pupil distance in the skinned face.
    for part in (figure['Face'],figure['Locks'],figure['Flyaways']):
        part.p=[(x*1.014,y,1.624+(z-1.65)*1.021) for x,y,z in part.p]
    assert len(figure.joints)==53
    for part in figure.parts.values():
        if part.name in ("FieldCoat","Plate"):
            # The outer yoke rides the clavicle. Cup the neck separately so
            # that a high reach does not pull a rigid collar through the jaw.
            for i,((x,y,z),weights) in enumerate(zip(part.p,part.bones)):
                if "UpperChest" not in weights:continue
                influence=smooth(.075,.185,abs(x))*smooth(1.274,1.407,z)*(1.-smooth(1.435,1.528,z))
                if influence<.0001:continue
                target=("Left" if x>0 else "Right")+"Shoulder"
                # Transfer only the chest's contribution, never the share
                # carried by the moving humerus at the far end of this ring.
                part.bones[i]=weights.copy()
                part.bones[i][target]=weights["UpperChest"]*influence
                part.bones[i]["UpperChest"]*=1.-influence
        # Remove the excised centre of each armhole from the control mesh.
        if part.name=="FieldCoat":
            live=sorted(set(k for f in part.polys for k in f))
            lookup={key:i for i,key in enumerate(live)}
            for name in ("p","uv","labels","bones"):
                data=getattr(part,name)
                setattr(part,name,[data[k] for k in live])
            part.polys=[tuple(lookup[k] for k in f) for f in part.polys]
        part.validate()
        assert all(k in figure.joints for item in part.bones for k in item)
    return figure
