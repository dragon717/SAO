# A rigid quarter turn keeps the moon door left and the bath right when
# coming around the head of the stairs. All joints and hits use this basis.
attic=ry(-pi/2)
shift=V((-1.55,0,0))
for chunk in list(groups.values())[upper_group_start:]:
    chunk.pivot=attic@chunk.pivot+shift
    chunk.vertices=[tuple(attic@V(p)) for p in chunk.vertices]
for shape in shapes[upper_hit_start:]:
    shape[:3]=list(attic@V(shape[:3])+shift)
    for s0 in [3,6,9]:shape[s0:s0+3]=list(attic@V(shape[s0:s0+3]))
for key in list(sockets):sockets[key]=list(shift+attic@V(sockets[key]))
