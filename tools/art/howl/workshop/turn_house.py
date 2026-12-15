for group in list(groups.values())[upper_group_start:]:
    group.pivot.x*=-1
    group.vertices=[(-x,y,z) for x,y,z in group.vertices]
    start=0
    for i,ids in enumerate(group.tri):
        group.tri[i]=tuple(reversed(ids))
        end=start+len(ids)
        group.uv[start:end]=reversed(group.uv[start:end])
        start=end
for shape in shapes[upper_hit_start:]:
    for j in (0,4,5,6,9):shape[j]*=-1
