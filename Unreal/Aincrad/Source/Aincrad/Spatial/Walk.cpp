#include "Space.h"
namespace ain {
namespace {
constexpr double maxStep=.205;
double ease(double u){
    u=std::clamp(u,0.,1.);
    return u*u*u*(10.+u*(-15.+6.*u));
}
const Tri& face(const World& w,FaceRef r){return w.parts[r.part].tris[r.index];}
int partition(World& w,int first,int end){
    int me=int(w.tree.size());
    Cell cell{{1e30,1e30,1e30},{-1e30,-1e30,-1e30},-1,-1,first,end-first};
    w.tree.emplace_back();
    for(int i=first;i<end;++i){
        const Tri& t=face(w,w.faces[i]);
        for(V v:{t.a,t.b,t.c}){
            cell.lo={std::min(cell.lo.x,v.x),std::min(cell.lo.y,v.y),std::min(cell.lo.z,v.z)};
            cell.hi={std::max(cell.hi.x,v.x),std::max(cell.hi.y,v.y),std::max(cell.hi.z,v.z)};
        }
    }
    if(end-first>10){
        V d=cell.hi-cell.lo;
        int axis=d.z>std::max(d.x,d.y)?2:(d.y>d.x?1:0);
        auto key=[&](FaceRef ref){
            const Tri& t=face(w,ref);
            V a=t.a+t.b+t.c;
            return axis==2?a.z:(axis==1?a.y:a.x);
        };
        int mid=(first+end)/2;
        std::nth_element(w.faces.begin()+first,w.faces.begin()+mid,w.faces.begin()+end,
                         [&](FaceRef x,FaceRef y){ return key(x)<key(y); });
        cell.left=partition(w,first,mid);
        cell.right=partition(w,mid,end);
    }
    w.tree[me]=cell;
    return me;
}
// Vertical ray against upward-facing triangles. At shared stair edges the
// higher tread wins, independently of winding order in the spatial index.
struct Ground {
    V point;
    double highest=-1e30;
    void visit(const World& w,int i){
        const Cell& cell=w.tree[i];
        if(point.x<cell.lo.x-1e-8 || point.x>cell.hi.x+1e-8 ||
           point.y<cell.lo.y-1e-8 || point.y>cell.hi.y+1e-8 ||
           point.z+maxStep<cell.lo.z || point.z-maxStep>cell.hi.z ||
           highest>=cell.hi.z) return;
        if(cell.left>=0){visit(w,cell.left);visit(w,cell.right);return;}
        for(int j=cell.first;j<cell.first+cell.count;++j){
            const auto& t=face(w,w.faces[j]);
            V a=t.a-point,b=t.b-point,c=t.c-point;
            V n=cross(b-a,c-a);
            if(n.z<=0 || n.z<.96*length(n)) continue;
            if(std::min({cross(a,b).z,cross(b,c).z,cross(c,a).z}) < -1e-8) continue;
            double dz=dot(a,n)/n.z;
            if(std::abs(dz)<=maxStep) highest=std::max(highest,point.z+dz);
        }
    }
};
struct Probe {
    V foot;

    // Intersect the actual face with a standing cylinder. Truncate at the
    // soles and crown first so the upper half of an arch stays traversable.
    bool clear(const Tri& t,V pos){
        const V a=t.a-pos,b=t.b-pos,c=t.c-pos;
        constexpr double r=bodyRadius;
        if(std::min({a.x,b.x,c.x})>r || std::max({a.x,b.x,c.x})<-r ||
           std::min({a.y,b.y,c.y})>r || std::max({a.y,b.y,c.y})<-r ||
           std::min({a.z,b.z,c.z})>bodyHeight || std::max({a.z,b.z,c.z})<-.012) return true;
        V n=cross(b-a,c-a);
        auto covers=[&](){
            double p=cross(a,b).z,q=cross(b,c).z,k=cross(c,a).z;
            return std::min({p,q,k})>=-1.e-8 || std::max({p,q,k})<=1.e-8;
        };
        if(std::abs(n.z)>1.e-12 && covers()){
            double h=dot(a,n)/n.z;

            if(h>maxStep && h<bodyHeight) return false;
        }
        // The feet articulate over an adjacent riser. Only the centre
        // can bear weight; the shins above one step still hit every wall.
        constexpr double sole=maxStep;
        if(std::max({a.z,b.z,c.z})<=sole) return true;
        V list[8]={a,b,c},tmp[8];
        auto clip=[](V* src,int num,V* dst,double z,bool lower) {
            int count=0;
            for(int i=0;i<num;++i){
                V u=src[i],v=src[(i+1)%num];
                bool l=lower?u.z>=z:u.z<=z, m=lower?v.z>=z:v.z<=z;
                if(l) dst[count++]=u;
                if(l!=m) dst[count++]=u+(v-u)*((z-u.z)/(v.z-u.z));
            }
            return count;
        };
        int count=clip(list,3,tmp,sole,true);
        count=clip(tmp,count,list,bodyHeight,false);
        for(int i=0;i<count;++i){
            V u=list[i],d=list[(i+1)%count]-u;
            u.z=0; d.z=0;
            V p=u+d*std::clamp(-dot(u,d)/std::max(1e-20,dot(d,d)),0.,1.);
            if(dot(p,p)<r*r-1e-10) return false;
        }
        return true;
    }
    bool visit(const World& w,int i){
        const Cell& n=w.tree[i];
        if(foot.x+bodyRadius<n.lo.x || foot.x-bodyRadius>n.hi.x ||
           foot.y+bodyRadius<n.lo.y || foot.y-bodyRadius>n.hi.y ||
           foot.z+bodyHeight<n.lo.z || foot.z-.012>n.hi.z) return true;
        if(n.left>=0) return visit(w,n.left)&&visit(w,n.right);
        for(int j=n.first;j<n.first+n.count;++j)
            if(!clear(face(w,w.faces[j]),foot)) return false;
        return true;
    }
};
bool resolve(const World& w,V& position){
    if(w.tree.empty()) return false;
    Ground ray{position};
    ray.visit(w,0);
    if(ray.highest < -1e20) return false;
    position.z=ray.highest;
    return Probe{position}.visit(w,0);
}
}
void indexSpace(World& w){
    w.faces.clear(); w.tree.clear();
    for(int j=0;j<int(w.parts.size());++j){
        const auto& part=w.parts[j];
        // 车辙条带、岔路与路肩贴面、星落溪流水面、草丛与 F01.Biome* 生态装饰群落仅用于渲染展示，不得进入碰撞树，
        // 否则会阻挡玩家沿路/过河行走并导致流式 Solid 碰撞页剧烈膨胀；L2 青石拱桥 F01.StoneBridge 保留在碰撞树中供通行。
        if(part.name=="F01.Wainway"||part.name=="F01.RoadVerge"||part.name=="F01.River"||part.name=="F01.FrontierGrass"||part.name.find("F01.Biome")==0)continue;
        for(int i=0;i<int(part.tris.size());++i){
            const Tri& t=part.tris[i];
            if(std::min({t.a.z,t.b.z,t.c.z})<=w.floors[1].z+bodyHeight &&
               std::max({t.a.z,t.b.z,t.c.z})>=-.02) w.faces.push_back({j,i});
        }
    }
    partition(w,0,int(w.faces.size()));
}
bool canStand(const World& w,const Player&,V foot){
    return resolve(w,foot);
}
Player spawn(){return {{.12,-4847.61,0},.012,.046,1.65};}
double skyMix(const Player& p){return ease((p.eyeZ-eyeHeight-75)/33.6);}
void step(const World& w,Player& p,Input input,double dt){
    if(!std::isfinite(dt) || dt<=0) return;
    const double s=std::sin(p.yaw),c=std::cos(p.yaw);
    V velocity{input.forward*s+input.right*c,input.forward*c-input.right*s,0};
    velocity=velocity*(3.4/std::max(1.,length(velocity)));
    // Limit swept gaps to 38 mm, including during a delayed frame.
    while(dt>1.e-10){
        double tick=std::min(dt,1./90.);
        dt-=tick;
        V d=velocity*tick,previous=p.foot;
        auto advance=[&](V delta){
            V candidate=p.foot+delta;
            if(!resolve(w,candidate)) return false;
            p.foot=candidate;
            return true;
        };
        if(dot(d,d)>1e-18 && !advance(d)){
            if(std::abs(d.x)>1e-9) advance({d.x,0,0});
            if(std::abs(d.y)>1e-9) advance({0,d.y,0});
        }
        // Smooth the view separately from the load-bearing foot. Average a
        // tread's worth of actual floor under the stride, in either direction.
        double target=p.foot.z+eyeHeight;
        V stride=p.foot-previous;
        stride.z=0;
        if(dot(stride,stride)>1e-16 && (p.foot.z>.001 || std::abs(p.eyeZ-target)>.001)){
            V spacing=unit(stride)*(.335/10.);
            for(int i=-9;i<=9;i+=2){
                Ground sample{p.foot+spacing*(i*.5)};
                sample.visit(w,0);
                if(sample.highest>-1e20) target+=(sample.highest-p.foot.z)*.1;
            }
        }
        double centre=p.foot.z+eyeHeight;
        p.eyeZ+= (target-p.eyeZ)*(-std::expm1(-tick/.037));
        p.eyeZ=std::clamp(p.eyeZ,centre-.184,centre+.184);
        if(std::abs(p.eyeZ-centre)<1.e-7) p.eyeZ=centre;
    }
}
} // namespace ain
