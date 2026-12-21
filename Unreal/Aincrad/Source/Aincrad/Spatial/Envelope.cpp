#include "Space.h"
namespace ain {
// The visual envelope narrows in shoulders. These are editable design
// measurements, not a surveyed section. Only the base diameter is textual.
double floorRadius(int i){
    struct Knot { int i; double r; };
    constexpr Knot section[]={{0,5000},{1,4982},{9,4730},{16,4620},{24,4340},{33,4220},
        {41,4040},{47,3660},{55,3500},{62,3230},{68,3110},{74,2700},{78,2470},
        {84,2180},{89,2000},{94,1750},{97,1480},{99,1190}};
    for(size_t k=1;k<sizeof(section)/sizeof(section[0]);k++){
        auto a=section[k-1],b=section[k];
        if(i<=b.i) return a.r+(b.r-a.r)*double(i-a.i)/(b.i-a.i);
    }
    return 1190;
}
namespace {
constexpr V up{0,0,1};
constexpr double turn=2*pi;
V radial(double a,double r,double z){return {r*std::cos(a),r*std::sin(a),z};}
using Profile=std::vector<std::pair<double,double>>;
// An annular, closed section. Profiles are drawn in (radius, elevation).
void spun(World& w,const Profile& rz,int n,double tone,double phase=0){
    for(int j=0;j<n;j++){
        double a=j*turn/n+phase,b=(j+1)*turn/n+phase;
        for(size_t k=0;k<rz.size();k++){
            auto p=rz[k],q=rz[(k+1)%rz.size()];
            w.quad(radial(a,p.first,p.second),radial(b,p.first,p.second),
                   radial(b,q.first,q.second),radial(a,q.first,q.second),tone);
        }
    }
}
void rim(World& w,double r,double z,double deep,double h,double t,int n=192){
    spun(w,{{r-deep,z},{r,z},{r,z+h},{r-deep,z+h}},n,t);
}
void arc(World& w,double r,double depth,double a0,double a1,double z,double h,double t,int n){
    for(int j=0;j<n;j++){
        double a=a0+(a1-a0)*j/n,b=a0+(a1-a0)*(j+1)/n;
        V p=radial(a,r,z),q=radial(b,r,z),u=radial(a,r-depth,z),v=radial(b,r-depth,z);
        V riseV=up*h;
        w.quad(p,q,q+riseV,p+riseV,t);
        w.quad(v,u,u+riseV,v+riseV,t);
        w.quad(u,v,q,p,t);
        w.quad(p+riseV,q+riseV,v+riseV,u+riseV,t);
        if(j==0)w.quad(u,p,p+riseV,u+riseV,t);
        if(j==n-1)w.quad(q,v,v+riseV,q+riseV,t);
    }
}
void walls(World& w){
    for(int i=0;i<100;i++){
        const auto& f=w.floors[i];double r=f.radius,z=f.z;
        std::string id="F"+std::string(i<9?"0":"")+std::to_string(i+1);
        if(i>=2){
            w.begin(id+".Plate",i+1);
            w.cylinder({0,0,z-(levelRise-100)},r-2,r,levelRise-100,192,.57);
        }
        if(i==99)break;
        w.begin(id+".Eave",i+1);
        double next=w.floors[i+1].radius;
        if(i>1){
            // Three separate depth planes keep sky slits legible at grazing incidence.
            double lip=22+14*std::sin(i*7.68);
            double deep=(i%5==0?68:35)+15*std::cos(i*1.73);
            spun(w,{{r-30,z-12},{r+lip,z-11},{r+lip+4,z+1},{r+lip-4,z+7},
                    {r-27,z+deep},{r-38,z+deep}},160,.36+.083*std::sin(i*8.13));
            double a=i*.57;
            for(int k=0;k<3;k++){
                double start=a+turn*k/3.;
                arc(w,next-38,27,start,start+1.69,z+13,88,.125+.041*std::cos(k*5.1+i),43);
            }
            if(i%3==0 || i%7==2)
                rim(w,next+13,z+79,58,21,.50,160);
        }
        // No continuous wall through the first and second floors.
        int count=(i<2?56:38);
        for(int j=0;j<count;j++){
            double a=(j+.5)*turn/count+.091*std::sin(i*.78);
            if(i<2 && std::abs(std::cos(a))<.148)continue;
            V p=radial(a,next-60,z);
            w.box(p+up*50,{84,14+14.*(j%4==0),101},.24,a);
        }
    }
    int j=0;
    for(int i:{6,15,25,34,44,53,60,69,72,81,89,95}){
        const auto& f=w.floors[i];
        double r=f.radius+44,z=f.z;
        double extent=(j%4==1?498:(j%3==0?298:191)),depth=j%3==0?221:125;
        w.begin("Shell.Girdle."+std::to_string(i+1),i+1);
        spun(w,{{r-143,z-47},{r+depth*.63,z-20},{r+depth,z+25},
                {r+depth-12,z+extent-38},{r+depth-46,z+extent},{r-164,z+extent}},192,.49+.076*std::sin(j*5.11));
        rim(w,r+depth+8,z+17,69,21,.65);
        rim(w,r+depth-6,z+extent-46,36,15,.27);
        if(j%2==1){
            int count=106;
            for(int k=0;k<count;k++){
                double a=turn*k/count;
                w.box(radial(a,r+depth-3,z+extent*.41),{12.,r*.032,37.},.164,a);
            }
        }
        // Offset meeting edges read as short overlaps, never as an external staircase.
        double origin=.41+j*1.21;
        for(int side:{0,1}){
            double a=origin+side*pi,angle=.63+.15*std::cos(j*5.03);
            arc(w,r+depth+16,78,a,a+angle,z+extent*.21,extent*.62,.515,22);
            for(int k=0;k<13;k++){
                double start=a+angle+k*.011;
                w.beam(radial(start,r+depth+16,z+extent*(.77-.043*k)),
                       radial(start+.011,r+depth+16,z+extent*(.727-.043*k)),19,26,.64);
            }
        }
        ++j;
    }
    w.begin("Shell.Overlaps",0);
    // The belt is continuous but not a stack of rings with identical lips.
    for(const auto& v:std::vector<std::array<double,5>>{
            {24,-2.64,-.15,290,363},{37,-3.43,-1.62,431,517},
            {50,-1.42,.24,484,368},{61,-3.66,-1.81,322,516},
            {69,-2.95,-.65,358,547},{78,-2.28,-.25,275,397},
            {31,.53,2.13,288,419},{53,1.15,3.63,346,408}}){
        const auto& f=w.floors[int(v[0])];
        double r=f.radius,z=f.z;
        arc(w,r+v[3],v[3]+145,v[1],v[2],z,v[4],.46,66);
        arc(w,r+v[3]+17,105,v[1],v[2],z+v[4]-48,50,.62,66);
        arc(w,r+v[3]-55,v[3]+65,v[1],v[2],z-61,62,.27,66);
        for(int k=0;k<17;k++){
            double a=v[1]+(v[2]-v[1])*(k+.5)/17.;
            w.beam(radial(a,r+v[3]-87,z-59),radial(a,r-107,z-310),34,47,.31);
        }
    }
}
void undercroft(World& w){
    w.begin("Basal.Drum",1);
    // The 10 km playable disc is distinct from the skirt and projecting spars.
    spun(w,{{4630,-700},{6280,-700},{6470,-590},{5740,-194},{5140,-17},{4982,-7},{4690,-75}},192,.39);
    spun(w,{{4500,-1730},{5720,-1670},{6160,-1430},{5570,-970},{5540,-689},{4630,-674}},144,.25);
    rim(w,6495,-686,389,97,.62);
    rim(w,6230,-767,460,77,.28);
    rim(w,5940,-1360,263,88,.52);
    rim(w,5200,-101,220,62,.47);
    for(int i=0;i<96;i++){
        double a=turn*i/96,b=turn*(i+1)/96;
        double tone=.38+.066*std::cos(i*17.);
        auto lap=[&](double inner,double outer,double z,double z2,double value){
            V p=radial(a+.001,inner,z),q=radial(a+.001,outer,z2),r=radial(b-.001,outer,z2),s=radial(b-.001,inner,z);
            w.quad(p,q,r,s,value);
            w.quad(s-up*47,r-up*47,q-up*47,p-up*47,value*.7);
            w.quad(q,q-up*47,r-up*47,r,value);
            w.quad(p,p-up*47,q-up*47,q,value*.69);
            w.quad(r,r-up*47,s-up*47,s,value*.69);
        };
        lap(5090,6670,-39,-610,tone);
        lap(5440,6350,-878,-1542,tone*.82);
        if(i%2==0) w.beam(radial(a,5170,-73),radial(a,6500,-534),37,47,.59);
        if(i%4==2) w.beam(radial(a,5980,-739),radial(a,5240,-1843),179,107,.24);
    }
    w.begin("Basal.Spokes",1);
    constexpr int count=12; // Test count. Distant views do not establish the hidden side.
    for(int j=0;j<count;j++){
        double a=-.085+turn*j/count;
        V d=radial(a,1,0),e=radial(a+pi/2,1,0);
        auto point=[&](double r,double z,double shift=0){return d*r+e*shift+up*z;};
        V tip=point(12380,-588);
        // Taper in plan and section; each arm is free at the far end.
        std::array<V,4> old;
        for(int k=0;k<5;++k){
            double radialStop[]={5660,6850,7660,12070,12940};
            double widths[]={386,303,136,68,35},bottom[]={-1490,-928,-738,-651,-602};
            double roof[]={-472,-503,-528,-528,-556};
            double r=radialStop[k],h=widths[k];
            std::array<V,4> now={point(r,bottom[k],-h),point(r,bottom[k],h),point(r,roof[k],h),point(r,roof[k],-h)};
            if(k==0) w.quad(now[3],now[2],now[1],now[0],.30);
            else for(int n=0;n<4;n++)
                w.quad(old[n],old[(n+1)%4],now[(n+1)%4],now[n],n==2?.62:.33);
            if(k==4)w.quad(now[0],now[1],now[2],now[3],.52);
            old=now;
        }
        w.beam(point(7020,-840),point(12160,-691),45,93,.22);
        for(int k=0;k<64;k++){
            double t=k/64.;
            w.box(point(7410+t*4590,-725+t*67),{28.,220-79*t,162-64*t},.31,a);
        }
        for(int sign:{-1,1}){
            w.beam(point(6280,-1404,sign*173),point(8080,-645,sign*56),112,141,.35);
            w.beam(point(11910,-606,sign*51),point(12380,-915),64,58,.47);
            w.beam(point(12380,-915),point(12708,-578,sign*32),56,48,.47);
        }
        // Open tracery under the spear seats. Keep a sliver of sky between
        // each descending curve and the arm's lower edge.
        for(int sign:{-1,1}){
            V last=point(11330.,-683.,sign*39.);
            for(int k=1;k<=16;k++){
                double sweep=k*pi/32;
                V next=point(11330.+1036*std::sin(sweep),-683.-362.*(1-std::cos(sweep)),sign*39.);
                w.beam(last,next,22,27,.443);
                if(k%4==2)w.beam(next,point(11330.+1036*std::sin(sweep),-635.,sign*39.),16,17,.55);
                last=next;
            }
        }
        double height=2250.+47.*std::sin(17.*j);
        w.cylinder(tip,175,155,112,8,.57);
        w.cylinder(tip+up*112,135,70,height-270,5,.66,a);
        w.cylinder(tip+up*(height-158),70,0,212,5,.83,a);
        w.cylinder(tip-up*402,53,93,403,8,.35);
        w.cylinder(tip-up*485,79,79,99,8,.59);
        int links=9+(j*3)%5;
        for(int k=0;k<links;k++){
            V p=tip-up*(493.+k*115);
            V axis=(k%2?e:d)*35;
            for(int sign:{-1,1}){
                V q=p+axis*sign;
                w.beam(q,q-up*104,20,19,.34);
                w.beam(p+up*13,q,20,19,.54);
                w.beam(q-up*104,p-up*128,19,19,.38);
            }
        }
        V end=tip-up*(493+links*115);
        w.cylinder(end-up*79,54,22,91,6,.52);
        w.cylinder(end-up*285,1,54,209,6,.34);
    }
}
void keel(World& w){
    w.begin("Rock.Hanging",0);
    constexpr int sides=217,rows=38;
    auto at=[](int i,int k){
        double a=turn*(i%sides)/sides, t=k/double(rows);
        // Offset strata yield a chipped, asymmetric hanging mass.
        double grain=std::cos(23*a+4*t)*.33+std::sin(53*a-3*t)*.17+std::cos(71*a+t)*.13;
        double ridge=std::sin(5*a+t*2.7)+.47*std::cos(8*a+t*2)+grain;
        double fall=std::pow(1.-t,.58)*(1.-.43*t*t);
        double r=fall*(5080+std::sin(pi*t)*740*ridge);
        double z=-1190-t*(5020+(1250*std::cos(2*a+.6)+550*std::sin(a+1.4)+705*grain)*(1-t*t));
        if(k==rows) z=-6210;
        return radial(a,r,z)+V{-t*t*1167.,t*480.,0};
    };
    for(int i=0;i<sides;i++){
        w.tri({0,0,-1230},at(i,0),at(i+1,0),.22);
        for(int k=0;k<rows;k++){
            auto a=at(i,k),b=at(i+1,k),c=at(i+1,k+1),d=at(i,k+1);
            w.quad(a,d,c,b,.22+.039*std::cos(i*2.31+k*1.57));
        }
    }
    for(int i=0;i<185;i++){
        V p=at(i*47,3+(i*31)%30);
        double h=255+1766*std::pow(.5+.5*std::sin(12.3*i),2);
        w.cylinder(p-up*h,6.,90+187.*std::abs(std::cos(i*2.16)),h+135,6,.25+.055*std::sin(i*13.));
    }
    // Strata break into separate, nearly vertical seams under the wide mass.
    for(int j=0;j<67;j++){
        double a=j*turn/67.;
        V p=at(j*71,23+j%13);
        double h=870+1275*std::pow((1.+std::cos(5.13*j))*.5,2);
        double r=100+171*std::abs(std::sin(j*7.63));
        w.cylinder(p-up*h,23+r*.16,r,h+331,7,.21+.039*std::sin(j*1.39),a);
    }
    for(int j=0;j<28;j++){
        double a=j*turn/28;
        double extent=96.+510.*std::pow(std::sin(5.1*j),2);
        V foot=radial(a,extent,-5350)+V{-1160,400,0};
        double h=1020+1430.*std::pow(.5+.5*std::cos(j*4.63),2)+442.*std::cos(2*a);
        double r=162+75*std::sin(3.76*j);
        V tip=foot-up*h;
        w.cylinder(tip,r*.34,r,h+317,6,.237+.04*std::cos(8.2*j),a);
        w.cylinder(tip-up*268,1,r*.52,332,5,.215);
        if(j%5==0){
            V p=tip-up*367;
            w.cylinder(p-up*162,16,71,155,5,.217);
        }
    }
    w.begin("Basal.Ribs",1);
    for(int i=0;i<19;i++){
        double a=i*turn/19-.085;
        V previous=radial(a,5620,-1176);
        int count=11;
        for(int k=1;k<=count;k++){
            double t=k/double(count);
            double r=5620.-2700*t*t+413*std::sin(pi*t);
            V next=radial(a+.133*t,r,-1176-t*(2770+581*std::sin(i*1.67)));
            w.beam(previous,next,235-107*t,447-283*t,.245+.043*std::cos(k*8.4));
            if(k%4==1) w.beam(previous,previous+(next-previous)*.27,261-96*t,481-253*t,.48);
            previous=next;
        }
    }
}
void crown(World& w){
    w.begin("F100.Citadel",100);
    V c{0,0,w.floors.back().z};
    w.cylinder(c,1160,1060,294,96,.48);
    w.cylinder(c+up*288,1063,1040,293,64,.53);
    for(int i=0;i<42;++i){
        double a=i*turn/42;
        w.box(c+radial(a,1048,427),{41,77,166},.18,a);
    }
    for(int i=0;i<36;i++){
        double a=turn*i/36;
        V p=c+radial(a,716+68*std::cos(i*4.7),520);
        double h=382+201*std::sin(a*2.1)+138*std::cos(a*5);
        w.cylinder(p,131,122,h,8,.42);
        w.cylinder(p+up*h,138,33,119,8,.30);
        if(i%3==0)w.cylinder(p+up*(h+89),28.,0,144+117.*std::cos(i*7.),6,.41);
    }
    w.cylinder(c+up*556,626,536,477,24,.37);
    for(int i=0;i<18;i++){
        double a=i*turn/18;
        V p=c+radial(a,367.,1000.);
        double h=275.+145*std::cos(a-2.2)+117*std::cos(3*a-.5);
        w.cylinder(p,103,94,h,8,.32);
        w.cylinder(p+up*h,98,0.,131.,8,.46);
    }
    V axis=c+V{-179,28,995};
    w.cylinder(axis,202,145,477,10,.38);
    w.cylinder(axis+up*460,148,42,448.,9,.42);
    w.cylinder(axis+up*896,33,.5,566,7,.53);
    for(int j=0;j<9;j++){
        V spot=axis+radial(j*turn/9,195,99);
        double h=191.+268*std::pow(std::sin(j*5.1),2);
        w.cylinder(spot,64,51,h+179,8,.395);
        w.cylinder(spot+up*(h+176),51,.5,182,8,.338);
    }
}
}
void buildEnvelope(World& w){walls(w);undercroft(w);keel(w);crown(w);}
} // namespace ain
