#include "Costume.h"
#include "Colour.h"
#include "CutFile.h"
#include <chrono>
using namespace rehearsal;
namespace {
struct Look {
    int take,frameCount,mode;
    const char* title;
    const char* sub;
    double yaw,span,centre,shift;
    double wind=0;
};
const Look reel[]={
    {1,286,0,"便装环绕","同一机位检查立领、袖口、腰带和后开衩。",16,1.847,.79,0,1.49},
    {52,181,1,"改裁与急停","桐人  /  缩短前后衣摆，放宽袖筒。",58,2.072,.802,.029,.21},
    {51,186,2,"改裁与转身","亚丝娜  /  调整侧缝和后开衩，检查站稳后的回摆。",19,1.889,.79,0,1.59},
    {32,188,3,"抬臂与肩甲","桐人  /  肩片向外滑动，软垫受压，硬甲提前止挡。",16,2.40,1.045,0},
    {32,188,4,"抬臂与长发","亚丝娜  /  观察发束在肩甲和背甲上的走向。",145,2.32,1.024,0},
    {34,225,3,"深蹲与支撑脚","桐人  /  保持足底接触，屈膝到达上限时抬高骨盆。",47,1.989,.783,.148},
    {34,225,4,"膝甲与衣摆","亚丝娜  /  复核髋部、膝甲绑带、侧缝和后摆。",59,2.017,.785,.124},
    {11,157,3,"受击与回稳","正面冲撞，未举盾。数字取自游戏的命中结算，单位为生命值。",33,2.062,.809,.0},
    {7,153,5,"冲刺","绗缝软甲  /  观察肘、膝、分片下摆与落脚。",64,1.961,.773,0},
    {13,145,6,"进步斜斩","分片硬甲  /  从持剑预备到回收，镜头保持水平。",26,2.499,.951,.164},
    {51,186,6,"背甲与转身","分片硬甲  /  看甲片搭接与长发回落。",30,1.944,.791,0,.35}
};
constexpr int fullWidth=1920,fullHeight=1080;
constexpr int frameH=866,frameY=118;
int nclip(){return sizeof(reel)/sizeof(*reel);}
std::string two(int i){return (i<10?"0":"")+std::to_string(i);}
struct CostumeSet{
    std::vector<std::unique_ptr<Clad>> group;
    CostumeSet(const Look& l){
        auto add=[&](bool lady,Layer how){group.push_back(std::make_unique<Clad>(lady,how));};
        switch(l.mode){
        case 3:case 4:for(int k:{0,1,2})add(l.mode==4,Layer(k));break;
        case 1:case 2:{
            bool female=l.mode==2;
            add(female,Layer::Cloth);add(female,Layer::Cloth);
            auto d=suit::readCut(female?"../cuts/Asuna-scout.cut":"../cuts/Kirito-scout.cut",female);
            ok(group[1]->suit.cloth.cut(d),"draft unavailable");break;
        }
        default:{
            Layer gear=l.mode==0?Layer::Cloth:l.mode==5?Layer::Quilted:Layer::Plate;
            add(false,gear);add(true,gear);break;
        }
        }
    }
};
void show(const Look& l,int index,Shelf& src,bool kitOnly=false){
    int n=l.frameCount,cols=l.mode==3||l.mode==4?3:2;
    const int gap=6,width=cols==3?606:912;
    int left=(fullWidth-cols*width-(cols-1)*gap)/2;
    CostumeSet outfit(l);
    Workshop renderer(width,frameH,2,2048);
    Plate out(fullWidth,fullHeight),frame(width,frameH);
    out.rectangle(0,0,fullWidth,fullHeight,0x10171f);
    out.type(two(index+1),left,78,43,0xd2af76,2.,false,true);
    out.rectangle(left+81,44,2,36,0xa68e68);
    out.type(l.title,left+114,79,37,0xedeae2,1.,false,true);
    out.type(l.sub,left+501,75,22,0xacc0ca,.44);
    auto caption=[&](int c){
        if(l.mode==1)return c?string("短摆   /   后长 391 mm    袖筒放量 13 mm"):string("原版   /   后长 553 mm    袖筒放量 6 mm");
        if(l.mode==2)return c?string("短摆   /   后长 307 mm    袖筒放量 12 mm"):string("原版   /   后长 429 mm    袖筒放量 5 mm");
        if(cols==3)return string(c==0?"便装":c==1?"绗缝软甲":"分片硬甲");
        return string(c==0?"桐人":"亚丝娜");
    };
    for(int c=0;c<cols;c++){
        int x=left+(width+gap)*c;
        out.type(caption(c),x+10,1035,24,0xe6e3db,.6,false,true);
        if(l.take==11){
            auto loss=wear::charge({Layer(c)},1.,false).received;char val[72];
            snprintf(val,sizeof(val),"扣除   %.2f",loss);
            out.type(val,x+width-174,1035,23,0xe7bf92,.55);
        }
    }
    int frames=0;uint64_t boundary=0;double margin=1000.;
    for(int tick=0;tick<n;++tick){
        double u=double(tick)/(n-1);
        if(kitOnly&&(tick%16!=0&&tick+1!=n))continue;
        double yaw=l.yaw+(index==0?360.*(.55*u+.45*smooth(u)):0.);
        for(int j=0;j<cols;j++){
            auto& actor=*outfit.group[j];
            auto& asset=actor.actor.asset;
            Scene scene=animate(asset,src,l.take,u);
            V breeze=V{1.,-.436,0.}*(l.wind*hump(.051,.303,.54,.818,u));
            if(kitOnly)actor.reset();
            actor.simulate(scene,1./60.,false,breeze);
            auto& m=actor.show(scene);
            auto cam=framing(scene,yaw,l.span);
            cam.center=scene.track+V{0,l.shift,l.centre};
            cam.eye=cam.center+heading(yaw*deg)*4.+Z*.372;
            cam.stageSize=1.55;cam.base=scene.track;cam.light=-.746;
            V f=unit(cam.center-cam.eye),x=unit(cross(f,Z)),y=cross(x,f);
            double hh=l.span*.5,hw=hh*width/frameH,clear=100;
            for(const auto& p:m.points){
                V pos=rgbpos(p)-cam.center;
                clear=std::min({clear,hh-std::abs(dot(pos,y)),hw-std::abs(dot(pos,x))});
            }
            if(clear<-.0003)++boundary;
            margin=std::min(clear,margin);
            renderer.paint(m,cam,frame);
            int ox=left+(width+gap)*j;out.insert(frame,ox,frameY);
            if(l.take==32||l.take==34){
                double value=l.take==32?elevation(scene.rig,1)/deg:scene.rig.legs[1].chain.flexion()/deg;
                string s=(l.take==32?string("肩上举  "):string("膝屈曲  "))+std::to_string(int(std::round(value)))+"°";
                out.rectangle(ox+width-181,1003,181,48,0x10171f);
                out.type(s,ox+width-158,1035,21,0xd2b884,.39);
            }
        }
        out.rectangle(left,fullHeight-10,fullWidth-2*left,3,0x263b46);
        out.rectangle(left,fullHeight-10,int((fullWidth-2*left)*u),3,0xae9369);
        if(std::getenv("ARCHIVE")&&(tick==0||tick==n*3/10||tick==n*5/10||tick==n*7/10||tick==n-1)){
            out.png("../frames/film"+two(index+1)+"-"+std::to_string(tick)+".png");
        }
        if(!kitOnly&&fwrite(out.pixels.data(),1,out.pixels.size(),stdout)!=out.pixels.size())throw std::runtime_error("video pipe");
        ++frames;
    }
    std::cerr<<"CHAPTER "<<index+1<<" frames="<<frames<<" margin_mm="<<margin*1000<<" outside="<<boundary<<"\n";
}
}
int main(int argc,char**argv)try{
    Shelf source;ok(source.load("../clips/Source.acm"),"motion source");
    double t=0.;
    for(int j=0;j<nclip();j++){
        if(argc>1&&std::atoi(argv[1])>0&&std::atoi(argv[1])!=j+1)continue;
        std::cerr<<"Start "<<j+1<<" at "<<t<<" "<<reel[j].title<<"\n";
        show(reel[j],j,source,std::getenv("TEST_SHOTS"));
        t+=reel[j].frameCount/60.;
    }
}catch(std::exception&e){std::cerr<<"film stopped "<<e.what()<<"\n";return 1;}
