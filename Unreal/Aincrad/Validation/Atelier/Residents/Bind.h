#pragma once
#include "Proportion.h"
namespace study {
namespace binding {
struct Rotation {
    V v{}; double w=1;
    Rotation operator*(Rotation b)const{return {v*b.w+b.v*w+cross(v,b.v),w*b.w-dot(v,b.v)};}
    Rotation operator*(double s)const{return {v*s,w*s};}
    Rotation operator+(Rotation b)const{return {v+b.v,w+b.w};}
    double inner(Rotation b)const{return w*b.w+dot(v,b.v);}
    Rotation normalized()const{return *this*(1/std::sqrt(inner(*this)));}
    Rotation inverse()const{return {-v,w};}
    V apply(V p)const{return p+2*cross(v,cross(v,p)+p*w);}
};
inline Rotation orientation(const Node& n){
    auto a=n.orientation;
    return Rotation{{a[0],a[1],a[2]},a[3]}.normalized();
}
struct Rigid {
    Rotation q;V t;
    V apply(V p)const{return q.apply(p)+t;}
};
inline Rigid inverseBind(const Node& n){
    auto q=orientation(n).inverse();
    return {q,q.apply(-n.position)};
}
inline Rotation arc(V a,V b){
    a=unit(a);b=unit(b);
    return Rotation{cross(a,b),1+dot(a,b)}.normalized();
}
inline vector<std::pair<I,I>> pairs(const Paired& actor){
    std::multimap<double,I> x;
    for(I i=0;i<actor.body.points.size();++i)x.emplace(actor.body.points[i].position.x,i);
    vector<std::pair<I,I>> out;
    constexpr double eps=.00001;
    for(I j=0;j<actor.head.points.size();++j){
        V p=actor.head.points[j].position;
        for(auto it=x.lower_bound(p.x-eps);it!=x.end()&&it->first<p.x+eps;++it)
            if(length(actor.body.points[it->second].position-p)<eps)out.emplace_back(it->second,j);
    }
    return out;
}
inline void compress(Vertex& p){
    auto& a=p.weights;
    std::stable_sort(a.begin(),a.end(),[](auto x,auto y){return x.weight>y.weight;});
    if(a.size()>4)a.resize(4);
    double sum=0;
    for(auto b:a)sum+=b.weight;
    ensure(sum>0,"unbound vertex");
    for(auto& b:a)b.weight/=sum;
}
inline void spread(Part& body,Part& head){
    auto source=body.skeleton;
    vector<Rigid> delta(source.size());
    std::map<int,Rotation> turns;
    for(string side:{"_l","_r"}){
        auto at=[&](string n){return body.pivot(n+side);};
        auto set=[&](string n,Rotation r){turns[body.ids.at(n+side)]=r;};
        double sign=at("hand").x>0?1.:-1.;
        V axis{sign,0,0};
        set("upperarm",arc(at("lowerarm")-at("upperarm"),axis));
        auto fore=arc(at("hand")-at("lowerarm"),axis);
        auto palm=arc(at("middle_01")-at("hand"),axis);
        V across=palm.apply(at("index_01")-at("pinky_01"));
        auto roll=arc({0,across.y,across.z},{0,1,0});
        palm=roll*palm;
        set("hand",palm);
        // Distribute pronation along the radius, keeping the elbow fixed.
        V lateral=fore.apply(palm.inverse().apply({0,1,0}));
        double angle=-std::atan2(lateral.z,lateral.y);
        auto twist=[&](double f){return Rotation{{std::sin(f*angle/2),0,0},std::cos(f*angle/2)}*fore;};
        set("lowerarm",fore);
        set("lowerarm_twist_02",twist(.33));
        set("lowerarm_twist_01",twist(.67));
        int k=0;
        for(string finger:{"index","middle","ring","pinky","thumb"}){
            const double fan[]={.17,0,-.13,-.29,.85};
            for(int j=1;j<=2;++j){
                string joint=finger+"_0"+std::to_string(j);
                V d=at(finger+"_0"+std::to_string(j+1))-at(joint);
                V target{sign,fan[k],k==4?-.25:-.025*j};
                set(joint,arc(palm.apply(d),target)*palm);
            }
            ++k;
        }
    }
    for(size_t i=0;i<source.size();++i){
        auto& b=body.skeleton[i];int parent=b.parent;
        if(parent<0)continue;
        auto inherited=delta.at(parent);
        b.position=inherited.apply(source[i].position);
        auto q=turns.count(i)?turns.at(i):inherited.q;
        delta[i]={q,b.position-q.apply(source[i].position)};
        auto r=(q*orientation(source[i])).normalized();
        b.orientation={float(r.v.x),float(r.v.y),float(r.v.z),float(r.w)};
    }
    // Use all original influences for the rest-shape conversion.
    for(auto* section:{&body,&head})for(auto& p:section->points){
        Rotation real{{},0},dual{{},0};
        for(auto b:p.weights){
            const auto it=body.ids.find(section->skeleton[b.joint].name);
            auto d=it==body.ids.end()?Rigid{}:delta.at(it->second);
            auto q=d.q*(real.inner(d.q)<0?-b.weight:b.weight);
            real=real+q;
            dual=dual+(Rotation{d.t,0}*q)*.5;
        }
        p.position=real.normalized().apply(p.position)+(dual*real.inverse()).v*(2/real.inner(real));
    }
}
}
inline void bindNeutral(Paired& actor){
    auto seam=binding::pairs(actor);
    ensure(seam.size()==92,"unexpected seam count");
    auto& h=actor.head;auto& b=actor.body;
    binding::spread(b,h);
    for(auto& n:h.skeleton)if(b.ids.count(n.name)){
        auto& other=b.skeleton[b.ids.at(n.name)];
        n.position=other.position;n.orientation=other.orientation;
    }
    for(auto* part:{&h,&b})for(auto& p:part->points)binding::compress(p);
    for(auto [i,j]:seam){
        auto& a=b.points[i];auto& c=h.points[j];
        c.position=a.position;c.weights=a.weights;
        for(auto& w:c.weights)w.joint=h.ids.at(b.skeleton[w.joint].name);
    }
    h.normals();b.normals();
    for(auto [i,j]:seam){
        auto& a=b.points[i];auto& c=h.points[j];
        c.normal=a.normal=unit(a.normal+c.normal);
    }
}
}
