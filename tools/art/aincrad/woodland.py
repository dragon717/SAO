"""Forest beyond the photographed clearings. Share the point cloud with Godot.
An instancer is a regular editable Blender mesh; the windward slopes can be thinned
or replanted point by point. The six crown symbols are modelled in three dimensions.
"""
from cinema import *
from surfaces import plain
import hinterland

def symbol(parent,species,lod):
    rng=random.Random(2105+species)
    b=Batch()
    bark='Stands · bark';foliage='Stands · canopy'
    b.rod((.0,.0,-.014),(.014,-.014,.77),.021,bark,.893,n=5 if lod==0 else 4,tip=.008)
    n=9 if lod==0 else 5
    rounds=[(.19,.173),(.33,.204),(.48,.196),(.57,.149),(.692,.116),(.821,.068)] if species==2 else []
    if species!=2:
        crowns=10 if lod==0 else 5
        for j in range(crowns):
            turn=j*2.3999632
            shift=rng.uniform(.0,.169)
            z=rng.uniform(.431,.817) if j>0 else .766
            r=rng.uniform(.116,.231) if j else .233
            center=polar(turn,shift)+UP*z
            if lod==0 and j%3==1:
                b.rod(UP*(z*.651),center,.011,bark,.614,n=4,tip=.006)
            leaf_color=rng.choice(('#42613a','#728144','#546932','#646c33') if species==0 else ('#9a9134','#657637','#75884e','#88924c'))
            b.sphere(center,(r*.941,r*.863,r*(1.227 if species==1 else .97)),foliage,leaf_color,n=7 if lod==0 else 4,h=4 if lod==0 else 2,
                     rot=(.16*sin(j),.1*cos(1.71*j),turn))
    else:
        for j,(z,r) in enumerate(rounds):
            if lod and j in (1,3):continue
            h=.241 if j!=5 else .18
            hue=rng.choice(('#3c5237','#48613d','#48613d','#527649'))
            center=V((.041*z,-.017*z,z))
            ring=[];mid=[]
            for i in range(n):
                t=tau*i/n+j*1.79
                v=polar(t,r*rng.uniform(.61,1.124))
                ring.append(center+v-UP*rng.uniform(.007,.077))
                mid.append(center+v*.641+UP*h*.394)
            b.poly(ring[::-1],foliage,mul(hue,.416))
            for i in range(n):
                k=(i+1)%n
                if lod==0:
                    b.poly((ring[i],ring[k],mid[k],mid[i]),foliage,mul(hue,.839))
                    b.poly((mid[i],mid[k],center+UP*h),foliage,hue)
                else:b.poly((ring[i],ring[k],center+UP*h),foliage,hue)
    obj=b.put('Canopy glyph · %d · %d'%(species,lod),parent,game='wood_%d_%d'%(species,lod))
    obj.hide_render=True;obj.hide_set(True)
    obj.data['role']='woodland'
    return obj

def instancer(col,prototype,positions,angles,scales,k):
    mesh=bpy.data.meshes.new('Roots · %d'%k)
    mesh.vertices.add(len(positions))
    mesh.vertices.foreach_set('co',np.ascontiguousarray(positions,dtype='f').ravel())
    for name,values in [('Bearing',angles),('Girth and height',scales)]:
        attr=mesh.attributes.new(name,'FLOAT_VECTOR','POINT')
        attr.data.foreach_set('vector',np.ascontiguousarray(values,dtype='f').ravel())
    mesh.update()
    obs=link('Census %d · %s'%(k,['Sessile oak','Alder','Scots pine'][k]),mesh,col)
    obs['woodlot_species']=k;obs['count']=len(positions)
    tree=bpy.data.node_groups.new('Forest · plot %d'%k,'GeometryNodeTree')
    tree.interface.new_socket(name='Geometry',in_out='INPUT',socket_type='NodeSocketGeometry')
    tree.interface.new_socket(name='Geometry',in_out='OUTPUT',socket_type='NodeSocketGeometry')
    def make(kind,x,y):
        node=tree.nodes.new(kind);node.location=(x,y);return node
    inp=make('NodeGroupInput',-731,361)
    out=make('NodeGroupOutput',335,317)
    template=make('GeometryNodeObjectInfo',-685,131)
    template.inputs['Object'].default_value=prototype
    cloud=make('GeometryNodeInstanceOnPoints',-51,368)
    tree.links.new(inp.outputs['Geometry'],cloud.inputs['Points'])
    tree.links.new(template.outputs['Geometry'],cloud.inputs['Instance'])
    for label,socket,y in [('Girth and height','Scale',-373),('Bearing','Rotation',-111)]:
        attr=make('GeometryNodeInputNamedAttribute',-424,y);attr.data_type='FLOAT_VECTOR'
        attr.inputs['Name'].default_value=label
        tree.links.new(attr.outputs['Attribute'],cloud.inputs[socket])
    tree.links.new(cloud.outputs['Instances'],out.inputs['Geometry'])
    obs.modifiers.new('Stand · linked crowns','NODES').node_group=tree
    return obs

def create(col):
    plain('Stands · canopy','#e7f7d2',.894,texture='#897c5a',scale=9.4,bump=.37)
    plain('Stands · bark','#483226',.891,texture='#5f5642',scale=16.,bump=.49)
    path=WORK/'game/woodlots.f32'
    if not path.exists():hinterland.save(path)
    records=np.fromfile(path,'<f4').reshape(-1,8)
    import fields as g
    assert np.max(np.abs(g.sample(records[:,0],334.-records[:,2])-records[:,1]-.073))<.005
    prototypes=collection('03  林木模型 · 近远两级',col)
    for k in range(3):
        per=records[records[:,5]==k]
        shape,far=[symbol(prototypes,k,level) for level in (0,1)]
        xyz=np.stack((per[:,0],334.-per[:,2],per[:,1]),1)
        width=per[:,3]*per[:,6]
        angles=np.stack((.056*np.sin(per[:,2]),.054*np.cos(per[:,0]),per[:,4]),1)
        scales=np.stack((width,width,per[:,3]),1)
        instancer(col,far,xyz,angles,scales,k)
    print('TREE CENSUS',len(records),'stands, three point clouds',flush=True)

