#pragma once
#include "Pattern.h"
// Ported from scripts/gameplay/cloth/cloth_neural.gd and cloth_update.gd.
// Shanghai Tan / field-coat distillation of NeDO, Apache-2.0. Modifications:
// C++ doubles, contiguous state, seams omitted from learned features, explicit
// energy acceptance test. See art/licenses/NeDO-LICENSE.txt in the repository.
namespace ain::wear {
inline V bounded(V d,double radius){
    double a=dot(d,d);return a>radius*radius?d*(radius/std::sqrt(a)):d;
}
struct Relax {
    struct History{V last{},previous{},gradient{},near{},step{};int n=0;};
    std::vector<History> state;
    unsigned trials=0,accepted=0;
    double work=0.,energySaved=0.;
    void reset(const Pattern& cut){
        state.assign(cut.vertices.size(),History{});trials=accepted=0;work=energySaved=0.;
    }
    static V direction(V g,V old,V previous,V neighbour){
        constexpr double w[6][5]={
            {-.54470605,.18816352,.56547898,-.29278496,1.48120165},
            {.23164955,.69142812,2.81013846,.19110371,-.55496466},
            {.12217643,.12587482,2.71311688,.55675232,-1.09857941},
            {-.38428757,-.04065488,.19393066,-.12257935,1.62411392},
            {-.45252523,-.07711831,5.91920471,-.62981409,-1.55437243},
            {.24860235,.10447701,8.86221886,.09570706,2.17274499}};
        V y{};
        for(auto& c:w){
            auto x=g*c[0]+old*c[1]+previous*c[2]+neighbour*c[3];
            y=y+V{x.x/(1.+std::abs(x.x)),x.y/(1.+std::abs(x.y)),x.z/(1.+std::abs(x.z))}*c[4];
        }
        return y;
    }
    bool apply(const Pattern& p,std::vector<V>& pos,double trust=.0026){
        auto clip4=[](V x){return V{std::clamp(x.x,-4.,4.),std::clamp(x.y,-4.,4.),std::clamp(x.z,-4.,4.)};};
        work=0;double total=0;
        for(auto& q:state){q.gradient={};q.near={};q.n=0;q.step={};}
        for(auto& l:p.links)if(l.type!=EdgeKind::Stitch){
            auto& a=state[l.a];auto& b=state[l.b];
            auto d=pos[l.a]-pos[l.b];double len=length(d);
            total+=(len-l.natural)*(len-l.natural);
            V u=d*(1.-l.natural/std::max(.00001,len));
            a.gradient=a.gradient+u;b.gradient=b.gradient-u;
            ++a.n;++b.n;
        }
        double q2=0.;int free=0;
        for(size_t i=0;i<pos.size();i++){
            auto& a=state[i];a.gradient=a.gradient*(p.vertices[i].mobile/std::max(1,a.n));
            q2+=dot(a.gradient,a.gradient);
            if(p.vertices[i].mobile>0)++free;
        }
        double scale=std::sqrt(q2/std::max(1,free*3));
        if(scale<.0000005)return false;
        for(const auto& l:p.links)if(l.type!=EdgeKind::Stitch){
            auto& a=state[l.a];auto& b=state[l.b];
            a.near=a.near+b.gradient;b.near=b.near+a.gradient;
        }
        double radius=std::min(trust,scale*1.35);
        for(size_t i=0;i<pos.size();i++)if(p.vertices[i].mobile>0.){
            auto& a=state[i];
            auto prediction=direction(clip4(a.gradient/scale),clip4(a.last/scale),a.previous,
                                      clip4(a.near/(std::max(1,a.n)*scale)));
            a.step=bounded(prediction*scale,radius);
            if(dot(a.step,a.gradient)>=0)a.step={};
        }
        double target=0.;++trials;
        for(auto& l:p.links)if(l.type!=EdgeKind::Stitch){
            V d=pos[l.a]+state[l.a].step-pos[l.b]-state[l.b].step;
            double strain=length(d)-l.natural;target+=strain*strain;
        }
        const bool allow=target<total;
        for(size_t i=0;i<pos.size();i++){
            auto& a=state[i];a.last=a.gradient;
            a.previous=allow?bounded(a.step/scale,2.):V{};
            if(allow){pos[i]=pos[i]+a.step;work+=length(a.step);}
        }
        if(allow){++accepted;energySaved+=total-target;}
        return allow;
    }
};
}
