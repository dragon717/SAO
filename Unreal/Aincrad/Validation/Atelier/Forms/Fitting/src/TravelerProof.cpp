#include "FieldPortrait.h"
#include "Play/PlayerLook.h"
using namespace studioPhoto;

int main(int argc,char** argv){
    assert(argc==3);
    Portrait studio(argv[1]);
    std::string stem=argv[2];
    constexpr int width=470,height=656;
    Workshop camera(width,height,2,2048);
    Plate tile(width,height),line(3*width,2*height);
    for(int role:{0,1}){
        Traveler hero;
        assert(studio.read(role?"Traveler1":"Traveler0",hero));
        assert(int(hero.info.role)==role);
        for(unsigned take=1;take<=61;++take)for(int i=0;i<=60;++i){
            Traveler::SkinFrame frame;
            assert(hero.sample(take,i/60.,{},.11,frame));
            assert(valid(frame.pose.chest)&&valid(frame.pose.skull));
        }
        for(int layer:{0,1,2}){
            Person person;
            auto pick=PlayerLook::decode(3*role+layer);
            person.wardrobe.enabled=true;person.wardrobe.kit.layer=pick.layer;
            for(int frame=0;frame<=17;++frame)
                assert(studio.cast.player(person,hero,1,frame/203.,{},0.,frame/60.,false));
            const auto& p=person.pose;
            std::cout<<"actor="<<role<<" layer="<<layer<<" height="<<p.crown.z
                     <<" mesh="<<person.parts[Fabric].indices.size()/3<<"\n";
            Model gear;
            for(int side:{0,1}){
                Weapon blade;blade.select(Tool::Sword,side,p.eyes,Y);blade.holster();
                blade.form=playerBlade(role,side==0);
                SwordHarness(p,layer).draw(gear,blade);
            }
            Geometry g;
            Portrait::draw(g,person,role,gear);
            Camera cam;cam.span=1.81;cam.center=Z*.79;cam.eye=cam.center+V{1.85,5.,.28};
            camera.paint(g,cam,tile);line.insert(tile,layer*width,role*height);
            if(layer!=2)continue;
            Plate views(3*width,height);
            for(int shot=0;shot<3;++shot){
                Camera view=cam;
                if(shot==0){view.center=p.eyes-Z*.05;view.span=.51;view.eye=view.center+V{1.14,4,.16};}
                else view.eye=view.center+(shot==1?V{4.2,.16,.05}:V{1.45,-5.,.56});
                camera.paint(g,view,tile);views.insert(tile,shot*width,0);
            }
            views.png(stem+"-views"+std::to_string(role)+".png");
        }
    }
    line.png(stem+"-six.png");
}
