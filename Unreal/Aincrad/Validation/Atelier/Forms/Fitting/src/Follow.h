#pragma once
#include "Locks.h"
namespace rehearsal {
// Tissue follows the moving ribcage. Positions are measured in chest space and
// integrated at the simulation rate, independent of the viewing frame rate.
struct FollowThrough {
    bool start=true;
    V last{},velocity{},aSmooth{},offset{},secondaryVelocity{};
    double maxTravel=0;
    void step(const Frame& f,const BodyAsset& a,double dt,Geometry& g){
        if(!a.rest.female)return;
        V current=f.chest({0,.052,1.14});
        if(start){last=current;start=false;return;}
        V speed=(current-last)/dt;last=current;
        V accel=clampLength((speed-velocity)/dt,28.);
        velocity=speed;
        aSmooth=mix(aSmooth,f.chest.r.inverse()(accel),1.-std::exp(-dt*23.));
        const double omega=twopi*3.6,zeta=.68;
        int pieces=std::max(1,int(std::ceil(dt*120.)));
        double h=dt/pieces;
        for(int k=0;k<pieces;k++){
            V force={-.087*aSmooth.x,-.125*aSmooth.y,-.220*aSmooth.z};
            secondaryVelocity=secondaryVelocity+(force-offset*(omega*omega)-secondaryVelocity*(2.*zeta*omega))*h;
            offset=offset+secondaryVelocity*h;
            double lim=.008;
            if(length(offset)>lim){
                V n=unit(offset);offset=n*lim;
                secondaryVelocity=secondaryVelocity-n*std::max(0.,dot(n,secondaryVelocity));
            }
        }
        maxTravel=std::max(maxTravel,length(offset));
        V d=f.chest.r(offset);
        for(unsigned i=0;i<a.skinEnd;i++){
            V base=rgbpos(a.raw.points[i]);
            if(base.z<1.046||base.z>1.242||base.y<.024||std::abs(base.x)>.137)continue;
            double falloff=ramp(.025,.079,base.y)*bell(std::abs(base.x),.051,.065)*bell(base.z,1.143,.061)
                          *ramp(1.046,1.092,base.z)*ramp(1.242,1.184,base.z);
            auto& v=g.points[i];position(v,rgbpos(v)+d*falloff);
        }
    }
};
}
