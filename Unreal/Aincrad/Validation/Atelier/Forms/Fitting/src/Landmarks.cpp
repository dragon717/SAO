#include "Trial.h"
using namespace rehearsal;
int main(int argc,char**argv){
    BodyAsset male("Kirito"),female("Asuna");Shelf src;ok(src.load("../clips/Source.acm"),"bank");
    std::cout<<"actor,take,tick,u,gripX,gripY,gripZ,tipX,tipY,tipZ,offset,extension,angleWrist,turn,elbow,tipVelocity,forearmPitch,armLength,axisAngle,footMin\n";
    for(int arg=1;arg<argc;arg++)for(auto m:{&male,&female}){
        int id=std::atoi(argv[arg]),n=score[id-1].frames,j=(id==58||id==57||id==59)?0:1;
        auto& r=m->rest;Scene old;V last{};
        for(int f=0;f<n;f++){
            double u=double(f)/(n-1);auto s=animate(*m,src,id,u);
            auto& a=s.rig.arms[j];auto& h=a.hand;auto& q=s.props[0].t;
            double len=s.props[0].kind==Thing::LongBlade?1.039:s.props[0].kind==Thing::Staff?.757:s.props[0].param>.5?.865:.809;
            auto p=q.at(0,0,len);
            double ratio=length(a.chain.b-a.chain.a)/r.side[j].reach();V fore=unit(a.chain.b-a.chain.m);
            double ground=20.;
            for(int k:{0,1})for(auto index:m->feet[k])ground=std::min(ground,s.rig.legs[k].foot(rgbpos(m->raw.points[index])).z);
            std::cout<<(r.female?"A":"K")<<','<<id<<','<<f<<std::setprecision(7);
            for(auto v:{u,q.p.x,q.p.y,q.p.z,p.x,p.y,p.z,length(reject(h.grasp-q.p,q.z)),ratio,angle(fore,h.frameF)/deg,
              f?turnAngle(a.hand.attitude,old.rig.arms[j].hand.attitude)/deg:.0,a.chain.flexion()/deg,f?length(last-p)*60.:.0,fore.z,
              length(a.chain.b-a.chain.a),std::asin(q.z.z)/deg,ground})std::cout<<','<<v;
            std::cout<<'\n';last=p;old=s;
        }
    }
}
