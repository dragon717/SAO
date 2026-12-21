#include "Solved.h"
using namespace rehearsal;
struct Range {
    int first=-1,end=-1,longest=0,cur=0;
    void update(int tick,bool ok){
        if(ok){
            cur++;
            if(cur>longest){first=tick-cur+1;end=tick;longest=cur;}
        }else cur=0;
    }
};
int main()try{
    for(auto key:{"Kirito","Asuna"}){
        BodyAsset m(key);Playback bank(m.rest);Skin skin(m);
        for(int id:{10,53,54,55,48,17,23}){
            double head=10.,crown=10.,surfaceGap=10.,offWall=10.,height=10.;
            int lidAt=0,pressAt=0;
            double speed=0,shaft=10.,footstep=0,firstTouch=10.;
            Range press,shoulder,lock;
            double scuff=0,snap=0;
            int count=score[id-1].frames;V previous{};Frame former;
            for(int i=0;i<count;++i){
                auto s=bank.read(id,i/double(count-1));auto& f=s.rig;
                skin.update(f);separateHandle(s,skin);
                double palm[2]={1.,1.},brow=10.,upper=10.;
                if(rollTake(id)){
                    for(size_t v=0;v<m.skinEnd;v++){
                        V orig=rgbpos(m.raw.points[v]);auto& attr=skin.info[v];
                        V p=skin.positions[v];
                        if(attr.hand>=0&&attr.palmWeight>.59&&attr.digit<0)palm[attr.hand]=std::min(palm[attr.hand],p.z);
                        if(orig.z>1.124&&std::abs(orig.x)<.183)upper=std::min(upper,p.z);
                    }
                    for(unsigned v=unsigned(m.skinEnd);v<m.raw.points.size();v++){
                        double z=skin.result.points[v].z;
                        if(v<m.hairBegin)brow=std::min(brow,z);
                        if(!m.rest.female||m.raw.points[v].z>1.385)crown=std::min(crown,z);
                    }
                    bool pressure=palm[0]<.009&&palm[1]<.009&&f.arms[0].hand.down.z<-.96&&f.arms[1].hand.down.z<-.96;
                    press.update(i,pressure);shoulder.update(i,upper<.01);head=std::min(head,brow);
                    surfaceGap=std::min(surfaceGap,std::max(palm[0],palm[1]));
                    if(i)for(int j:{0,1}){
                        auto& a=f.arms[j];auto& prior=former.arms[j];
                        speed=std::max(speed,turnAngle(a.hand.attitude,prior.hand.attitude)/deg);
                        if(pressure)scuff=std::max(scuff,1000*length(flat(a.hand.wrist-prior.hand.wrist)));
                    }
                }else if(id==48){
                    auto prop=s.props[1].t;double open=s.props[1].param;
                    Q hinge=Q::about(prop.x,1.597*open);
                    V root=prop.at(0,-.087,.091);
                    V knob=prop.at(-.117,-.087,.091)+hinge(prop.v(0,.143,.056));
                    V tip=s.props[0].t.p+Z*.0544;
                    if(open<.001&&s.props[0].held<0)height=std::min(height,dot(root-tip,prop.z)-.0065);
                    if(!lidAt&&open>0)lidAt=i;
                    for(int j:{0,1})for(auto idx:m.hand[j]){
                        V p=skin.positions[idx],q=attitude(prop).inverse()(p-prop.p);
                        if(q.z<.088&&q.z>-.088&&std::abs(q.x)<.111&&std::abs(q.y)<.094)
                            offWall=std::min(offWall,std::min(std::abs(std::abs(q.x)-.103),std::abs(std::abs(q.y)-.087))-.003);
                        auto relative=attitude(prop).inverse()(hinge.inverse()(p-root));
                        V depth{std::abs(relative.x)-.109,std::abs(relative.y-.087)-.093,std::abs(relative.z)-.0065};
                        surfaceGap=std::min(surfaceGap,std::max({depth.x,depth.y,depth.z}));
                        if(std::getenv("TRACE_LID")&&std::max({depth.x,depth.y,depth.z})<-.001)std::cerr<<key<<' '<<i<<' '<<j<<' '<<relative.x<<' '<<relative.y<<' '<<relative.z<<'\n';
                        if(!j){
                            double dist=length(p-knob)-.012;
                            if(!pressAt&&dist<.002)pressAt=i;
                            if(open<.002&&i<80)firstTouch=std::min(firstTouch,dist);
                        }
                    }
                }else{
                    auto t=s.props[0].t;
                    V p=t.at(0,0,id==17?1.039:-.577);
                    if(i&&p.z<.008&&previous.z<.008)footstep=std::max(footstep,length(p-previous));
                    lock.update(i,p.z<.01);
                    shaft=std::min(shaft,p.z);
                    if(std::getenv("TRACE_TIP")&&p.z<.05)std::cerr<<key<<' '<<id<<' '<<i<<' '<<p.x<<' '<<p.y<<' '<<p.z<<'\n';
                    previous=p;
                }
                if(i)for(int j:{0,1})snap=std::max(snap,turnAngle(f.arms[j].hand.attitude,former.arms[j].hand.attitude)/deg);
                former=f;
            }
            std::cout<<key<<" "<<id<<' ';
            if(rollTake(id))std::cout<<"palm_mm "<<1000*surfaceGap<<" dual "<<press.first<<" "<<press.end<<" frames "<<press.longest
               <<" shoulder "<<shoulder.first<<" "<<shoulder.end<<" scalp_mm "<<1000*crown<<" face_mm "<<1000*head
               <<" max_step_deg "<<speed<<" hand_delta_mm "<<scuff;
            else if(id==48)std::cout<<"closed_lid_mm "<<height*1000<<" wall_mm "<<1000*offWall<<" latch_gap_mm "<<firstTouch*1000
                  <<" first_contact "<<pressAt<<" lid_open "<<lidAt<<" hand_lid_mm "<<surfaceGap*1000;
            else std::cout<<"tip_mm "<<shaft*1000<<" planted "<<lock.first<<" "<<lock.end<<" step_mm "<<footstep*1000;
            std::cout<<" wrist_step_deg "<<snap<<std::endl;
        }
    }
}catch(std::exception&e){std::cerr<<e.what()<<'\n';return 1;}
