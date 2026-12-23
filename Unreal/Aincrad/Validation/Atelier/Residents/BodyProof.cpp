#include "Bind.h"
#include "Expression.h"
#include <iomanip>
#include <sstream>
using namespace study;
namespace {
struct Suit {
    const Paired& actor;
    explicit Suit(const Paired& input):actor(input){}
    void make(Geometry& mesh)const{
        actor.head.add(mesh);
        const size_t bodyIndex=mesh.points.size();
        actor.body.add(mesh,false,.625f);
        // Weld only display copies of coincident shoulder rim vertices before
        // smoothing the fitting fabric. Keep the two source parts independent.
        std::map<std::array<float,3>,I> junction;
        for(I i=0;i<bodyIndex;++i){
            const auto& v=mesh.points[i];
            junction[{v.x,v.y,v.z}]=i;
        }
        vector<I> remap(mesh.points.size());
        std::iota(remap.begin(),remap.end(),0u);
        int joined=0;
        for(I i=I(bodyIndex);i<mesh.points.size();++i){
            const auto& v=mesh.points[i];
            auto it=junction.find({v.x,v.y,v.z});
            if(it==junction.end())continue;
            remap[i]=it->second;++joined;
        }
        ensure(joined==92,"fitting layer seam");
        for(auto& index:mesh.indices)index=remap[index];
        const double h=neutral::cast[actor.number].height;
        const double upper=actor.body.pivot("upperarm_r").z;
        const double top=actor.body.pivot("neck_01").z+.009;
        // A detachable, neutral long-sleeved fitting layer, from the neck
        // to the soles. Front and back are smoothed across the center line.
        // It is calculated only for the screenshot. No skin or joint is cut.
        for(size_t i=0;i<mesh.points.size();++i){
            auto& v=mesh.points[i];
            V p{v.x,v.y,v.z},n{v.nx,v.ny,v.nz};
            const double x=std::abs(p.x);
            if(i<bodyIndex && p.z>top+.004)continue;
            const double finger=neutral::ramp(.336*h,.386*h,x)*neutral::ramp(upper-.13,upper-.04,p.z);
            const double sock=neutral::ramp(.106,.049,p.z);
            const double collar=neutral::bell(p.z,top-.005,.004);
            const double wrist=neutral::bell(x,.355*h,.008)*neutral::ramp(upper-.1,upper-.04,p.z);
            const double stretch=neutral::ramp(top+.004,top-.003,p.z);
            const double hem=neutral::bell(p.z,h*.421,.006);
            const double elastic=neutral::bell(p.z,h*.602,.014);
            const double knee=neutral::bell(p.z,h*.27,.017);
            const double mask=neutral::ramp(.034,.075,p.z);
            const double band=std::max({wrist,collar,hem});
            V q=p+n*((.0037+.0016*band+.0015*elastic)*stretch*(1.-.9*finger)*mask);
            const double chest=neutral::bell(p.z,h*.742,.087)*neutral::bell(x,.0,.119)*neutral::ramp(.009,.069,p.y);
            const double seat=neutral::bell(p.z,h*.512,.098)*neutral::bell(x,.0,.095);
            q.y+=chest*(.009+.013*neutral::bell(x,0.,.031));
            if(p.y>0)q.y+=seat*.009;
            else q.y-=seat*.009;
            double shorts=neutral::ramp(.405,.423,p.z/h)*neutral::ramp(.612,.591,p.z/h);
            float grey=float(.64-.19*shorts-.156*elastic-.069*knee-.094*sock-.165*band);
            v.tone=float(grey*stretch+(1.-stretch)*.81);
            v.x=float(q.x);v.y=float(q.y);v.z=float(q.z);
        }
        // Smooth the detachable layer, keeping the measured silhouette at
        // joints and extremities. It is never used for binding calculations.
        vector<V> sum(mesh.points.size());vector<int> degree(mesh.points.size());
        for(int pass=0;pass<7;++pass){
            std::fill(sum.begin(),sum.end(),V{});
            std::fill(degree.begin(),degree.end(),0);
            for(size_t j=0;j<mesh.indices.size();j+=3)for(int l=0;l<3;l++){
                auto a=mesh.indices[j+l],b=mesh.indices[j+(l+1)%3];
                auto& pt=mesh.points[b];sum[a]=sum[a]+V{pt.x,pt.y,pt.z};degree[a]++;
            }
            for(size_t k=0;k<mesh.points.size();k++){
                auto& a=mesh.points[k];if(!degree[k]||a.z>top+.005||std::abs(a.x)>.223||a.z<.36*h)continue;
                V d=sum[k]/degree[k]-V{a.x,a.y,a.z};
                double t=.335*neutral::ramp(.195,.089,std::abs(a.x));
                a.x+=float(t*d.x);a.z+=float(t*d.z);a.y+=float(t*d.y);
            }
        }
        Linework(mesh,actor).brows();
    }
};
}
int main(int argc,char** argv)try{
    if(argc!=3)return 1;
    constexpr int w=768,h=810;
    Renderer camera(w,h,2,1536);
    Path path=argv[2];std::filesystem::create_directories(path);
    Image sheet(2*w,2*(h+56)),tile(w,h);
    std::fill(sheet.pixels.begin(),sheet.pixels.end(),29);
    for(int i=0;i<8;++i){
        std::fill(sheet.pixels.begin(),sheet.pixels.end(),29);
        Paired a;a.blendSources(argv[1],i);a.refine();bindNeutral(a);
        Geometry model;Suit(a).make(model);
        const auto& entry=neutral::cast[i];
        for(int j=0;j<4;++j){
            double views[]={0.,38.,90.,180.};
            auto cam=orthographic({0,0,.915},2.105,views[j]);
            cam.floor=1;cam.radius=.066;
            camera.paint(model,cam,tile);
            int x=j%2*w,y=(j/2)*(h+56);
            sheet.insert(tile,x,y);
            string label=string(entry.code)+"   "+entry.name+"     "+std::to_string(int(views[j]))+"°";
            sheet.type(label,x+25,y+h+37,23,.89,.51,false,true);
            if(j==0)tile.png((path/(string(entry.code)+"-正面.png")).string());
        }
        sheet.png((path/(string(entry.code)+".png")).string());
    }
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
