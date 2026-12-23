#pragma once
#include "Proportion.h"
#include <limits>
namespace study {
// All queries hit the current character's own highest-detail head after
// proportion changes. Store the source triangle and its barycentric weights
// so the contact can be reconstructed on a deformed scalp without projecting.
struct Scalp {
    struct Hit {I tri=~0u;double u=0.,v=0.,distance=1.e6;V p{},normal{};};
    struct Root {I vertex;Hit anchor;double before;I ring;};
    struct Plane {V a,b,c,center;I tri;};
    struct Box {double low[3],high[3];int child[2]{-1,-1},first=0,end=0;};
    V center,eye;
    double millimeters;
    vector<Plane> planes;
    vector<Box> tree;
    vector<Root> roots;
    const Part& skull;
    V local(V p)const{return (p-eye)*millimeters;}
    V original(const Hit& a)const{
        auto face=skull.faces.at(a.tri);
        return skull.points[face.a].position*(1.-a.u-a.v)+skull.points[face.b].position*a.u+skull.points[face.c].position*a.v;
    }
    static double coord(V p,int i){return i==0?p.x:i==1?p.y:p.z;}
    explicit Scalp(const Paired& actor,double scale):center{0.,-68.,13.},eye(actor.center),millimeters(1000./scale),skull(actor.head){
        planes.reserve(skull.faces.size());
        for(I k=0;k<skull.faces.size();++k){
            auto f=skull.faces[k];if(f.material!=0)continue;
            V a=local(skull.points[f.a].position),b=local(skull.points[f.b].position),c=local(skull.points[f.c].position);
            planes.push_back({a,b,c,(a+b+c)/3.,k});
        }
        tree.reserve(planes.size()/3);
        build(0,int(planes.size()));
    }
    int build(int first,int end){
        Box box{};
        for(int j=0;j<3;++j){box.low[j]=1.e6;box.high[j]=-1.e6;}
        for(int i=first;i<end;++i){
            const auto& f=planes[i];
            for(V p:{f.a,f.b,f.c})for(int axis=0;axis<3;++axis){
                double x=coord(p,axis);
                box.low[axis]=std::min(box.low[axis],x);
                box.high[axis]=std::max(box.high[axis],x);
            }
        }
        int id=int(tree.size());tree.push_back(box);
        tree[id].first=first;tree[id].end=end;
        if(end-first<=10)return id;
        int k=0;for(int j=1;j<3;++j)if(box.high[j]-box.low[j]>box.high[k]-box.low[k])k=j;
        int mid=(first+end)/2;
        std::nth_element(planes.begin()+first,planes.begin()+mid,planes.begin()+end,[k](const Plane& a,const Plane& b){
            return coord(a.center,k)<coord(b.center,k);
        });
        int l=build(first,mid),r=build(mid,end);
        tree[id].child[0]=l;tree[id].child[1]=r;
        return id;
    }
    void intersect(int node,V ray,Hit& hit)const{
        auto& box=tree[node];double low=0.,high=hit.distance;
        for(int j=0;j<3;++j){
            double o=coord(center,j),d=coord(ray,j);
            if(std::abs(d)<1.e-12){if(o<box.low[j]||o>box.high[j])return;continue;}
            double a=(box.low[j]-o)/d,b=(box.high[j]-o)/d;
            low=std::max(low,std::min(a,b));high=std::min(high,std::max(a,b));
            if(low>high+1.e-8)return;
        }
        if(box.child[0]>=0){
            intersect(box.child[0],ray,hit);intersect(box.child[1],ray,hit);return;
        }
        for(int i=box.first;i<box.end;++i){
            const auto& f=planes[i];auto e=f.b-f.a,l=f.c-f.a;
            V p=cross(ray,l),t=center-f.a;double det=dot(e,p);
            if(std::abs(det)<1.e-10)continue;
            double u=dot(t,p)/det;
            if(u< -1.e-8||u>1.00000001)continue;
            auto q=cross(t,e);double v=dot(ray,q)/det;
            if(v< -1.e-8||u+v>1.00000001)continue;
            double distance=dot(l,q)/det;
            if(distance<1.||distance>=hit.distance)continue;
            auto n=unit(cross(e,l));if(dot(n,ray)<0)n=-n;
            hit={f.tri,u,v,distance,f.a+e*u+l*v,n};
        }
    }
    Hit project(V candidate)const{
        Hit hit;intersect(0,unit(candidate-center),hit);
        if(hit.tri==~0u)throw std::runtime_error("missing scalp triangle");
        return hit;
    }
    double report(const Geometry& g,const string& filename)const{
        double worst=0.,old=0.;
        std::ofstream csv(filename);
        csv<<"root_vertex,triangle,bary_0,bary_1,bary_2,old_radial_gap_mm,root_error_mm\n";
        csv.precision(14);
        for(const auto& r:roots){
            auto& a=r.anchor;
            auto v=g.points.at(r.vertex);
            double error=1000.*length(V{v.x,v.y,v.z}-original(a));
            worst=std::max(worst,error);old=std::max(old,r.before);
            csv<<r.vertex<<','<<a.tri<<','<<1.-a.u-a.v<<','<<a.u<<','<<a.v<<','<<r.before<<','<<error<<"\n";
        }
        ensure(bool(csv)&&!roots.empty()&&worst<.001,"unbound or invalid hair root");
        std::cout<<filename<<" "<<roots.size()<<" anchors, prior max radial distance "<<old<<" mm, max binding error "<<worst<<" mm\n";
        return worst;
    }
};
}
