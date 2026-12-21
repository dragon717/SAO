#include "FieldPortrait.h"
using namespace studioPhoto;
// Mac rendering harness for the UE C++ runtime mesh. BGRA/RGBA is piped
// directly to the encoder. Keep the same poses as the in-game dressing room.
int main(int argc,char** argv){
    assert(argc==2);
    Portrait studio(argv[1]);
    constexpr int width=864,height=960;
    Workshop camera(width,height,2,1536);
    Plate tile(width,height),frame(width*2,height);
    Traveler actor[2];Person person[2];
    for(int j:{0,1}){
        assert(studio.read(j?"Traveler1":"Traveler0",actor[j]));
        person[j].wardrobe.enabled=true;
    }
    for(int f=0;f<360;f++){
        const double t=f/60.,turning=std::sin(2*pi*t/6.);
        for(int j:{0,1}){
            const double track=std::fmod(f+(j?106:43),203.)/203.;
            const double angle=turning*(j?-.54:.55)+(j?.035:-.035);
            auto& p=person[j];
            const V target={.55*std::sin(t*2.15+j*.09),2.65,1.50+.18*std::cos(t*1.54)};
            assert(studio.cast.player(p,actor[j],1,track,{},0.,t,false,Tool::Palm,1,&target));
            auto& b=p.pose;
            Model gear;Geometry g;
            for(int k:{0,1}){
                Weapon w;w.select(Tool::Sword,k,b.eyes,Y);w.holster();
                w.form=playerBlade(j,k==0);
                SwordHarness(b,0).draw(gear,w);
            }
            Portrait::draw(g,p,j,gear);
            Camera cam;cam.center=b.eyes-Z*(.011+.014*turning*turning);
            cam.eye=cam.center+heading(angle)*2.1+Z*.025;
            cam.light=j?-.56:.56;cam.span=.261+.081*turning*turning;cam.shadowSpan=.63;
            cam.floor=0;cam.backdrop=.43;
            camera.paint(g,cam,tile);frame.insert(tile,j*width,0);
        }
        frame.rectangle(width-1,0,2,height,0x30363f);
        auto n=frame.pixels.size();
        if(std::fwrite(frame.pixels.data(),1,n,stdout)!=n)return 2;
    }
}
