#include "GreyGroom.h"
#include <iomanip>
#include <sstream>
using namespace study;
namespace {
V position(const Geometry::Point& p){return {p.x,p.y,p.z};}
// Intersect actual triangles with a sagittal plane. No silhouette image or
// estimated skull ellipse is used for this diagnostic.
void section(const Geometry& mesh,size_t start,size_t end,V center,double xcut,double span,Image& tile,unsigned char value){
    auto project=[&](V p){
        return V{(p.y-center.y)*tile.height/span+.5*tile.width,
                 .5*tile.height-(p.z-center.z)*tile.height/span,0.};
    };
    auto draw=[&](V a,V b){
        const int n=int(length(b-a)*2.)+1;
        for(int i=0;i<=n;i++){
            V p=a+(b-a)*(double(i)/n);int x=int(p.x),y=int(p.y);
            if(x>0&&x<tile.width-1&&y>0&&y<tile.height-1)
                for(int dx:{0,1})for(int dy:{0,1}){
                    auto& c=tile.pixels[(y+dy)*tile.width+x+dx];c=std::max(value,c);
                }
        }
    };
    for(size_t t=start;t+2<end;t+=3){
        V q[3];int n=0;
        for(int k=0;k<3;++k){
            V a=position(mesh.points[mesh.indices[t+k]]),b=position(mesh.points[mesh.indices[t+(k+1)%3]]);
            if((a.x<xcut)==(b.x<xcut))continue;
            q[n++]=project(a+(b-a)*((xcut-a.x)/(b.x-a.x)));
        }
        if(n==2)draw(q[0],q[1]);
    }
}
std::string digits(double x){
    std::ostringstream s;s<<std::fixed<<std::setprecision(6)<<x;return s.str();
}
}
int main(int argc,char** argv)try{
    if(argc!=3)return 2;
    const Path folder=argv[2];std::filesystem::create_directories(folder/"绑定");
    constexpr int w=576,h=492;
    Renderer camera(w,h,2,2048);Image tile(w,h),board(w*3,2*(h+94)+58);
    std::ofstream metrics(folder/"绑定"/"发根复测.csv");
    metrics<<"角色,发束,起点最大误差mm,首环最远离面mm\n";
    for(int i=0;i<8;++i){
        const auto& meta=neutral::cast[i];
        Paired actor;actor.blendSources(argv[1],i);actor.refine();
        Geometry g;actor.head.add(g);Linework(g,actor).brows();
        auto start=g.indices.size();
        Groom hair(g,actor);hair.make();
        const auto& scalp=hair.skin;
        auto error=scalp.report(g,(folder/"绑定"/(string(meta.code)+".csv")).string());
        double close0=0.;
        for(auto& tip:scalp.roots){
            for(I k=1;k<=tip.ring;++k){
                auto point0=scalp.local(position(g.points[tip.vertex+k]));
                const auto hit=scalp.project(point0);
                close0=std::max(close0,length(point0-hit.p)*hair.s);
            }
        }
        metrics<<meta.code<<","<<scalp.roots.size()<<","<<digits(error)<<","<<digits(close0)<<"\n";
        if(i%2==0){
            std::fill(board.pixels.begin(),board.pixels.end(),28);
            board.type("真实网格纵切面   ·   白线是头皮，灰线是发束截面。右侧朝面部。",20,36,21,.85);
        }
        auto base=58+(i%2)*(h+94);
        board.type(string(meta.code)+"   "+meta.name,20,base+35,25,.94,1,false,true);
        board.type("发根最大误差  "+digits(error)+" mm       首圈最大离面  "+digits(close0)+" mm",520,base+35,20,.79);
        auto center=actor.center+V{.0,-.068,.018}*hair.s;
        camera.paint(g,orthographic(center,.267*hair.s,90.),tile);board.insert(tile,0,base+50);
        std::fill(tile.pixels.begin(),tile.pixels.end(),17);
        double slice=actor.center.x+.0145*hair.s;
        section(g,0,start,center,slice,.267*hair.s,tile,254);
        section(g,start,g.indices.size(),center,slice,.267*hair.s,tile,124);
        board.insert(tile,w,base+50);
        V focus=actor.center+V{0.,.003,.058}*hair.s;
        camera.paint(g,orthographic(focus,.132*hair.s,26.),tile);board.insert(tile,w*2,base+50);
        if(i%2)board.png((folder/(string(neutral::cast[i-1].code)+"-"+meta.code+".png")).string());
    }
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
