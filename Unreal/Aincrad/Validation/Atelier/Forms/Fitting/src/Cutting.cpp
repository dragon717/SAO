#include "Costume.h"
#include "Colour.h"
#include "CutFile.h"
using namespace rehearsal;
int main(int argc,char**argv)try{
    if(argc!=4){std::cerr<<"Cutting filename.cut Kirito|Asuna imagePrefix\n";return 1;}
    bool lady=string(argv[2])=="Asuna";ok(lady||string(argv[2])=="Kirito","actor key");
    Shelf shelf;ok(shelf.load("../clips/Source.acm"),"reference");
    auto cut=suit::readCut(argv[1],lady);
    Clad original(lady,Layer::Cloth),altered(lady,Layer::Cloth);
    ok(altered.suit.cloth.cut(cut),"new cut");
    string file=argv[3],name=lady?"亚丝娜":"桐人";
    Workshop view(520,744,2,2048);
    Plate img(520,744),result(1640,1660);result.rectangle(0,0,1640,1660,0x10171f);
    result.type(name+"     /     裁剪对照",34,53,32,0xefe6d1,1.,false,true);
    for(int j=0;j<2;j++){
        auto& c=j?altered:original;
        int tick=0;Scene s;
        auto& d=c.suit.cloth.pattern.cut;
        auto mm=[](double l){return std::to_string(int(std::lround(1000*l)));};
        int y=110+j*786;
        auto caption=string(j?"改版":"原版")+"     前长 "+mm(d.front)+" mm     后长 "+mm(d.back)+" mm     袖筒放量 "+mm(d.sleeveEase)+" mm";
        result.type(caption,36,y-13,21,0xe2e6ec,.59);
        for(int k=0;k<3;k++){
            int id=k==2?52:1;
            if(k==2){tick=0;c.reset();}
            int goal=k==2?106:23;
            for(;tick<=goal;tick++){
                s=animate(c.actor.asset,shelf,id,double(tick)/(score[id-1].frames-1));
                c.simulate(s);
            }
            auto cam=framing(s,k==0?24.:k==1?156.:61.,k==2?2.07:1.868);
            cam.base=s.track;
            auto& geo=k==1?c.actor.skin.result:c.show(s);
            view.paint(geo,cam,img);result.insert(img,34+526*k,y);
            if(k==0&&j){
                suit::PaperSheet sheet(file+".svg");sheet.draw(c.suit.cloth,name+"   /   改版    衣摆和袖片");
            }
            if(k==0&&!j){
                suit::PaperSheet sheet(file+"-base.svg");sheet.draw(c.suit.cloth,name+"   /   原版    衣摆和袖片");
            }
        }
        auto& fabric=c.suit.cloth;
        std::cout<<argv[2]<<" "<<(j?"new":"base")<<" "<<caption<<" seams="<<fabric.pattern.seams
            <<" cuff="<<fabric.sleeves[0][0].peakMotion<<" seam-mm="<<fabric.sleeves[0][0].seamGap*1000<<'\n';
    }
    result.png(file+".png");
}catch(std::exception&e){std::cerr<<e.what()<<'\n';return 1;}
