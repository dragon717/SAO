#include "Atelier/UnpaintedHead.h"
#include "Atelier/Manes.h"
#include "Render.h"
#include <iostream>
using namespace ain;
using namespace ain::studio;
int main(int argc,char** argv){try{
    if(argc<2)return 1;
    int width=argc>=3?std::atoi(argv[2]):472;
    if(width<100 || width>2048)return 2;
    const int pass=argc>=4?std::atoi(argv[3]):0;
    const double mouth=argc>=5?std::atof(argv[4]):0;
    const double blink=argc>=6?std::atof(argv[5]):0;
    people::Cast cast;Person model;
    Geometry geom;
    int h=width*6/5;
    Renderer studio(width,h,2);
    Image plate(4*width,2*h),im(width,h);
    for(int sex:{0,1}){
        model.clear();geom.clear();
        BodyPose p;p.eyes={0,0,1.6};p.neck={0,-.073,1.465};p.head={0,-.069,1.519};p.waist={0,-.09,1.03};
        atelier::sculptHead(cast,model,p,sex,0,0,blink,0,0,mouth,true);
        geom.append(model.parts[Complexion],{},pass==2?207:-1);
        geom.append(model.parts[Eye],{},pass==2?207:-1);
        if(pass==1){atelier::mane(model.parts[Locks],p,sex,0,0,0,true);geom.append(model.parts[Locks]);}
        int k=0;
        for(double angle:{0.,pi*.25,pi*.5,pi}){
            Camera c;c.center=p.eyes+V{0,-.077,-.019};
            c.eye=c.center+V{std::sin(angle),std::cos(angle),.0};
            c.floor=0;c.span=.308;c.shadowSpan=.29;c.radius=.025;c.backdrop=.218;
            studio.paint(geom,c,im);plate.insert(im,width*k++,h*sex);
        }
        std::cerr<<"Head "<<sex<<"  "<<geom.indices.size()/3<<" triangles\n";
    }
    plate.png(argv[1]);
    return 0;
}catch(std::exception& e){std::cerr<<e.what()<<"\n";return 3;}}
