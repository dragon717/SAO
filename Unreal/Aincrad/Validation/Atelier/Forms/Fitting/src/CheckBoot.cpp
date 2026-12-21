#include "Costume.h"
using namespace rehearsal;
int main(int argc,char**argv)try{
    Shelf source;ok(source.load("../clips/Source.acm"),"reference");
    for(auto who:{false,true}){
        Clad c(who,Layer::Cloth);auto& actor=c.actor;auto& m=actor.asset;
        for(int b=1;b<argc;b++){
            int id=atoi(argv[b]),count=score[id-1].frames;
            double min=10,step=0,offset=0,shoe=0,near=1,deep=0,trunk=10;int at=-1,worst=-1;
            c.reset();
            for(int i=0;i<count;i++){
                auto s=animate(m,source,id,double(i)/(count-1));
                c.simulate(s);
                auto& body=c.show(s,false);
                (void)body;
                for(int j:{0,1}){
                    min=std::min(min,c.suit.sole[j]);offset=std::max(offset,c.suit.rise[j]);
                    if(s.rig.legs[j].planted)shoe=std::max(shoe,c.suit.sole[j]);
                }
                if(id==48){
                    auto& t=s.props[1].t;auto inv=attitude(t).inverse();
                    for(int k:{0,1})trunk=std::min(trunk,distanceTo(s.rig.arms[k].hand.grasp,{s.rig.ribs(m.rest.waist),s.rig.nape,.09}));
                    int issues[2]{};V touched[2]{};
                    for(int j:{0,1})for(auto idx:m.hand[j]){
                        auto local=inv(actor.skin.positions[idx]-t.p);
                        if(local.z<.088&&local.z>-.088){
                            double d=(std::abs(local.x)<.111&&std::abs(local.y)<.094)?
                               std::min(std::abs(std::abs(local.x)-.103),std::abs(std::abs(local.y)-.087))-.003:1.;
                            if(d<near){near=d;at=i;}
                            if(d<0){issues[j]++;touched[j]=local;}
                            if(j&&s.phase>.335&&s.phase<.67){
                                double e=std::max(std::abs(local.x)-.1,std::abs(local.y)-.084);
                                if(e>deep){deep=e;worst=i;}
                            }
                        }
                    }
                    for(int j:{0,1})if(issues[j])std::cerr<<who<<' '<<i<<' '<<j<<' '<<issues[j]<<' '<<touched[j].x<<' '<<touched[j].y<<' '<<touched[j].z<<'\n';
                    step=std::max(step,length(s.rig.arms[1].hand.grasp-s.props[0].t.p)*(s.props[0].held==1));
                }
            }
            std::cout<<"id "<<id<<(who?" A":" K")<<" sole_low_mm "<<min*1000<<" planted_high_mm "<<shoe*1000
             <<" adjustment_mm "<<offset*1000<<" wall_mm "<<near*1000<<" at "<<at<<" crossing_mm "<<deep*1000<<" at "<<worst<<" item_mm "<<step*1000<<" hand_to_torso_mm "<<trunk*1000<<std::endl;
        }
    }
}catch(std::exception&e){std::cerr<<e.what()<<"\n";return 1;}
