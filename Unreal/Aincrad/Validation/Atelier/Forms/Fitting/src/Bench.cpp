#include "Trial.h"
#include <chrono>
using namespace rehearsal;
int main(int argc,char**argv)try{
    if(argc<7){std::cerr<<"Bench id width name angle span t1 t2 ...\n";return 2;}
    Shelf shelf;ok(shelf.load("../clips/Source.acm"),"clips");
    Performer actor(false),partner(true);
    int id=std::stoi(argv[1]),w=std::stoi(argv[2]);
    double yaw=std::stod(argv[4]),span=std::stod(argv[5]);
    if(yaw< -355)yaw=score[id-1].angle;
    if(span<=0)span=score[id-1].cameraSpan;
    int h=int(w*1.19);
    Renderer renderer(w,h,2,2048); Image shot(w,h),page(w*(argc-6),2*h);
    auto began=std::chrono::steady_clock::now();
    int tick=-1,updates=0;
    for(int k=6;k<argc;k++){
        int target=int(std::lround(std::stod(argv[k])*(score[id-1].frames-1)));
        int first=tick+1;tick=target;
        for(int row=0;row<2;row++){
            auto& m=row?partner:actor;
            if(target<first||std::getenv("FAST")){
                m.reset();first=target;
            }
            for(int j=first;j<=target;++j){
                double phase=double(j)/(score[id-1].frames-1);
                auto s=animate(m.asset,shelf,id,phase);
                if(j!=target&&!row)continue;
                m.pose(s,1./60.,true);++updates;
                if(j!=target)continue;
                auto c=framing(s,yaw,span);
                renderer.paint(m.skin.result,c,shot);page.insert(shot,(k-6)*w,h*row);
                if(!row)std::cerr<<"P "<<phase<<" knee="<<s.rig.legs[1].chain.flexion()/deg<<" L="<<s.rig.arms[0].chain.flexion()/deg<<" R="<<s.rig.arms[1].chain.flexion()/deg<<" xy="<<s.rig.pelvis.x<<","<<s.rig.pelvis.y<<" z="<<s.rig.pelvis.z<<"\n";
            }
        }
    }
    page.png(string("../frames/")+argv[3]+".png");
    std::cerr<<"elapsed="<<std::chrono::duration<double>(std::chrono::steady_clock::now()-began).count()<<" calls="<<updates<<" hair-pre="<<partner.locks.peakPush<<" hair-post="<<partner.locks.peakAfter<<" torso="<<partner.soft.maxTravel<<"\n";
    return 0;
}catch(std::exception&e){std::cerr<<e.what()<<"\n";return 1;}
