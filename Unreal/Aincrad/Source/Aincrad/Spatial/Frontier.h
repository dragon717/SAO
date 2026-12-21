#pragma once
#include "Architecture.h"
#include "Geography.h"
namespace ain::frontier {
using namespace arch;
using land::axis;
inline double rand01(int i){
    unsigned a=unsigned(i)*747796405u+2891336453u;
    a=((a>>((a>>28)+4))^a)*277803737u;
    return ((a>>22)^a)/4294967296.;
}
// Clip paint to the actual terrain faces. This preserves every change in
// crossfall at section seams and at the diagonal of each ground quad.
inline void stripe(World& w,const Tri& t,double a,double b,double c,double width,double tone){
    struct Point { V p; double d; };
    Point p[8]={{t.a,a},{t.b,b},{t.c,c}},q[8];
    int n=3;
    for(int s:{1,-1}){
        int m=0;
        for(int i=0;i<n;i++){
            auto u=p[i],v=p[(i+1)%n];
            bool in=u.d*s<=width;
            if(in)q[m++]=u;
            if(in!=(v.d*s<=width)){
                double d=s*width;
                q[m++]={u.p+(v.p-u.p)*((d-u.d)/(v.d-u.d)),d};
            }
        }
        n=m;std::copy(q,q+m,p);
    }
    V lift=up*.014;
    for(int j=2;j<n;j++)w.tri(p[0].p+lift,p[j-1].p+lift,p[j].p+lift,tone);
}
inline void buildVerge(World& w){
    size_t id=0;
    while(id<w.parts.size()&&w.parts[id].name!="F01.Terrain")++id;
    if(id==w.parts.size())return;
    w.begin("F01.Wainway",1);
    const auto& ground=w.parts[id].tris;
    std::array<std::vector<const Tri*>,600> bins;
    auto bin=[](double y){return int((y+4500)/16);};
    for(const auto& t:ground){
        V p=(t.a+t.b+t.c)/3.;
        double x=p.x-axis(p.y);
        if(std::abs(x)>125)continue;
        for(int i=bin(std::min({t.a.y,t.b.y,t.c.y}));i<=bin(std::max({t.a.y,t.b.y,t.c.y}));i++)bins[i].push_back(&t);
        if(p.y<-4450||p.y>3890)continue;
        if(t.tone>.52){
            for(double track:{.92,2.43,5.60}){
                auto d=[&](V v){return std::abs(v.x-axis(v.y))-track-(track>4?.24:.44)*std::sin(.079*v.y+x/std::max(1.,std::abs(x)))-.17*std::sin(.19*v.y);};
                double r=rand01(int(p.y/41)+int(track*113)+int(x>0));
                if(track>4||r>.26)stripe(w,t,d(t.a),d(t.b),d(t.c),track>4?.58+.34*r:.042+.064*r,track>4?.44:.373+.054*r);
            }
        }else if(std::abs(x)>18&&std::abs(x)<78&&(p.y<-3010||(p.y>-1870&&p.y<-520)||p.y>3030)){
            int plot=int((p.y+4500)/137)+(x>0?31:0);
            if(rand01(plot)<.40)continue;
            double slope=.38+.54*rand01(plot+17);
            auto d=[&](V v){return v.x+(plot%2?slope:-slope)*v.y;};
            double a=d(t.a),b=d(t.b),c=d(t.c);
            for(double k=std::floor(std::min({a,b,c})/4)*4;k<=std::max({a,b,c})+2;k+=4)
                stripe(w,t,a-k,b-k,c-k,1.43,plot%3?.53:.63);
        }
    }
    auto at=[&](double y,double offset){
        double x=axis(y)+offset;
        for(auto t:bins[bin(y)]){
            V u=t->b-t->a,v=t->c-t->a,r=V{x,y,0}-t->a;
            double det=cross(u,v).z,a=cross(r,v).z/det,b=cross(u,r).z/det;
            if(a>=-1e-7&&b>=-1e-7&&a+b<=1.0000001)return t->a+u*a+v*b;
        }
        return V{x,y,land::field(x,y)};
    };
    w.begin("F01.Supply",1);
    auto rock=[&](V p,double r,int seed){
        auto rim=[&](int j){
            j%=6;
            V v=spoke(seed+j*pi/3);
            return p+V{v.x,v.y*.73,.17+.44*rand01(seed+j)}*r;
        };
        V crown=p+V{.17,.11,.81}*r;
        for(int j=0;j<6;j++){
            V a=rim(j),b=rim(j+1);
            w.tri(a,b,crown,.70+.09*rand01(seed+27*j));
            w.quad(a-up*(1.15*r),b-up*(1.15*r),b,a,.71);
        }
    };
    // A timber lean-to, a rack of barrels and a spare wheel on the gable.
    // Posts individually socket into the ground below a common eaves line.
    constexpr int stops[]={-4383,-4108,-3678,-3174,-2725,-2525,-2182,-1464,-758,-381,285,926,1750,2487,3391,3782};
    for(int stop:stops){
        int side=stop%2?-1:1;
        if(stop>-2800&&stop<-2000)side=-1;
        double y=stop;
        V p=at(y,side*10.3);
        for(int s:{-1,1})for(int j:{-1,1}){
            V a=at(y+j*2.1,p.x+s*1.45-axis(y+j*2.1))-up*.34;
            V b=p+east*(s*1.45)+north*(j*2.1)+up*(2.9-s*side*.42);
            w.beam(a,b,.205,.205,.22);
            w.beam(b-up*.61,b+north*(-j*.62),.125,.15,.26);
        }
        for(int i=-4;i<=4;i++){
            V a=p+north*(i*.54)+up*2.9;
            V d=east*1.93-up*(.56*side);
            w.beam(a-d,a+d,.546,.137,i%2?(stop%3?.854:.24):.93);
        }
        for(int j:{-1,1}){
            V a=p+east*(side*1.45)+north*(j*2.1);
            w.beam(a+up*.56,a-north*(j*2.1)+up*1.98,.14,.12,.23);
        }
        for(int i=-2;i<=2-std::abs(stop%3);i++){
            V a=at(y+i*.76,p.x+side*.53-axis(y+i*.76))-up*.09;
            w.cylinder(a,.306,.369,.57,9,.248);
            w.cylinder(a+up*.57,.369,.31,.47,9,.24);
            for(double h:{.19,.82})w.cylinder(a+up*h,.35,.35,.062,9,.83);
        }
        V hub=p-east*(1.45*side)-north*2.34+up*1.07;
        w.beam(hub+north*.27,hub-north*.15,.17,.17,.22);
        band(w,hub,east,.61,.69,.112,0,2*pi,18,.24,0);
        for(int i=0;i<10;i++)w.beam(hub,hub+(east*std::cos(i*pi/5)+up*std::sin(i*pi/5))*.632,.053,.066,.23);
    }
    for(int side:{-1,1}){
        double y=-4410+side*19;
        for(int i=1;y<3860;i++){
            int k=i*109+side*819;
            y+=19+rand01(k)*39;
            bool lake=y>-2900&&y<-2090;
            if(side>0&&std::abs(y+2510)<24)continue;
            bool reserved=false;
            for(int stop:stops)if(y>stop-17&&y<stop+8)reserved=true;
            if(reserved)continue;
            if(rand01(k+1)<(lake?.86:.51)){
                for(int j=0;j<6;j++){
                    double r=.18+rand01(k+j+5)*(j<2?1.36:.38);
                    rock(at(y+rand01(k+j+36)*6,side*(6.1+r+rand01(k+j+13)*2)),r,k+j);
                }
            }else{
                V last{};
                for(int j=0;j<4+i%4;j++){
                    V p=at(y+j*2.38,side*(6.62+.25*rand01(k+j)));
                    w.box(p+up*.48,{.149,.149,1.38},.21,k*.01);
                    if(j)for(double h:{.43,.95})w.beam(last+up*h,p+up*h,.085,.128,.24);
                    last=p;
                }
            }
            if(i%3==1&&!lake){
                V p=at(y-4,side*6.83);
                w.box(p+up*1.14,{.18,.18,2.7},.21);
                for(int s:{1,-1}){
                    V a=p+north*(s*.132)+up*(2.03+s*.2);
                    w.box(a,{1.25,.094,.29},.25);
                    for(int face:{-1,1}){
                    V front=a+north*(face*.047);
                    w.beam(front-east*(s*.37),front+east*(s*.31),.04,.045,.93);
                    for(int j:{-1,1})w.beam(front+east*(s*.31),front+east*(s*.16)+up*(j*.081),.04,.045,.93);
                    }
                }
            }
            if(!lake&&i%4==2){
                for(int j=0;j<2+i%3;j++){
                    V p=at(y+3*j,side*(11.+rand01(k+j)*3));
                    double r=1.12+rand01(k+31+j)*.56;
                    auto& part=w.parts.back();
                    const auto first=part.tris.size();
                    w.cylinder(p-up*.46,r,r*.87,1.95,9,.61,k);
                    w.cylinder(p+up*1.49,r*.87,.17,1.12,9,.64,k);
                    w.cylinder(p+up*2.57,.09,.075,.45,6,.23);
                    // Retain the original collision hull. Replace only its paint when baking Plants.
                    part.plant(first,p,2.32+.54*rand01(k+72+j),k*.31+j*2.4,3);
                }
            }
        }
    }
    w.begin("F01.FrontierGrass",1);
    for(int side:{-1,1}){
        for(int j=0;j<8050;j++){
            int k=j*37+side*971;
            double y=-4430+8290*rand01(k),d=5.85+rand01(k+1)*rand01(k+2)*6;
            if(j%4==0)y=-2830+690*rand01(k+3);
            if(side>0&&std::abs(y+2510)<4)continue;
            // Let low growth cross the verge in drifts, leaving both wheel tracks clear.
            d+=.36*std::sin(y*.37+side)+.24*std::cos(y*.91);
            if(rand01(k+6)<.37)d-=.72*rand01(k+7);
            V p=at(y,side*d)-up*.025;
            auto& part=w.parts.back();size_t first=part.tris.size();
            double h=(.19+.47*rand01(k+4))*std::clamp((d-4.3)*.61,.23,1.);
            V v=spoke(k)*(.38*h);
            w.tri(p-v,p+v,p+up*h,.56);
            part.plant(first,p,h,k*.31,2);
        }
    }
}
}
