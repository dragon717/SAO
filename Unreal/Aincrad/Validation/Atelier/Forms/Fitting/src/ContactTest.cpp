#include "Trial.h"
#include <iostream>
using namespace rehearsal;
int main(int argc,char**argv)try{
    Shelf source;ok(source.load("../clips/Source.acm"),"load");
    Performer k(false),a(true);
    std::cout<<"id,body,tick,phase,cx,cy,cz,left,right,lmin,rmin,zmin,mouth,lip,bladeToTrunk,bladeToHead,vHand\n";
    for(int b=1;b<argc;b++)for(auto actor:{&k,&a}){
        auto& m=actor->asset;auto& r=m.rest;
        int id=std::atoi(argv[b]),n=score[id-1].frames;
        actor->reset();
        for(int i=0;i<n;i++){
            double t=double(i)/(n-1);
            Scene s=animate(m,source,id,t);auto& f=s.rig;auto& o=s.props[0];
            auto& T=o.t;auto pt=T.p;double d[2]={},h[2]={10,10},z=10.;
            auto& skin=actor->skin;
            skin.update(f);
            for(int j:{0,1}){
                auto& hand=f.arms[j].hand;
                d[j]=length(hand.grasp-pt);
                for(auto v:m.hand[j]){
                    auto x=skin.positions[v];z=std::min(z,x.z);
                    h[j]=std::min(h[j],length(x-pt)-o.size);
                }
            }
            double dist=10.;
            for(auto& l:m.mouth){
                auto x=rgbpos(skin.result.points[l.id]);
                if(std::abs(m.raw.points[l.id].x)<.009)dist=std::min(dist,length(x-pt)-o.size);
            }
            double reach=o.kind==Thing::LongBlade?1.035:.811;
            Capsule blade{T.p+T.z*.098,T.p+T.z*reach,.014};
            Capsule trunk{f.pelvis,f.nape,.114};
            Capsule head{f.skull,f.skull+f.head.r.z()*.157,.089};
            std::cout<<id<<','<<(r.female?'A':'K')<<','<<i<<','<<t;
            for(double v:{pt.x,pt.y,pt.z,d[0],d[1],h[0],h[1],z,length(f.mouth-pt)-o.size,dist,closestDistance(blade,trunk),closestDistance(blade,head),f.arms[1].hand.axis.z})
                std::cout<<','<<std::round(v*10000.)/10.;
            std::cout<<"\n";
        }
    }
}catch(std::exception&e){std::cerr<<e.what()<<"\n";return 2;}
