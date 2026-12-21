#pragma once
#include "Play.h"
namespace ain::play {
enum class Pace : uint8_t { Stand,Walk,Trot,Bound };
struct FootPose {
    V hip{},elbow{},joint{},pastern{},toe{};
    double cycle=0,fold=0,yaw=0;
    bool planted=false;
    double load=0,reach=0;
};
struct Skeleton {
    std::array<FootPose,4> legs{};
    V chest{},pelvis{};
    double inhale=0,twist=0,earTurn=0;
    double rollF=0,rollR=0,nod=0,glance=0,breathe=0,ears=0;
    // Nonlinear skinning between the thorax, lumbar spine and pelvis.
    V deform(V v)const{
        double fore=smooth((v.y+.46)/.82);
        V displacement=chest*fore+pelvis*(1.-fore);
        double roll=rollF*fore+rollR*(1.-fore);
        double x=v.x*std::cos(roll)-(v.z-.596)*std::sin(roll);
        double z=v.x*std::sin(roll)+(v.z-.596)*std::cos(roll)+.596;
        V q{x,v.y,z};
        double turn=twist*(fore-.5);
        q.x+=turn*(v.y-(fore*.72-.42));
        q.y-=turn*x;
        double neck=smooth((q.y-.342)/.226);
        if(neck>0){
            V hinge{0,.382,.577};
            V h=axes(glance,nod).world(q-hinge)+hinge;
            q=q*(1-neck)+h*neck;
            q=q+axes(glance,nod).world({0,.015,.019})*(inhale*smooth((v.y-.745)/.159));
        }
        double lumbar=std::sin(pi*fore);
        q.z+=lumbar*(.43*std::abs(chest.z-pelvis.z)+breathe);
        q.x+=v.x*lumbar*breathe*2.6;
        return q+displacement;
    }
    // Skin drag follows the moving femur and scapula, fading gradually
    // before the dorsal ridge, jaw and lower abdomen.
    V skin(V rest)const{
        V v=deform(rest);
        double lateral=smooth((std::abs(rest.x)-.067)/.132);
        if(lateral<.001)return v;
        for(int k=0;k<4;k++){
            if((k%2==0)!=(rest.x<0))continue;
            const auto& joint=legs[k];
            bool fore=k>=2;
            double centerY=fore?.283:-.422;
            double h=fore?.683:.713;
            double dy=(rest.y-centerY)/(fore?.187:.231),dz=(rest.z-h)/.227;
            double weight=lateral*std::exp(-1.19*dy*dy-1.32*dz*dz);
            V base{rest.x<0?-.143:.143,centerY,h};
            auto delta=joint.hip-deform(base);
            double sweep=joint.elbow.y-joint.hip.y+(fore?.123:-.138);
            v.y+=weight*(.92*delta.y+.38*sweep);
            v.z+=weight*(.87*delta.z+.133*std::abs(sweep)+.019*joint.load);
            v.x+=(rest.x<0?-1.:1.)*weight*(.011+.021*joint.load+.037*std::abs(sweep));
        }
        return v;
    }
};
inline double pulse(double t,double center,double width){
    double q=(t-center)/width;return std::exp(-q*q);
}
inline double spanFor(Pace p){return p==Pace::Bound?2.29:p==Pace::Trot?1.277:.893;}
inline double stanceFraction(Pace gait,bool fore){
    return gait==Pace::Bound?.217:gait==Pace::Trot?(fore?.431:.389):(fore?.644:.597);
}
inline Pace movingPace(const Boar& b){
    if(b.towed)return Pace::Bound;
    if(b.stun>0 && b.reaction>0)return Pace::Stand;
    if(b.phase==Phase::Graze && b.flight>0 && b.flight<1.34)return b.flight>.31?Pace::Bound:Pace::Trot;
    if(b.phase==Phase::Approach && b.track.pivot!=0)return Pace::Stand;
    return b.phase==Phase::Rush?Pace::Bound:b.phase==Phase::Approach?Pace::Trot:Pace::Stand;
}
inline FootPose foothold(int front,int side,Pace gait,double distance,V offset){
    const bool leading=front>0;
    const bool rapid=gait==Pace::Bound;
    const double span=spanFor(gait);
    const double duty=stanceFraction(gait,leading);
    double lag=0;
    if(gait==Pace::Walk)lag=leading?(side>0?.25:.75):(side>0?0.:.5);
    if(gait==Pace::Trot)lag=(front*side>0?.5:.0);
    if(gait==Pace::Bound)lag=leading?(side>0?.411:.563):(side>0?.00:.126);
    double phase=distance/span+lag;
    double t=phase-std::floor(phase);
    double s=sat((t-duty)/(1-duty));
    bool walking=gait!=Pace::Stand;
    // World-space stance speed is exactly zero. Swing is C1 at both ends
    // and support peaks inside the contact interval.
    double stride=walking?span*(duty*.5-t+smooth(s)):0.;
    double lift=walking?std::pow(std::sin(s*pi),1.74)*(rapid?(leading?.171:.138):gait==Pace::Trot?.116:.072):0.;
    double weight=walking?std::pow(std::sin(pi*sat(t/duty)),1.47):.61;
    double footY=leading?.317:-.47;
    double sideX=side*(leading?.148:.134);
    FootPose leg;
    leg.toe=offset+V{sideX+side*lift*.195,footY+stride,lift};
    leg.fold=walking?std::pow(std::sin(pi*s),2.)*(1.23-.66*s):smooth(offset.z/.063);
    leg.planted=(!walking||t<duty) && offset.z<.001;leg.cycle=t;leg.load=weight*(1.-smooth(offset.z/.018));leg.reach=stride;
    return leg;
}
// Plant once in world space. Keep the correction through toe-off and
// fade it during swing, so a changing heading cannot skate the hoof.
inline void trackHooves(Boar& b,Pace pace,double dt){
    auto& t=b.track;
    if(pace==Pace::Stand){t={};return;}
    double yaw=std::atan2(b.facing.x,b.facing.y);
    if(t.pace!=int(pace)){t={};t.yaw=yaw;t.pace=int(pace);}
    double omega=std::remainder(yaw-t.yaw,2*pi)/std::max(.001,dt);
    t.turn+=(std::clamp(omega*1.86,-1.,1.)-t.turn)*(1.-std::exp(-dt*15.));
    t.follow+=(t.turn-t.follow)*(1.-std::exp(-dt*5.8));
    t.yaw=yaw;
    Basis frame=axes(yaw);
    for(int k=0;k<4;k++){
        auto& point=t.feet[k];
        auto f=foothold(k>=2?1:-1,k%2?1:-1,pace,b.stride,{});
        if(f.planted){
            if(!point.down){
                point.at=b.p+frame.world(f.toe);
                point.heading=yaw;
            }
            point.delta=frame.local(point.at-b.p)-f.toe;
            point.yaw=std::remainder(point.heading-yaw,2*pi);
        }
        point.down=f.planted;
    }
}
// After a missed rush, step the diagonal pairs around the planted
// outside foot. Interpolate each foot in the fixed, pre-turn frame.
struct Pivot {
    std::array<V,4> offsets{};
    std::array<double,4> localYaw{};
    double angle=0,lead=0;
    Pivot(double arc,double elapsed){
        if(std::abs(arc)<.025)return;
        double t=sat(elapsed/.85);
        angle=arc*smooth((t-.071)/.929);
        lead=std::clamp(arc,-1.,1.)*std::sin(pi*std::pow(t,.646));
        for(int k=0;k<4;k++){
            int side=(k%2?1:-1)*(k>=2?1:-1);
            bool first=side*arc>0;
            double start=first?0.:.25;
            double a=sat((t-start)*4),b=sat((t-start-.5)*4);
            double weight=first?.363:.637;
            double yaw=arc*(weight*smooth(a)+(1.-weight)*smooth(b));
            V rest=foothold(k>=2?1:-1,k%2?1:-1,Pace::Stand,0,{}).toe;
            localYaw[k]=yaw-angle;
            offsets[k]=axes(localYaw[k]).world(rest)-rest;
            offsets[k].z=.074*std::min(1.,std::abs(arc)*1.6)*
                (std::pow(std::sin(pi*a),2)+std::pow(std::sin(pi*b),2));
        }
    }
};
// The first Approach tick still carries the old gameplay heading.
// Keep the completed turn until stepEnemy updates the facing next tick.
inline Pivot visiblePivot(const Boar& b){
    bool held=b.phase==Phase::Approach && b.track.pivot!=0;
    return Pivot((held || b.phase==Phase::Recover) && b.reaction<=0?b.track.pivot:0.,
                 held?.85:.85-b.timer);
}
struct MotionSample {
    V position;
    double yaw,stride;
    Phase phase;
};
inline MotionSample motionSample(const Boar& b){
    return {b.p,std::atan2(b.facing.x,b.facing.y)+visiblePivot(b).angle,b.stride,b.phase};
}
inline void updateMotion(Boar& b,MotionSample prior,V target,double dt){
    if(b.frozen>0)return;
    auto& track=b.track;
    // During recovery the gameplay heading remains fixed until the next
    // pursuit tick. The visual pivot is independent of the attack direction.
    if(b.phase==Phase::Recover && b.timer>.83 && b.stun<=0){
        V aim=flat(target-b.p);
        track.pivot=std::atan2(dot(aim,cross(b.facing,Z)),dot(aim,b.facing));
    }
    if(b.phase==Phase::Approach && prior.phase==Phase::Recover)return;
    if(b.phase!=Phase::Recover || b.towed)track.pivot=0;
    Pace pace=movingPace(b);
    if(pace==Pace::Stand){
        if(track.pace){
            // Bring the moving legs home in pairs. A planted leg first
            // shifts its load, then lifts clear of its last world contact.
            for(int k=0;k<4;k++){
                auto f=foothold(k>=2?1:-1,k%2?1:-1,Pace(track.pace),prior.stride,{});
                V rest=foothold(k>=2?1:-1,k%2?1:-1,Pace::Stand,0,{}).toe;
                V world=f.planted?track.feet[k].at:prior.position+axes(prior.yaw).world(f.toe);
                track.braking[k]=axes(prior.yaw).local(world-b.p)-rest;
            }
            track.pace=0;
            track.settle=0;
        }
        track.settle=std::min(1.,track.settle+dt);
        return;
    }
    if(b.stun>0 && !b.towed)return;
    if(track.pace!=int(pace)){
        track={};track.pace=int(pace);track.yaw=prior.yaw;
        for(int k=0;k<4;k++){
            V rest=foothold(k>=2?1:-1,k%2?1:-1,Pace::Stand,0,{}).toe;
            track.feet[k]={prior.position+axes(prior.yaw).world(rest),{},prior.yaw,0,true};
        }
    }
    trackHooves(b,pace,dt);
}
struct StepShift {
    std::array<V,4> offsets{};
    double transfer=0;
    double ear=0;
    explicit StepShift(double clock){
        auto shift=[&](double t,double end){
            return smooth((clock-t+.34)/.37)*(1.-smooth((clock-end+.19)/.48));
        };
        // Reach slowly, hold the new support, then test the ground with a
        // shorter return. Weight stays on the far leg until after contact.
        transfer=shift(.79,1.58)+.91*shift(2.74,3.37);
        double reach=smooth((clock-.79)/.56);
        double back=smooth((clock-2.74)/.332);
        double slide=reach*(1.-back);
        double lift=.073*std::sin(pi*reach)*(1.21-.42*reach)
                   +.045*std::sin(pi*back)*(1.36-.72*back);
        offsets[2]={-.094*slide,.164*slide,lift};
        ear=1.1*pulse(clock,3.19,.074)-.39*pulse(clock,3.36,.11)
             +.51*pulse(clock,1.462,.114);
    }
};
inline Skeleton support(Pace gait,double distance,double seconds,double dip,
                        const std::array<V,4>& offsets={},double transfer=0,const HoofTrack* track=nullptr,const Pivot* pivot=nullptr){
    Skeleton rig;
    bool stand=gait==Pace::Stand;
    bool run=gait==Pace::Bound;
    double phase=2*pi*distance/spanFor(gait);
    double catchLoad=0,thrust=0;
    double sideLoads[2]{},load[2]{},foreAft[2]{},swing[2]{},vertical[2]{},adjust[2]{};
    for(int k=0;k<4;k++){
        int end=k/2,side=k%2?1:-1;
        auto& f=rig.legs[k];
        V offset=offsets[k];
        if(stand && track && track->settle<.28){
            V start=track->braking[k];
            double u=sat((track->settle-(start.z>.001?0.:.111))/.108);
            offset=offset+start*(1.-smooth(u));
            offset.z+=.051*std::pow(std::sin(pi*u),2)*smooth(length(start)/.081);
        }
        f=foothold(end?1:-1,side,gait,distance,offset);
        if(pivot)f.yaw=pivot->localYaw[k];
        if(track && !stand && track->pace==int(gait)){
            auto& point=track->feet[k];
            double duty=stanceFraction(gait,end);
            double retain=1.-smooth((f.cycle-duty)/(1.-duty));
            f.toe=f.toe+point.delta*retain;
            f.yaw=point.yaw*retain;
            f.reach+=point.delta.y*retain;
            // The outside limb braces against lateral acceleration.
            f.load*=1.-.17*side*track->turn;
        }
        if(stand && end)f.load*=1.+side*.82*transfer;
        if(!stand){
            double scale=stanceFraction(gait,end);
            double stance=sat(f.cycle/scale);
            if(end)catchLoad+=f.load*(1.-stance)*2.35;
            else thrust+=f.load*stance*1.89;
        }
        double leverage=.19+.81*f.load;
        sideLoads[end]+=side*f.load;
        load[end]+=f.load;
        foreAft[end]+=f.reach*leverage+offsets[k].y*(.34+f.load*.85);
        vertical[end]+=offsets[k].z*(.34+.71*f.load);
        adjust[end]+=offsets[k].x*(.23+.77*f.load);
        swing[end]+=side*f.reach;
    }
    double breath=.007*std::sin(2.94*seconds)+.0023*std::sin(5.88*seconds+.7);
    double strideSine=stand?0.:std::sin(phase),drive=stand?0.:std::cos(phase);
    double lift=stand?0.:run?.059*std::sin(phase-.69):.019*std::sin(2*phase-1.17);
    double recoil=stand?0.:run?.058*std::sin(phase-.87):.016*std::sin(2*phase-.26);
    double pitch=stand?0.:run?.072*std::cos(phase-.98):.017*std::sin(phase+.42);
    double wave=stand?.012*std::sin(.97*seconds):strideSine*(run?.021:.024);
    double front=sideLoads[1]-.36*sideLoads[0],rear=sideLoads[0]-.35*sideLoads[1];
    double lateral=run?.016:.021;
    rig.chest={lateral*front+wave+.48*adjust[1]-.13*adjust[0],
        recoil+.186*foreAft[1]-.068*foreAft[0]-.102*dip,
        lift+pitch*.49-(stand?0.:.022*load[1])+.49*vertical[1]-.078*dip+breath};
    rig.pelvis={lateral*rear-.77*wave+.43*adjust[0]-.174*adjust[1],
        .71*recoil+.17*foreAft[0]-.069*foreAft[1]-.073*dip,
        .81*lift-pitch*.46-(stand?0.:.016*load[0])+.48*vertical[0]-.037*dip-breath*.38};
    rig.rollF=-.069*front+.087*swing[1]+1.43*adjust[1]-.77*adjust[0]+.018*strideSine;
    rig.rollR=-.061*rear+.076*swing[0]+1.29*adjust[0]-.69*adjust[1]-.022*strideSine;
    // Thoracic sling yields as the forefoot loads. The hindquarter
    // extends late in stance, out of phase with the shoulder.
    if(!stand){
        double compression=catchLoad*(run?.045:.034);
        rig.chest.z+=.014-compression;
        rig.chest.y+=.021*thrust-.016*catchLoad;
        rig.pelvis.z+=.032*thrust-.013;
        rig.pelvis.y+=.026*thrust;
        rig.rollF-=.046*sideLoads[1];
        rig.rollR+=.033*sideLoads[0];
        if(run){
            // The rear drive lifts the pelvis after the sternum has begun
            // to fall. The spine opens in flight and gathers for contact.
            double effort=.86+.14*std::sin(seconds*4.39+.33);
            rig.pelvis.z+=.042*std::sin(phase-1.44)*effort;
            rig.pelvis.z-=.031*std::cos(phase-.26);
            rig.chest.z-=.023*std::sin(phase-.45);
            rig.chest.z+=.023*std::sin(2*phase-2.83)*effort;
            rig.pelvis.y-=.034*std::cos(phase+.29);
            rig.rollR+=.062*sideLoads[0];
        }
    }
    rig.chest.x+=.065*transfer;
    rig.chest.y-=.024*transfer;
    rig.chest.z-=.023*transfer;
    rig.pelvis.x-=.026*transfer;
    rig.rollF-=.113*transfer;
    rig.breathe=breath;
    // Sniff, listen to one side, flick the snout and settle. Separate
    // shoulders and ears preserve a lead and follow-through on the beat.
    double local=std::fmod(seconds,7.86);
    double snuffle=pulse(local,1.61,.721)+.83*pulse(local,2.61,.396)+.53*pulse(local,6.75,.508);
    double flick=pulse(local,3.358,.165)-.44*pulse(local,3.657,.288)+.42*pulse(local,4.87,.164);
    double listen=pulse(local,4.26,.91)-.52*pulse(local,6.12,.78);
    rig.nod=-.212*dip+(stand?-.309*snuffle+.226*flick+.102*listen+.029*std::sin(seconds*4.54):
        (run?.134*std::cos(phase-.38):.06*std::sin(2*phase-.67))+.032*drive);
    rig.glance=stand?.182*listen+.068*snuffle*std::cos(seconds*6.66):.057*strideSine-.025*front;
    rig.ears=.84*listen+flick+.31*std::sin(phase+.36);
    if(stand)rig.ears+=1.28*pulse(local,.76,.081)-.91*pulse(local,.95,.127)
        +1.46*pulse(local,2.29,.102)-.97*pulse(local,2.48,.128)
        +1.17*pulse(local,3.91,.09)-.72*pulse(local,4.11,.12);
    if(stand){rig.chest.z-=snuffle*.032;rig.chest.y+=snuffle*.038;rig.chest.x+=listen*.026;}
    if(stand && dip==0){
        double sniff=pulse(local,1.83,.081)+.82*pulse(local,2.11,.072)+pulse(local,2.46,.102)
            +.83*pulse(local,3.77,.089)+pulse(local,4.13,.098)+.78*pulse(local,4.34,.074);
        rig.inhale=sniff;
        rig.nod+=.039*sniff-.074*pulse(local,2.23,.34)+.045*pulse(local,4.18,.25)-.215*pulse(local,4.59,.206);
        rig.glance+=.116*pulse(local,1.91,.21)-.152*pulse(local,2.4,.26)
            -.143*pulse(local,3.87,.24)+.082*pulse(local,4.32,.19);
        rig.glance+=.097*transfer;
        rig.nod+=.084*transfer;
    }
    if(!stand){
        rig.nod+=.048*(thrust-catchLoad);
        if(!run)rig.nod+=.13*pulse(local,1.937,.139)-.045*pulse(local,2.17,.191);
    }
    if(pivot){
        rig.glance+=.446*pivot->lead;
        rig.nod+=.217*std::abs(pivot->lead);
        rig.twist=.388*pivot->lead;
        rig.chest.x+=.062*pivot->lead;
        rig.pelvis.x-=.054*pivot->lead;
        rig.rollF-=.087*pivot->lead;
        rig.chest.z-=.037*std::abs(pivot->lead);
    }
    if(track && !stand){
        rig.glance+=.214*track->turn;
        rig.twist=.224*track->follow;
        rig.chest.x+=.047*track->turn;
        rig.pelvis.x-=.035*track->follow;
        rig.rollF-=.084*track->turn;
    }
    for(int k=0;k<4;k++){
        bool fore=k>=2;
        double side=k%2?1.:-1.;
        auto& l=rig.legs[k];
        auto& toe=l.toe;
        V neutral{side*(fore?.146:.138),fore?.284:-.419,fore?.677:.711};
        V anchor=rig.deform(neutral);
        // Hoof placement leads scapular glide, load takes up the slack.
        anchor.y+=l.reach*(fore?.31:.26)+offsets[k].y*.29;
        anchor.x+=side*(.004+.012*l.load)+offsets[k].x*.23;
        anchor.z+=.29*offsets[k].z-.016*l.load+.123*toe.z;
        if(run && fore){
            anchor.z+=.027*l.fold-.032*l.load;
            anchor.y-=.033*l.load;
        }
        double stance=std::clamp(l.reach/.284,-1.,1.);
        double angle=-.19-.18*stance-.51*l.fold-.096*l.load;
        V ankle=toe+V{0.,.11*std::sin(angle),.11*std::cos(angle)};
        double slope=fore?-.089-.28*stance+(run?.345:.163)*l.load+.57*l.fold:
            -.226-.24*stance-.126*l.load-.31*l.fold;
        V wrist=ankle+V{0.,.157*std::sin(slope),.157*std::cos(slope)};
        const double upper=fore?.238:.263,lower=fore?.224:.252;
        V link=wrist-anchor;
        double sep=length(link);
        double maxReach=upper+lower-.0018;
        if(sep>maxReach){anchor=anchor+unit(link)*(sep-maxReach);link=wrist-anchor;sep=length(link);}
        V axis=unit(link),bend=unit(cross(X,axis))*(fore?-1.:1.);
        double runLength=(upper*upper-lower*lower+sep*sep)/(2.*std::max(.01,sep));
        double height=std::sqrt(std::max(.0000001,upper*upper-runLength*runLength));
        l.hip=anchor;l.elbow=anchor+axis*runLength+bend*height;
        l.joint=wrist;l.pastern=ankle;
    }
    return rig;
}
inline FootPose pigFoot(int front,int side,Pace pace,double distance,double dip,double){
    return support(pace,distance,0,dip).legs[(front>0?2:0)+(side>0?1:0)];
}
} // namespace ain::play
