#include "FieldPortrait.h"
#include "People/TownLife.h"
using namespace studioPhoto;
namespace residents=ain::people::town;
int main(int argc,char** argv){
    assert(argc==3);Portrait studio(argv[1]);
    constexpr int width=454,height=635;
    Workshop camera(width,height,2,1536);Plate tile(width,height),all(width*4,height*2);
    std::string prefix=argv[2];
    for(int row:{0,1}){
        Traveler source;assert(studio.read(row?"Traveler0":"Traveler1",source));
        residents::FaceBase face;assert(face.take(source));
        for(int i=0;i<4;++i){
            int number=i+4*row;
            auto id=residents::Local(number);
            const double yaw=i%2==0?-.029:.039;
            double t=1.43+.367*i;
            auto p=studio.cast.clips.sample(Motion::Idle,.41,{},0.,residents::height(id),false);
            residents::stature(p,id,yaw,t);
            Person person;Model props;
            auto& mesh=person.parts[Fabric];
            residents::Life(studio.cast,person,face,id,p,t,true).play(Motion::Idle,p.eyes+Y*1.77);
            Geometry g;Portrait::draw(g,person,1-row,props);
            Camera cam;cam.span=1.112;cam.shadowSpan=1.19;cam.center=p.eyes-Z*.32;
            if(id==residents::Local::Courier)cam.center=cam.center+X*.105;
            if(id==residents::Local::Bard)cam.center=cam.center-X*.07;
            cam.eye=cam.center+V{-.24,2.8,.207};cam.floor=0;
            camera.paint(g,cam,tile);
            all.insert(tile,i*width,row*height);
            std::cout<<number<<" "<<face.points.size()<<" head vertices, "<<mesh.indices.size()/3<<" triangles\n";
        }
    }
    all.png(prefix+".png");
}
