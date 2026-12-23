#include "Studio.h"
#include "Neutral.h"
#include <filesystem>
int main(int argc,char** argv){
    if(argc!=2)return 1;
    int w=398,h=400;
    std::filesystem::create_directories(argv[1]);
    const std::string out=argv[1];
    for(int row:{0,1}){
        auto raw=get(row?'k':'a','d');
        Renderer r(w,h,2,1536);Image plate(w*4,2*(h+47)),tile(w,h);
        std::fill(plate.pixels.begin(),plate.pixels.end(),27);
        for(int j=0;j<4;++j){
            const int id=4*row+j;const auto& card=neutral::cast[id];auto g=raw;
            for(auto& p:g.points){
                auto a=neutral::form(id,{-p.x,-p.y,p.z});
                p.x=float(-a.x);p.y=float(-a.y);p.z=float(a.z);
            }
            for(int k:{0,1}){
                Camera c;c.center={0,.015,card.height-.112};
                c.eye=c.center+(k?V{2.7,0.,0.}:V{0.,-2.7,0.});c.span=.331;
                c.floor=0;c.shadowSpan=.32;c.light=-.57;c.radius=.019;
                r.paint(g,c,tile);
                plate.insert(tile,j*w,k*(h+47));
                plate.type(std::string(card.code)+"   "+card.name+(k?"    侧面":"    正面"),w*(j+.5),k*(h+47)+h+30,20,.85,.9,true);
            }
        }
        plate.png(out+(row?"/男组-头部初检.png":"/女组-头部初检.png"));
    }
}
