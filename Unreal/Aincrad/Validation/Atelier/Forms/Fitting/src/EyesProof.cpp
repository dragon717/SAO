#include "FieldPortrait.h"
using namespace studioPhoto;
int main(int argc,char** argv){
    assert(argc==3);
    Portrait studio(argv[1]);
    std::string stem=argv[2];
    constexpr int width=748,height=498;
    Workshop camera(width,height,3,2048);
    Plate tile(width,height),line(2*width,2*height);
    for(int role:{0,1}){
        Traveler hero;
        assert(studio.read(role?"Traveler1":"Traveler0",hero));
        Traveler::SkinFrame f;
        assert(hero.sample(1,.1,{},0.,f));
        auto& b=f.pose;
        Camera cam;
        cam.span=.155;
        cam.shadowSpan=.54;cam.floor=0;
        cam.center=b.eyes+b.skull.z*.001;
        for(int k=0;k<4;++k){
            Person person;Model gear;Geometry g;
            f.expression[0]=k==2?1.:.072;
            f.expression[2]=k==1?.115:.045;
            f.expression[1]=0;
            f.focus(b.eyes+b.skull.world({k==1?.9:0.,3,k==1?.15:0.}));
            hero.draw(person.parts[Fabric],f,b,0.,0);
            Portrait::draw(g,person,role,gear);
            cam.eye=cam.center+b.skull.world({k==1?1.72:k==3?-.46:.0,3,k==1?.27:.012});
            cam.span=k==3?.264:.146;
            camera.paint(g,cam,tile);
            if(k==2 || k==3)tile.png(stem+(k==2?"-closed":"-three")+std::to_string(role)+".png");
            else line.insert(tile,k*width,role*height);
        }
    }
    line.png(stem+".png");
}
