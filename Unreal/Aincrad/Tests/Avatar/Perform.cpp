#include "Play/Avatar.h"
#include "Load.h"
#include <cstdio>
using namespace ain;using namespace ain::play;
int main(){
    if(!setup())return 1;
    constexpr int W=1280,H=1024;
    std::vector<unsigned char> rgb(W*H*3,226);
    std::vector<double> depth(W*H,100);
    for(int i=0;i<12;i++){
        double seconds[]={0.,19.874,8.433,5.63,1.3,2.3,0.,.49,.1,.28,.52,.7};
        double strength=i==2||i==3?1.:0.;
        double speed=i<6?0.:i<8?1.6:3.9;
        double facing=i<4?pi:i<6?pi-.37:i<8?1.27:1.78;
        Model model;avatar::draw(model,{},facing,0,0,0,Tool::Palm,right,seconds[i],strength,speed);
        const auto& mesh=model.w.parts.back().tris;
        V center{0,0,.94};
        if(i<4){
            V sum{};int count=0;
            for(auto& f:mesh)if(int(f.tone)>=147){sum=sum+f.a;count++;}
            center=sum/double(count);center.z-=.012;
        }
        double scale=i<4?1130.:166.;
        int x0=320*(i%4),y0=340*(i/4);
        auto project=[&](V v){v=v-center;return V{160+v.x*scale,170-v.z*scale,v.y};};
        for(auto& f:mesh){
            V a=project(f.a),b=project(f.b),c=project(f.c);
            V n=unit(cross(f.b-f.a,f.c-f.a));
            auto p=avatar::material(int(f.tone));
            double light=.5+.58*std::abs(dot(n,unit({-.4,-.75,.64})));
            double area=cross(b-a,c-a).z;if(std::abs(area)<1e-8)continue;
            for(int y=std::max(0,int(std::min({a.y,b.y,c.y})));y<=std::min(339,int(std::max({a.y,b.y,c.y})));y++)
            for(int x=std::max(0,int(std::min({a.x,b.x,c.x})));x<=std::min(319,int(std::max({a.x,b.x,c.x})));x++){
                V q{x+.5,y+.5,0};
                double u=cross(q-a,c-a).z/area,v=cross(b-a,q-a).z/area;
                if(u<0||v<0||u+v>1)continue;
                double z=a.z+(b.z-a.z)*u+(c.z-a.z)*v;int k=(y+y0)*W+x+x0;
                if(z>=depth[k])continue;
                depth[k]=z;
                for(double channel:{p.r,p.g,p.b}){rgb[k*3]=uint8_t(255*sqrt(sat(light*channel)));break;}
                rgb[k*3+1]=uint8_t(255*sqrt(sat(light*p.g)));rgb[k*3+2]=uint8_t(255*sqrt(sat(light*p.b)));
            }
        }
    }
    fwrite(rgb.data(),1,rgb.size(),stdout);
}
