#include "Solved.h"
#include <fstream>
#include <cstring>
using namespace rehearsal;
struct Peak{
    double value=0.;int at=0;
    void push(double x,int frame){if(x>value){value=x;at=frame;}}
};
static double gapToRod(V p,const Hand& h){return length(reject(p-h.grasp,h.axis))-h.fingers.radius;}
static double mm(double v){return std::round(v*10000.)*.1;}
int main(int argc,char**argv)try{
    if(argc<2)return 1;
    Performer male(false),female(true);
    Playback first(male.asset.rest),second(female.asset.rest);
    const bool geometry=std::getenv("SKIN")!=nullptr,hair=std::getenv("LOCKS")!=nullptr;
    int step=std::getenv("STEP")?std::max(1,atoi(std::getenv("STEP"))):1;
    std::cout<<"id,actor,elbow,knee,wrist,stepWrist,atW,stepUpper,atUp,stepLeg,atLeg,stepProp,atProp,reachErrorMM,floorMM,minShinMM,split,headstep,tipStepMM,gripMM,gripMinMM,hairMM,tissueMM,handstepMM,atH,lowerMM,handBodyMM,torsoBladeMM,feetSlideMM,minFingerTouch,palmMM,weaponGroundMM\n";
    for(int arg=1;arg<argc;arg++)for(auto actor:{&male,&female}){
        auto& m=actor->asset;int id=atoi(argv[arg]);auto& r=m.rest;
        std::string key=std::to_string(id)+(r.female?"A":"K");
        ok(id>=1&&id<=61,"id outside library");
        int count=score[id-1].frames;
        auto& ready=r.female?second:first;
        actor->reset();actor->locks.peakAfter=actor->locks.peakPush=0;
        Scene prev;double low=10.,kneeLow=10.,sh=10.,err=0,maxCurl=0,maxK=0,maxW=0.,minGrip=10.,minBody=10,blade=10,weaponFloor=10;
        Peak dw,du,dl,dp,dh,tip,head,grip,expansion,slide,palm;
        int minTouch=5;
        std::ofstream detail;
        if(std::getenv("TRACE")){detail.open("../analysis/pose_"+key+".tsv");detail<<"frame\tL elbow\tR elbow\tL wrist incl\tR wrist incl\tL roll\tR roll\tL knee\tR knee\tL foot\tR foot\tL knee z\tR knee z\thip z\tR omega\tL omega\thair\n";}
        for(int tick=0;tick<count;tick+=step){
            Scene s=ready.read(id,double(tick)/(count-1));auto& f=s.rig;
            if(hair)actor->pose(s,step/60.,true);
            else if(geometry)actor->skin.update(f);
            double vars[15]={};
            for(int j:{0,1}){
                const auto& A=f.arms[j];const auto& hand=A.hand;const auto& l=f.legs[j];
                auto& a=r.side[j];
                double curl=A.chain.flexion()/deg,fold=l.chain.flexion()/deg;
                double wrist=angle(A.chain.b-A.chain.m,hand.frameF)/deg;
                maxCurl=std::max(maxCurl,curl);maxK=std::max(maxK,fold);maxW=std::max(maxW,wrist);
                vars[j]=curl;vars[j+2]=wrist;vars[j+4]=A.twist/deg;vars[j+6]=fold;vars[10+j]=l.chain.m.z;
                double bottom=10;
                if(geometry||hair)for(auto v:m.feet[j])bottom=std::min(bottom,actor->skin.positions[v].z);
                else for(auto v:m.feet[j])bottom=std::min(bottom,l.foot(rgbpos(m.raw.points[v])).z);
                vars[8+j]=bottom;
                if(l.planted)err=std::max(err,std::abs(bottom));
                if(tick){
                    auto& before=prev.rig.arms[j];auto& old=prev.rig.legs[j];
                    double speed=turnAngle(before.hand.attitude,hand.attitude)/deg;
                    dw.push(speed,tick);vars[14-j]=speed;
                    dh.push(length(before.chain.b-A.chain.b),tick);
                    du.push(turnAngle(before.upper,A.upper)/deg,tick);
                    dl.push(turnAngle(old.thigh,l.thigh)/deg,tick);
                    if(old.planted&&l.planted){
                        V sample{a.ankle.x,0.,r.floor};
                        if(turnAngle(old.foot.r,l.foot.r)<.0001)
                            slide.push(length(l.foot(sample)-old.foot(sample)),tick);
                    }
                    if(hand.fingers.rod()&&hand.fingers.match>.96){
                        dp.push(angle(hand.axis,before.hand.axis)/deg,tick);
                        tip.push(length((hand.grasp+hand.axis*.83)-(before.hand.grasp+before.hand.axis*.83)),tick);
                    }
                }
                V bb=hand.grasp;
                minBody=std::min(minBody,distanceTo(bb,{f.ribs(r.waist),f.nape,.090}));
                if(geometry||hair){
                    if(hand.fingers.rod()&&hand.fingers.match>.995){
                        Hand rod=hand;
                        const auto& object=s.props[0];
                        if(object.kind==Thing::Sword||object.kind==Thing::LongBlade||object.kind==Thing::Staff||object.kind==Thing::Shield){
                            rod.grasp=object.t.p;rod.axis=object.t.z;
                        }
                        double contact[6]={1,1,1,1,1,1};
                        for(auto v:m.hand[j]){
                            auto inf=actor->skin.info[v];
                            const V p=actor->skin.positions[v];double gap=gapToRod(p,rod);
                            if(inf.hand==j&&inf.gripWeight>.55){
                                minGrip=std::min(minGrip,gap);
                                if(inf.digit>=0)contact[inf.digit+1]=std::min(contact[inf.digit+1],gap);
                                if(inf.palmWeight>.41)contact[0]=std::min(contact[0],gap);
                            }
                        }
                        int n=0;for(int digit=1;digit<=5;digit++){
                            if(contact[digit]<.0035)n++;
                            grip.push(contact[digit],tick);
                        }
                        minTouch=std::min(minTouch,n);palm.push(contact[0],tick);
                    }
                }
            }
            for(auto& o:s.props)if(o.kind==Thing::Sword||o.kind==Thing::LongBlade||o.kind==Thing::Staff){
                double len=o.kind==Thing::Sword?(o.param>.5?.865:.809):o.kind==Thing::LongBlade?1.039:.759;
                Capsule edge{o.t.p+o.t.z*.119,o.t.p+o.t.z*len,.017};
                if(o.held>=0){
                    blade=std::min({blade,closestDistance(edge,{f.root(r.hip),f.chest(r.neck)-Z*.047,.117}),
                             closestDistance(edge,{f.skull+f.head.r.z()*.037,f.skull+f.head.r.z()*.13,.078})});
                }
                weaponFloor=std::min({weaponFloor,edge.a.z,edge.b.z,(o.t.p-o.t.z*(o.kind==Thing::Staff?.577:.125)).z});
            }
            if(geometry||hair){
                for(unsigned i=0;i<m.skinEnd;i++){
                    auto pos=actor->skin.positions[i];
                    low=std::min(low,pos.z);double z=m.raw.points[i].z;
                    if(std::abs(z-r.side[0].knee.z)<.045&&m.raw.points[i].x<0)kneeLow=std::min(kneeLow,pos.z);
                    if(z>.103)sh=std::min(sh,pos.z);
                    ok(std::isfinite(pos.x+pos.y+pos.z),"nonfinite deformation");
                }
            }
            if(tick)head.push(turnAngle(f.head.r,prev.rig.head.r)/deg,tick);
            if(detail.is_open()){
                vars[12]=f.pelvis.z;
                detail<<tick;for(auto v:vars)detail<<'\t'<<v;
                detail<<'\t'<<actor->locks.peakAfter<<'\n';
            }
            prev=s;
        }
        std::cout<<std::fixed<<std::setprecision(2)<<id<<","<<(r.female?"A":"K")<<","<<maxCurl<<","<<maxK<<","<<maxW<<","<<dw.value<<","<<dw.at<<","<<du.value<<","<<du.at<<","<<dl.value<<","<<dl.at<<","<<dp.value<<","<<dp.at<<","<<mm(err)<<","<<mm(low)<<","<<mm(kneeLow)<<","<<expansion.value<<","<<head.value<<","<<mm(tip.value)<<","<<mm(grip.value)<<","<<mm(minGrip)<<","<<mm(actor->locks.peakAfter)<<","<<mm(actor->soft.maxTravel)<<","<<mm(dh.value)<<","<<dh.at<<","<<mm(sh)<<","<<mm(minBody)<<","<<mm(blade)<<","<<mm(slide.value)<<","<<minTouch<<","<<mm(palm.value)<<","<<mm(weaponFloor)<<std::endl;
    }
}catch(std::exception&e){std::cerr<<"AUDIT "<<e.what()<<"\n";return 2;}
