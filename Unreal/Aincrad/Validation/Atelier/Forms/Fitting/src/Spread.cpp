#include "Costume.h"
#include "Colour.h"
using namespace rehearsal;
using namespace ain::studio;
int main(int argc,char**argv)try{
    if(argc<4)return 1;
    Shelf library;ok(library.load("../clips/Source.acm"),"source");
    constexpr int W=630,H=846,gap=6,pad=60,roof=144;
    std::vector<std::unique_ptr<Clad>> cast;
    for(bool lady:{false,true})for(int j=0;j<3;j++)cast.push_back(std::make_unique<Clad>(lady,Layer(j)));
    Workshop renderer(W,H,2,3072);
    Plate image(W,H),page(pad*2+3*W+gap*2,roof+H*2+gap+65);
    int take=std::stoi(argv[1]);double turn=std::stod(argv[2]),moment=argc>4?std::stod(argv[4]):.091;
    bool test=take!=1;
    int n=score[take-1].frames;
    int tick=int(std::lround(moment*(n-1)));
    page.rectangle(0,0,page.width,page.height,0x10171f);
    page.type("艾恩葛朗特    /    服装与护甲",pad,58,32,0xede6d7,1.7,false,true);
    page.type(test?score[take-1].title:"双人试装",page.width-244,55,25,0xe4dfd7,2.);
    page.type(test?"动作对照":"正背检查",page.width-110,55,14,0x9db1c1,1.);
    std::array<const char*,3> tags={"便装","绗缝软甲","分片硬甲"};
    std::array<const char*,3> sub={"四片裁剪  /  活动下摆","软垫  /  皮带  /  渐进限位","胸背甲  /  浮动肩片  /  关节止挡"};
    for(int j=0;j<3;j++){
        int x=pad+j*(W+gap);
        page.rectangle(x,94,3,30,0xba9660);
        page.type(tags[j],x+17,119,24,0xeee8e1,1.,false,true);
        page.type(sub[j],x+157,119,18,0x9fb1c1,.49);
    }
    for(int j=0;j<6;j++){
        int x=pad+(j%3)*(W+gap),y=roof+(j/3)*(H+gap);
        auto& c=*cast[j];
        Scene scene;
        for(int f=0;f<=tick;f++){
            scene=animate(c.actor.asset,library,take,f/double(n-1));
            if(f<tick&&!c.actor.asset.rest.female)c.suit.step(scene,1./60.);
            else c.simulate(scene,1./60.,true);
        }
        auto cam=framing(scene,turn,take==32?2.31:take==34?1.774:take==13?2.53:1.805);
        cam.center=scene.track+Z*(take==32?1.037:take==34?.714:take==13?1.045:.784);
        if(take==34)cam.center.y+=.199;
        cam.eye=cam.center+heading(turn*deg)*4.+Z*.371;cam.light=-.749;cam.stageSize=1.6;cam.base=scene.track;
        auto& f=c.show(scene);
        renderer.paint(f,cam,image);
        page.insert(image,x,y);
        page.type(j<3?"桐人":"亚丝娜",x+24,y+44,20,0xd3dce2,.6,false,true);
        if(take==32||take==34){
            auto& p=scene.rig;
            double angle=(take==32?elevation(p,1):p.legs[1].chain.flexion())/deg;
            string line=take==32?"肩上举  ":"膝屈曲  ";
            line+=std::to_string(int(std::lround(angle)))+"°";
            page.type(line,x+W-168,y+45,21,0xf1e5ca,1.,false,true);
        }
    }
    page.type("试装记录     /     两人共用动作相位，分别按骨长求解",pad,page.height-24,17,0x8da4b5,.8);
    page.type("C++     ·     Metal     /     60 Hz",page.width-pad-248,page.height-24,17,0x8da4b5,.69);
    page.png(argv[3]);
}catch(std::exception&e){std::cerr<<e.what()<<"\n";return 2;}
