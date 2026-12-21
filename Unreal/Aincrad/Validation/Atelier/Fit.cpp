#include "Setup.h"
using namespace ain;
using namespace ain::studio;
int main(int argc,char** argv){
 try{
    if(argc<2)return 1;
    int w=argc>2?std::atoi(argv[2]):468;
    int pass=argc>3?std::atoi(argv[3]):0;
    double open=argc>4?std::atof(argv[4]):.27;
    int m=argc>5?std::atoi(argv[5]):-1;
    double phase=argc>6?std::atof(argv[6]):.42;
    Cast rig;load(rig);Figure figure;Geometry geom;
    int h=w*19/10;
    Renderer studio(w,h,2);
    Image board(4*w,2*h),tile(w,h);
    for(int sex:{0,1}){
        Acting a;a.sex=sex;a.armored=pass==2;a.hair=pass>=1;
        a.pose=m<0?bindPose(sex,open):rig.clips.sample(Motion(m),phase,{},0,personScale(sex));
        figure.compose(rig,a);overview(figure);
        geom.clear();emit(geom,figure);
        int k=0;
        for(double angle:{0.,.25*pi,.5*pi,pi}){
            Camera camera;camera.center=Z*.925;camera.eye=camera.center+heading(angle)*5.+Z*.089;
            camera.span=2.051;camera.floor=1;camera.light=-.72;
            studio.paint(geom,camera,tile);board.insert(tile,k++*w,sex*h);
        }
    }
    board.png(argv[1]);return 0;
 }catch(std::exception& e){std::cerr<<e.what()<<"\n";return 4;}
}
