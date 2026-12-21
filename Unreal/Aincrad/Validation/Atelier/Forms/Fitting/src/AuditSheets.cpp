#include "Director.h"
#include <filesystem>
using namespace rehearsal;
int main(int argc,char**argv)try{
    const int w=246,h=272;
    const int cols=9,rows=4;
    Duo cast;
    Workshop stage(w,h,2,1536);
    Plate image(w,h);
    string folder=std::getenv("SHEETS")?std::getenv("SHEETS"):"../verify/motion";
    std::filesystem::create_directories(folder);
    for(int arg=1;arg<argc;arg++){
        int id=std::atoi(argv[arg]);ok(id>0&&id<62,"take");
        auto& descriptor=score[id-1];
        Lens lenses[]={cast.camera(id,double(w)/h),cast.camera(id,double(w)/h,true)};
        int n=descriptor.frames;
        Plate sheet(w*cols+(cols-1)*3,rows*(h+3)+78);
        sheet.rectangle(0,0,sheet.width,sheet.height,0x111821);
        sheet.type(digits(id)+"    "+descriptor.title,21,32,23,0xead7ae,.651,false,true);
        sheet.type("桐人  /  亚丝娜     ·     同相位双视角     ·     60 帧每秒",sheet.width-546,31,18,0xbdced8,.35);
        cast.reset();int start=0,col=0;
        for(double q:phases(id)){
            int f=int(std::lround(q*(n-1)));
            int frameStart=(w+3)*col;
            sheet.type("F "+std::to_string(f),frameStart+w/2.,61,16,0x98a7b7,.6,true);
            for(int j:{0,1}){
                for(int tick=start;tick<f;++tick)cast.pose(j,id,tick,j?2:1);
                auto a=cast.bank(j).read(id,double(f)/(n-1));
                auto& geo=cast.pose(j,id,f);
                for(int eye:{0,1}){
                    if(eye&&rollTake(id)){
                        // Alternate diagnostic view removes only the hair occluder.
                        auto& model=cast.performer(j).actor.asset;
                        size_t end=0;
                        for(size_t k=0;k<geo.indices.size();k+=3){
                            unsigned v=geo.indices[k];if(v>=model.hairBegin&&v<model.raw.points.size())continue;
                            for(int slot=0;slot<3;++slot)geo.indices[end++]=geo.indices[k+slot];
                        }
                        geo.indices.resize(end);
                    }
                    stage.paint(geo,lenses[eye].frame(a),image);
                    sheet.insert(image,frameStart,74+(eye*2+j)*(h+3));
                }
            }
            ++col;start=f+1;
        }
        sheet.png(folder+"/"+digits(id)+".png");
        std::cerr<<"render "<<id<<" "<<descriptor.title<<"  "<<lenses[0].span<<" / "<<lenses[1].span<<"\n";
    }
}catch(std::exception&e){std::cerr<<"sheet error "<<e.what()<<"\n";return 1;}
