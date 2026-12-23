#include "GreyGroom.h"
#include "Bind.h"
using namespace study;
int main(int argc,char** argv)try{
    if(argc!=3)return 2;
    const Path folder=argv[2];std::filesystem::create_directories(folder);
    constexpr int w=436,h=462;
    Renderer gpu(w,h,2,2048);
    Image tile(w,h),plate(w*4,(h+47)*2);
    for(int i=0;i<8;++i){
        Paired actor;actor.blendSources(argv[1],i);actor.refine();
        bindNeutral(actor);
        Geometry g;actor.head.add(g);actor.body.add(g,false,.6f);Linework(g,actor).brows();
        Groom groom(g,actor);groom.make();groom.skin.report(g,string(neutral::cast[i].code)+"-roots.csv");
        if(i%4==0)std::fill(plate.pixels.begin(),plate.pixels.end(),27);
        auto& entry=neutral::cast[i];
        for(int col=0;col<2;++col){
            V target=actor.center+V{0.,-.059,-.012};
            gpu.paint(g,orthographic(target,.382,col?36.:0.),tile);
            plate.insert(tile,(i%4)*w,col*(h+47));
            plate.type(string(entry.code)+"   "+entry.name+(col?"    斜侧":"    正面"),w*(i%4+.5),col*(h+47)+h+31,20,.87,.7,true,true);
        }
        if(i%4==3)plate.png((folder/(i==3?"女组.png":"男组.png")).string());
    }
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
