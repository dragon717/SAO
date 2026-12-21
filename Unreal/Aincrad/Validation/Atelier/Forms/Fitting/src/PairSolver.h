#pragma once
#include "Fit.h"
#include "Sequence.h"
namespace rehearsal {
struct PairGoal {
    Scene take;
    V upper[2],lower[2];
    Q palm[2];
    V middle,axis;
    double separation=0.,contact=0.;
};
struct PairMatch {
    using Engine=Fit<12>;
    using State=Engine::Values;
    const Rest& r;
    const PairGoal& goal;
    Scene operator()(const State& x,Engine::Residual* res,const Scene* earlier,
            const Scene* later,const State* before,const State* after,double continuity=1.)const{
        Scene ret=goal.take;auto& p=ret.rig;
        const V off={x[0]*.10,x[1]*.10,x[2]*.1};
        const V center=goal.middle+off;
        V delta={x[3],x[4],x[5]};
        const V shaft=length(delta)>.0000001?Q::about(delta,length(delta))(goal.axis):goal.axis;
        const V main=center+shaft*goal.separation;
        Capsule blade{main+shaft*.074,main+shaft*1.039,.031};
        Capsule grasp{main-shaft*.234,main+shaft*.077,.016};
        if(res){
            res->add(off,16.);res->add(delta,2.9);
            res->add(std::min(0.,blade.b.z-.0019)*642.);
            res->add((blade.b.z-.0025)*goal.contact*478.);
            if(goal.take.id==17){
                V target=r.female?V{-.175,1.79,0}:V{-.153,1.841,0};
                res->add(flat(blade.b-target),87.*goal.contact);
            }
            res->add(std::min(0.,grasp.a.z-.038)*214.);
            Capsule skull{p.skull+p.head.r.z()*.031,p.skull+p.head.r.z()*.137,.081};
            Capsule trunk{p.pelvis,p.nape-p.chest.r.z()*.057,.124};
            for(auto& a:{skull,trunk}){
                res->add(std::min(0.,closestDistance(a,blade)-.015)*108.);
                res->add(std::min(0.,closestDistance(a,grasp)-.021)*113.);
            }
        }
        for(int j:{0,1}){
            const int b=6+j*3;
            double shift=x[b],slant=.171+x[b+1],beta=x[b+2];
            auto orient=contactHand(goal.palm[j],shaft,j,slant,shift);
            auto arm=solveContact(r.side[j],j,goal.take.rig.arms[j],center+shaft*(goal.separation*sign(j)),
                shaft,orient,slant,beta,goal.upper[j],goal.lower[j]);
            p.arms[j]=arm.arm;
            if(!res)continue;
            const auto& l=arm.arm;
            res->add(shift*.71);res->add((slant-.165)*1.92);res->add(beta*.83);
            res->add(std::max(0.,std::abs(slant-.125)-.286)*61.);
            res->add(arm.over*938.);
            res->add(std::max(0.,std::abs(arm.axial)-1.345)*50.);
            res->add(std::max(0.,arm.wrist-.439)*108.);
            res->add(std::max(0.,std::abs(l.flex)-.364)*39.);
            res->add(std::max(0.,std::abs(l.ulnar-.051)-.301)*50.);
            res->add(l.flex*.86);res->add(l.ulnar*.65);
            res->add(unit(l.chain.b-l.chain.m)-goal.lower[j],1.25);
            res->add(unit(l.chain.m-l.chain.a)-goal.upper[j],1.01);
            res->add(l.hand.down+goal.palm[j].z(),.50);
            res->add(std::min(0.,l.chain.m.z-.037)*137.);
            res->add(std::min(0.,l.hand.grasp.z-.055)*157.);
            res->add(std::min(0.,closestDistance(blade,{l.chain.m,l.chain.b,.033})-.006)*129.);
            res->add(std::min(0.,closestDistance({p.skull,p.skull+p.head.r.z()*.107,.081},{l.chain.m,l.chain.b,.036})-.014)*82.);
            for(auto prev:{earlier,later})if(prev){
                auto& a=prev->rig.arms[j];
                double w=turnAngle(l.hand.attitude,a.hand.attitude);
                double u=turnAngle(l.upper,a.upper);
                res->add(continuity*std::max(0.,w-.34)*12.);
                res->add(continuity*std::max(0.,u-.31)*11.);
                res->add(continuity*(l.twist-a.twist)*.78);
                res->add(continuity*(l.ulnar-a.ulnar)*.90);
                res->add(l.chain.m-a.chain.m,3.75*continuity);
                res->rotation(l.hand.attitude,a.hand.attitude,.74*continuity);
            }
        }
        ret.props[0]={Thing::LongBlade,1,shaftFrame(main,shaft,p.arms[1].hand.edge),1.,0.,1.039};
        if(res){
            res->add(std::min(0.,closestDistance({p.arms[0].chain.m,p.arms[0].chain.b,.034},{p.arms[1].chain.m,p.arms[1].chain.b,.034})) *86.);
            for(unsigned i=0;i<x.size();i++){
                double a=before?before->at(i):x[i],b=after?after->at(i):x[i];
                if(before||after)res->add((x[i]-(before&&after?.5*(a+b):before?a:b))*continuity*(before&&after?5.:1.13));
            }
        }
        return ret;
    }
    Scene fit(State& x,int steps,const Scene* earlier,const Scene* later,const State* before,const State* after,double weight)const{
        Engine::solve(x,[&](const State& v,Engine::Residual& y){(*this)(v,&y,earlier,later,before,after,weight);},steps);
        return (*this)(x,nullptr,nullptr,nullptr,nullptr,nullptr);
    }
};
}
