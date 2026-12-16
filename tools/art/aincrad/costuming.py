"""Fitted wardrobe, load and silhouette changes for background extras.
Garments are modelled on the pre-deformed costume and share its actual sequence of poses.
"""
from cinema import *

def fit(v,q,uv,k,i):
    v=v.copy()
    v[:,2]-=v[:,2].min()
    v*=1.746/v[:,2].max()
    alive=np.ones(len(v),bool)
    if k==4:
        # Remove the display base and join the boot soles to the wearable rest pose.
        keep=v[:,2]>.149
        q=q[keep[q].all(1)]
        v[:,2]=np.maximum(.0,v[:,2]-.151)
        v*=1.746/v[:,2].max()
    x,y,z=v.T
    if k==2:
        acc=(abs(x)>.307)|((y<-.115)&(z>.712)&(z<.867)&(np.abs(x)<.181))|((y>.076)&(x<-.096)&(z>1.394))
        alive&=~acc
    if k==3:alive&=(np.abs(x)<.323)&~((x>.216)&(z<.622))
    if k==6:
        # A basket bearer. Only the arm, wrist and hand are retained from the original prop.
        alive&=~((x>.331)&((z<.946)|(z>1.188)))
    q=q[alive[q].all(1)]
    index,ids=np.unique(q.ravel(),return_inverse=True)
    v=v[index].copy()
    uv=uv[index].copy()
    q=ids.reshape(-1,3).astype(np.int32)
    x,y,z=v.T
    if k in (4,5,6,7):
        # Shape balance measured on the real reference line-up. Soften overly broad shoulders.
        x*=([.73,.685,.812,.836][k-4])
        y*=.84
        if k==4:y-=.023
        if k==5:y-=.044
        if k==6:
            x[x<-.175]+=.051
            x[x>.16]-=.048
        if k==7:z*=1.072
    if k==1:
        # A different width of gathered skirt and elbow position for each dress.
        x*=.873+.091*math.cos(i*2.11)
        y+=.018*math.sin(i)*np.clip((z-.91)*1.27,0,1)
    if k in (0,1,2,3):
        hip=np.clip((z-.61)*2.3,0.,1.)
        x*=.915+.054*math.cos(i*.436)+.062*math.sin(i)*hip
        y*=.996+.141*math.sin(.615*i)
        x+=.033*math.cos(i)*np.maximum(.0,z-1.25)
        z*=1.+(.027*math.sin(3.+i*1.113))*np.clip(z-.297,0,1)
    v[:,2]-=v[:,2].min()
    return v,q,uv

def additions(v,faces,uv,k,i):
    """Tailor in the bind pose. Material slots on every lashing remain editable."""
    rng=random.Random(4013+i)
    b=Batch()
    dye=rng.choice(('#6a4340','#405757','#554532','#392f31','#805536','#324d60','#8a644a','#622d2a','#414336'))
    edging=rng.choice(('#92703c','#73553f','#a08b65','#473827'))
    highest=np.max(v[:,2])
    skull=v[(v[:,2]>highest-.161)&(np.abs(v[:,0])<.158)]
    crown=V((*np.median(skull[:,:2],axis=0),highest))
    if (k==0 and i%3!=1) or (k==1 and i in (4,17,29)):
        t=rng.uniform(-.1,.131);yaw=rng.uniform(-pi,pi)
        col=dye if i%2 else rng.choice(('#987443','#786746','#51432f'))
        m=Euler((t,.11*sin(i*3.),yaw)).to_matrix()
        w=rng.uniform(.159,.204) if i%3 else .184
        b.lathe(crown,[(-.117,w*.86),(-.112,w),(-.104,w),(-.084,.134),(-.046,.132),(.032,.104),
                       (.048,.087),(.043,.013)],'Wool',n=34,c=col,rot=m)
        b.lathe(crown,[(-.089,.134),(-.052,.132)],'Timber',n=31,c=.83,caps=False,rot=m)
        b.torus(crown+m@V((0.,0.,-.113)),w,.0043,'Wool',edging,n=36,rot=m)
        b.sphere(crown+m@V((.124,-.024,-.068)),(.012,.009,.015),'Brass',.713,n=7,h=4)
    if k in (0,1,2) and i%4 in (0,1,3):
        # The shoulder cloth opens at the chest. Its lower edge drapes back over the load.
        length=rng.uniform(.35,.91) if k!=1 else rng.uniform(.17,.307)
        pts=[];colors=[]
        for h in range(13):
            u=h/12.
            for j in range(36):
                a=j/35.
                t=(a-.5)*(4.91-.93*u)+pi*.5
                radial=clamp01(u*3.87)
                pleat=.021*cos(16*t+u*2.6)+.008*cos(31.*t-u*4)
                x=(.146+.142*radial+.077*u+pleat)*cos(t)
                run=.058*u*u if k!=1 else .016
                y=-.011+(.167+.082*radial+pleat)*sin(t)+run
                z=1.474-.123*radial-u*length*(.61+.43*sin(pi*a))+.013*cos(28*a)
                pts.append((x,y,z))
                colors.append(edging if h in (1,11) or j in (1,34) else dye)
        b.grid(pts,36,'Wool',colors=colors,reverse=True)
        b.tube([V((-.136,-.142,1.431)),V((.008,-.185,1.369)),V((.144,-.141,1.427))],.0073,'Brass',.6)
        b.sphere((.074,-.16,1.386),(.023,.009,.024),'Gilt',.713,n=10,h=6)
    if k in (0,1,2,6) and i%4 in (1,2):
        # Pack and roll. The shoulder straps run behind the collar and back to the outer seam.
        style=rng.randrange(2)
        z=1.071 if k!=6 else 1.024
        y=.19 if k!=6 else .218
        b.box((0,y,z),(.329,.165,.411),'Timber',.73,rot=(.065,.0,.014))
        b.box((0,y+.096,z+.103),(.327,.036,.186),'Timber',.53,rot=(.12,.0,.012))
        for side in (-1,1):
            b.tube([(side*.129,y+.103,z-.217),(side*.139,y+.136,z+.211),(side*.16,y-.046,z+.331),
                    (side*.164,-.012,z+.357),(side*.164,-.181,z+.233),(side*.247,-.116,z-.136),
                    (side*.184,y-.047,z-.217)],.013,'Timber',.49,n=7)
            b.box((side*.131,y+.149,z+.061),(.041,.012,.041),'Brass',.711)
        if style:
            p=V((0,y+.058,z+.269))
            b.rod(p-X*.26,p+X*.26,.078,'Wool',edging,n=17)
            for sign in (-1,1):
                b.torus(p+X*.141*sign,.079,.011,'Timber',.87,n=19,rot=(.0,pi/2.,.0))
    if k==6:
        # A loose loop of rope and folded sack hang from the existing hand.
        hand=V((.286,-.085,1.021))
        b.tube([hand+V((.036,.03,.0)),hand+V((.114,.04,-.117)),hand+V((.046,.13,-.216)),
                hand+V((.0,.014,-.237)),hand+V((-.018,-.04,-.052)),hand],.016,'Timber',n=6)
        b.sphere(hand+V((.072,.061,-.31)),(.147,.133,.21),'Wool','#a69161',n=18,h=11)
    if not b.f:return v,faces,uv,None
    offset=0
    m=len(faces)
    q=[];t=[];colors=[];indices=[]
    for j,index in enumerate(b.f):
        for n in range(1,len(index)-1):
            q.append([index[0]+len(v),index[n]+len(v),index[n+1]+len(v)])
            t.extend(b.uv[offset+s] for s in (0,n,n+1))
            colors.extend(b.rgb[offset+s] for s in (0,n,n+1))
            indices.append(1+b.mi[j])
        offset+=len(index)
    v=np.vstack((v,np.asarray(b.v,dtype='f')))
    faces=np.vstack((faces,np.asarray(q,dtype=np.int32)))
    uv=np.vstack((uv,np.zeros((len(b.v),2),'f')))
    return v,faces,uv,(m,list(b.slots),indices,t,colors)
def clamp01(x):return min(1.,max(.0,x))
def stitch(mesh,parts):
    if parts is None:return
    start,mats,ids,t,colors=parts
    for name in mats:mesh.materials.append(bpy.data.materials[name])
    mi=np.zeros(len(mesh.polygons),np.int32);mi[start:]=ids
    mesh.polygons.foreach_set('material_index',mi)
    color=np.ones((len(mesh.loops),4),'f')
    color[3*start:]=np.asarray(colors,'f')
    mesh.color_attributes.new('Tint','BYTE_COLOR','CORNER').data.foreach_set('color',color.ravel())
    uv=np.empty((len(mesh.loops),2),'f')
    mesh.uv_layers.active.data.foreach_get('uv',uv.ravel())
    uv[3*start:]=np.asarray(t,'f')
    mesh.uv_layers.active.data.foreach_set('uv',uv.ravel())
    mesh.update()
