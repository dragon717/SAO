#include "Pelt.h"
#include "CutSurface.h"
namespace ain::play {
void boar(Model& g,const Session& session,int study){
    boarPose(g,session.sim.boar,session.sim.now,session.head(),study);
}
void boarPose(Model& g,const Boar& b,double now,[[maybe_unused]] V eye,int study){
    using namespace dye;
    if(b.phase==Phase::Down && b.timer>1.24)return;
    g.begin("Northern.Bristleback");
    Pivot pivot=visiblePivot(b);
    V f=unit(flat(b.facing));
    f=f*std::cos(pivot.angle)+cross(f,Z)*std::sin(pivot.angle);
    double age=b.phase==Phase::Down?sat((b.timer-.21)/.91):0.;
    PigFrame shape;
    shape.age=age;
#if AINCRAD_VISIONOS
    shape.coatRange=length(eye-b.p);
#endif
    shape.advance=f;shape.rightSide=cross(f,Z);
    shape.stride=b.stride;
    shape.clock=b.frozen>0?b.stride:now;
    shape.pace=movingPace(b);
    if(study>0 && study<=3)shape.pace=static_cast<Pace>(study);
    shape.dip=b.phase==Phase::Tell?smooth(1.-b.timer/.68):b.phase==Phase::Rush?.75:0.;
    shape.sway=.027*std::sin(shape.clock*2.29);
    shape.heave=.009*std::sin(shape.clock*2.25)+(shape.pace==Pace::Stand?0.:
                 .024*std::sin(2*pi*b.stride/(shape.pace==Pace::Bound?2.29:1.277)));
    shape.fall=b.phase==Phase::Down?smooth(b.timer/.43):0.;
    shape.lean=shape.fall*1.455;
    shape.center=b.p+shape.rightSide*(.211*shape.fall)-Z*(.17*shape.fall);
    // An occasional deliberate step during grazing uses the same transfer
    // as the isolated study. Hold the rest of the study clock still.
    double idle=b.phase==Phase::Graze && b.flight<=0 && !b.towed && study==0?std::fmod(shape.clock,15.72)-8.42:0.;
    StepShift step(study==5?shape.clock:idle);
    if(study==5)shape.clock=.363;
    auto offsets=pivot.angle!=0?pivot.offsets:step.offsets;
    if(b.reaction>0 && b.phase!=Phase::Down && shape.pace==Pace::Stand){
        // The near forefoot gives way first. Retain the far foot through the
        // compression peak, then let it step as weight transfers back.
        double age0=.47-b.reaction;
        for(int j=2;j<4;++j){
            double flank=j==2?-1.:1.;
            double lift=sat((age0-(flank*b.sideImpulse>0?.009:.092))/.151);
            double load=std::sin(lift*pi);
            offsets[j].z+=.089*load*load*b.force;
            offsets[j].y-=.128*smooth(lift)*b.force*(1.-smooth((age0-.175)/.262));
            offsets[j].x+=flank*load*.029;
        }
    }
    shape.rig=support(shape.pace,shape.stride,shape.clock,shape.dip,
        offsets,step.transfer,&b.track,&pivot);
    shape.rig.earTurn=step.ear;
    if(b.towed || b.flight>0){
        auto& rig=shape.rig;
        rig.nod-=b.towed?.17:.21;
        rig.ears-=.34;
        rig.earTurn+=.42*std::sin(shape.clock*13.);
        if(b.flight>0)rig.glance+=.28*std::sin((1.51-b.flight)*3.7);
    }
    // Keep the supporting feet fixed as the chest recoils and the head
    // follows the strike. A short overshoot settles through the lumbar chain.
    if(b.reaction>.0){
        double when=.47-b.reaction;
        double recoil=(pulse(when,.091,.057)-.34*pulse(when,.229,.073))*b.force;
        double side=b.sideImpulse;
        auto& rig=shape.rig;
        rig.chest=rig.chest+V{-.074*side*recoil,-.100*recoil,-.077*recoil};
        rig.pelvis=rig.pelvis+V{.029*side*recoil,-.021*recoil,.023*recoil};
        rig.rollF+=.181*side*recoil;rig.rollR-=.071*side*recoil;
        rig.glance+=.293*side*recoil;
        rig.nod+=.226*recoil-.15*pulse(when,.277,.118);
        rig.ears-=recoil*.67;
        for(int k=0;k<4;k++){
            auto& leg=rig.legs[k];bool front=k>=2;
            double upper=front?.238:.263,lower=front?.224:.252;
            leg.hip=leg.hip+(front?V{-.054*side,-.063,-.058}:V{.019*side,-.023,.011})*recoil;
            V axis=unit(leg.joint-leg.hip);
            double separation=std::clamp(length(leg.joint-leg.hip),.076,upper+lower-.0007);
            leg.hip=leg.joint-axis*separation;
            double a=(upper*upper+separation*separation-lower*lower)/(2*separation);
            leg.elbow=leg.hip+axis*a+unit(cross(X,axis))*
                ((front?-1.:1.)*std::sqrt(std::max(.0,upper*upper-a*a)));
        }
    }
    quadruped(g,shape,b);
    cut::draw(g,shape,b,now);
    if(b.phase==Phase::Tell && study==0){
        double width=.92;
        V side=unit(cross(f,Z));
        for(double sign:{-1.,1.}){
            V a=b.p+side*(width*sign)+Z*.043;
            g.line(a,a+f*5.24,.017,shade(Heat,.47));
        }
        for(int j=0;j<6;j++){
            V c=b.p+f*(.6+j*.803+.23*std::sin(8*b.timer))+Z*.038;
            for(double sign:{-1.,1.})g.line(c+f*.22,c+side*(sign*.43),.021,shade(Orange,.48));
        }
    }
    if(age>0)for(int i=0;i<244;i++){
        double t=sat((age-.48*noise(49*i))/.53);if(t<.001||t>.997)continue;
        V d=radial(i*2.399963),u=cross(Z,d);
        const double along=2*noise(59*i+3)-1.;
        const double girth=std::sqrt(1.-along*along);
        const V seed=shape.center+f*(along*.81)+shape.rightSide*(.28*girth*std::cos(i*1.16))+
                     Z*(.29+.23*girth*std::sin(i*1.16));
        V p=seed+d*(.63*t*noise(73*i+1))+Z*(t*(.47+noise(i*81)*1.09));
        double w=(.008+.067*noise(73*i+21))*std::sin(pi*t);
        g.tri(p-Z*w,p+u*w,p+d*(.49*w)+Z*w,shade(i%3?Ice:Glacier,.78));
        g.tri(p+d*(.49*w)+Z*w,p-u*(.44*w),p-Z*w,shade(Dew,.79));
    }
}
} // namespace ain::play
