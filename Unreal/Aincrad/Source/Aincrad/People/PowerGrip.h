#pragma once
#include "People/Performance.h"
#include "Play/Weapon.h"
namespace ain::people {
// Solve a power grip against the winding. The attack axis and wrist stay
// fixed. Each link follows a tangent to the grip inflated by its finger pad.
struct PowerGrip {
    Pose shaft;
    double radius;
    int side;
    PowerGrip(const Weapon::Contact& c,int j,Tool tool,BladeForm form):
      shaft{c.p,{c.x,cross(c.a,c.x),c.a}},radius(tool==Tool::Spell?.0164:
          form==BladeForm::Rose?.0145:form==BladeForm::Glacial?.01555:.0161),side(j){
        shaft.p=shaft.at({j?-.0034:.0034,-.005,0.});
    }
    void solve(Finger& sample)const{
        const auto rest=sample.joints;
        for(int f=0;f<5;++f){
            const int base=1+4*f;
            const double handed=side?1.:-1.;
            const double turnDirection=f?handed:-handed;
            for(int k=0;k<3;++k){
                const int first=base+k;
                const double len=length(rest[first+1]-rest[first]);
                V a=shaft.local(sample.joints[first]);
                double dz=std::clamp(dot(rest[first+1]-rest[first],shaft.r.z),-.92*len,.92*len);
                if(!f && k==1)dz*=.73;
                const double run=std::sqrt(std::max(0.,len*len-dz*dz));
                const double r=std::hypot(a.x,a.y);
                const double padding=(f==0?.011:f==4?.0064:.0083)-k*.00088;
                const double target=radius+padding;
                double angle=std::atan2(a.y,a.x);
                double offset=std::acos(std::clamp(target/std::max(.00001,r),0.,1.));
                if(r<target)offset=-std::asin(sat((target-r)/std::max(.0001,run)));
                if(k==2)offset+=.076;
                if(f==0 && k==2)offset-=.25;
                angle+=turnDirection*(pi*.5+offset);
                V end=a+V{std::cos(angle)*run,std::sin(angle)*run,dz};
                sample.joints[first+1]=shaft.at(end);
            }
        }
        sample.grasp.p=shaft.p;sample.grasp.r=shaft.r;sample.tip=sample.joints[8];
    }
    void seat(Vertex& v)const{
        V a=shaft.local(v.position);
        if(std::abs(a.z)>.065)return;
        const double r=std::hypot(a.x,a.y/.89);
        if(r>radius+.0014 || r<1.e-7)return;
        const double move=std::max(0.,radius+.00013-r);
        v.position=shaft.at({a.x*(1.+move/r),a.y*(1.+move/r),a.z});
        const V normal=unit(shaft.r.world({-a.x,-a.y/(.89*.89),0.}));
        v.normal=unit(v.normal+(normal-v.normal)*(.54*smooth(move/.0022)));
    }
};
}
