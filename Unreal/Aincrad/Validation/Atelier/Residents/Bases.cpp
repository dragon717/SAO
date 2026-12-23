#include "Study.h"
using namespace study;
int main(int argc,char** argv){
    if(argc!=3)return 1;
    const char* names[]={"Aera","Ada","Tuya","Vivian","Bo","Kelvin","Aoi","Bruce"};
    constexpr int w=426,h=466;
    Renderer gpu(w,h,2,2048);Image tile(w,h),sheet(w*4,(h+52)*2);
    std::fill(sheet.pixels.begin(),sheet.pixels.end(),27);
    for(int i=0;i<8;++i){
        study::Part head;head.load(Path(argv[1])/(string(names[i])+"Head.mhs"));
        head.normals();auto c=head.eyes();Geometry mesh;head.add(mesh);
        V center=(c[0]+c[1])*.5;
        center.y-=.068;
        center.z-=.014;
        gpu.paint(mesh,orthographic(center,.29,0.),tile);
        sheet.insert(tile,(i%4)*w,(i/4)*(h+52));
        sheet.type(names[i],(i%4+.5)*w,(i/4)*(h+52)+h+32,21,.84,.77,true,true);
    }
    sheet.png(argv[2]);
}
