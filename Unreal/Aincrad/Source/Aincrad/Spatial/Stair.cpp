#include "Architecture.h"

namespace ain {
namespace {
using namespace arch;
V around(double a) { return {std::cos(a),std::sin(a),0}; }
constexpr V upAxis{0,0,1};
void labyrinth(World& w){
    // One tower. Its southern arch opens onto the stair, with no blocker
    // or duplicate transfer tower behind it.
    const V c=maze;
    const int n=96;
    w.begin("F01.Labyrinth",1);
    for(int i=0;i<n;i++){
        const double a=2*pi*(i+.5)/n;
        V d=around(a),l=around(a-pi/n),r=around(a+pi/n);
        const bool opening=i==70||i==71||i==72||i==73;
        const double low=opening?27.:0.;
        auto panel=[&](double bottom,double top,double outer,double inner,double tone){
            V p=c+l*outer+upAxis*bottom,q=c+r*outer+upAxis*bottom,
              u=c+l*inner+upAxis*bottom,v=c+r*inner+upAxis*bottom,h=upAxis*(top-bottom);
            w.quad(p,q,q+h,p+h,tone);
            w.quad(v,u,u+h,v+h,tone*.74);
            w.quad(u,p,p+h,u+h,tone);
            w.quad(q,v,v+h,q+h,tone);
            w.quad(p+h,q+h,v+h,u+h,tone);
            w.quad(p,u,v,q,tone*.77);
        };
        panel(low,100.,149.23,141,.427+.032*std::sin(7.12*i));
        for(int k=0;k<5;k++){
            double h=low+(96.-low)*k/5.;
            V p=c+d*149.02+upAxis*(h+(96.-low)*.1);
            double depth=(96.-low)/5.;
            w.box(p,{.97,8.92,depth-.36},k%2?.50:.56,a);
            for(double side:{-1.,1.}){
                V e=around(a+pi*.5);
                w.box(p+e*(side*2.19)+d*.52,{.23,1.38,depth*.72},.18,a);
                w.box(p+e*(side*2.19)+d*.67-upAxis*(depth*.36),{.34,1.84,.42},.67,a);
            }
            w.box(p+d*.92+upAxis*(depth*.5-.48),{1.08,9.14,.71},.68,a);
        }
        V b=c+l*149.42;
        w.box(b+upAxis*(50+.5*low),{1.49,1.04,100.-low},.34,a-pi/n);
        for(double z:{30.,55.,79.,96.}) panel(z,z+1.36,151.,148.,.38);
        if(!opening && i%4==0){
            V p=c+d*150.;
            w.cylinder(p,2.28,1.68,9,10,.47);
            w.cylinder(p+upAxis*9,1.68,.90,76,10,.57);
            w.beam(p+upAxis*81,p+d*8+upAxis*98,2.1,2.7,.4);
            for(double h:{9.,15.,36.,62.,81.})
                w.cylinder(p+upAxis*h,2.05,1.86,1.06,10,.7);
        }
    }
    w.begin("F01.Vestibule",1);
    for(int sign:{-1,1}){
        w.box(c+V{20.*sign,-127,14},{3,47,28},.48);
        for(int i=0;i<5;i++) w.cylinder(c+V{17.*sign,-148.+i*9.7,0},1.1,1.1,27,12,.67);
    }
    for(int side:{-1,1})
        w.box(c+V{side*13.5,-106,15},{13.,4.,30.},.44);
    w.box(c+V{0,-106,25},{16.,4.,10.},.48);
    w.box(c+V{0,-125,28},{42,48,2},.55);

    w.begin("F01.MazePortal",1);
    V gate=c-north*151.;
    band(w,gate+up*10.4,east,14.7,18.9,7.2,0,pi,32,.41);
    for(int side:{-1,1}){
        w.box(gate+V{16.8*side,0,5.21},{4.2,7.2,10.42},.37);
        for(int j=0;j<2;j++)column(w,gate+V{side*(15.75+2.*j),-4.,0},.9,10.7);
        for(int j=0;j<5;j++){
            V a=gate+V{side*(9.+1.42*j),-6.-j*6.2,0};
            lightpost(w,a,3.1);
        }
        w.beam(gate+V{side*20.,-.5,22},gate+V{0,-.5,32},2.1,1.8,.59);
        w.box(gate+V{22.*side,-.7,14.1},{3.,3.,28.2},.46);
    }
    for(int j=0;j<3;j++)band(w,gate+V{0,-3.71,10.4},east,14.72+1.45*j,15.81+1.45*j,.58,0,pi,29,.69,.022);
    w.box(gate+V{0,-4.35,27.2},{2.14,1.73,5.06},.48);
    w.begin("F01.NorthFrame",1);
    // Level 2 is smaller than the cap. The crossbeams pick up the cantilever.
    for(int i=-5;i<=5;i++){
        if(i==0) continue;
        V p=c+V{i*51.,0.,0.};
        double end=std::sqrt(w.floors[1].radius*w.floors[1].radius-p.x*p.x);
        w.box({p.x,end-113,98.82},{2.34,226.,2.36},.51);
        w.box({p.x,end-113,97.43},{3.47,226.,.50},.32);
    }
    for(int i:{-5,-4,4,5}){
        V p=c+V{i*51.,72.,0.};
        w.cylinder(p,10,7,25,12,.54);
        w.cylinder(p+upAxis*25,7,5.35,48,12,.62);
        w.cylinder(p+upAxis*73,5.35,11,25,12,.46);
        for(double h:{7.,25.,72.,93.})w.cylinder(p+upAxis*h,10.52,10.66,2.61,12,.72);
        for(int s:{-1,1}) w.beam(p+upAxis*70,p+V{23.*s,0,98.},4,4,.47);
    }
}
void highCourt(World& w){
    const V p{0,stairEnd+5,w.floors[1].z};
    w.begin("F02.Meridian",2);
    V c=p+north*17;
    disk(w,c,10.9,0.000540,.52,96);
    for(double r:{2.72,3.1,7.76,8.07,9.03,9.35,10.76}) circle(w,c,r,.083,0.001080,.33);
    for(int j=0;j<16;j++){
        if(j==3||j==4||j==5||j==11||j==12||j==13) continue;
        double a=2*pi*j/16;
        V q=c+spoke(a)*10.05;
        column(w,q,.48,5.47);
        V outer=q+spoke(a)*1.42;
        w.beam(q+up*5.42,outer+up*7.53,.39,.44,.74);
        w.beam(outer+up*7.53,q+up*12.78,.32,.55,.52);
        w.beam(q+up*12.78,q+up*5.45,.28,.31,.39);
        if(j!=2&&j!=10){
            V b=c+spoke(a+pi/8)*10.05;
            w.beam(q+up*5.58,b+up*5.58,.96,.42,.59);
            w.beam(q+up*11.50,b+up*11.50,.36,.19,.33);
        }
    }
    course(w,c,1.83,.34,.51,24);
    course(w,c+up*.34,1.44,.28,.74,24);
    w.cylinder(c+up*.62,1.04,.62,1.03,16,.53);
    course(w,c+up*1.65,1.09,.28,.29,24);
    band(w,c+up*4.14,east,2.20,2.46,.34,0,2*pi,52,.63);
    band(w,c+up*4.14,spoke(pi*.35),1.87,2.01,.21,0,2*pi,52,.39);
    band(w,c+up*4.14,spoke(pi*.71),1.43,1.54,.31,0,2*pi,52,.75);
    w.beam(c+up*1.89,c+up*7.82,.076,.076,.27);
    w.cylinder(c+up*2.91,.02,.60,1.23,6,.45);
    w.cylinder(c+up*4.14,.60,0,1.26,6,.79);
    for(int i=0;i<36;i++){
        V a=c+spoke(i*pi/18)*3.47;
        w.box(a+up*0.000900,{i%3?.33:.71,.08,0.001080},.37,i*pi/18);
    }
    // Interrupted stepped horizon, separate from the lower labyrinth.
    w.begin("F02.Windbreak",2);
    const double edge=w.floors[1].radius;
    for(int i=0;i<52;i++){
        double a=pi+pi*(i+.147)/52.;
        double r=149.+46.*std::cos(i*8.82)+12*std::cos(i*.89);
        V q=p+spoke(a)*r;
        double foot=15+8*std::sin(i*4.71)+8*std::cos(i*5.12);
        foot=std::max(10.,foot);
        // Reserve an open 18 m strip at the wetter outer edge, including
        // each rock's largest displaced cross section.
        double limit=edge-(foot*1.44+18.);
        double radial=std::hypot(q.x,q.y);
        if(radial>limit){q.x*=limit/radial;q.y*=limit/radial;}
        double h=26+12*std::sin(i*7.5)+11*std::cos(i*3.17)+7*std::cos(i*.38);
        h=std::max(12.,h);
        V drift=spoke(a+.67)*foot*.26;
        auto stone=[&](int j,int k){
            j%=11;
            double angle=j*2*pi/11;
            double scale=1-k*.194+.096*std::sin(5*angle+i*4)+.057*std::cos(9*angle+2*i+k);
            double z=h*k*.25+(k==0?0.:2.62*std::sin(k*.71+i*2.1+j*4.51));
            return q+spoke(angle+a)*scale*foot+drift*(k*.25)+up*z;
        };
        for(int j=0;j<11;++j){
            for(int k=0;k<4;++k){
                w.quad(stone(j,k),stone(j+1,k),stone(j+1,k+1),stone(j,k+1),
                       .385+.052*k+.049*std::cos(7.*i+j));
            }
            w.tri(stone(j,4),stone(j+1,4),q+drift+up*(h+1.2),.56);
            w.tri(q,stone(j+1,0),stone(j,0),.4);
        }
        if(i%5==2){
            V base=q+drift+up*(h-4);
            course(w,base,1.57,7.1,.62,10);
            pinnacle(w,base+up*7.1,1.69,4.8+.7*std::cos(i*17.));
        }
    }
}
double stairHeight(double y){
    double t=y-stairStart;
    if(t<0)return 0;
    if(y>=stairEnd)return levelRise;
    int bay=int(t/(run+landingLength));
    return rise*(stepsPerFlight*bay+std::min<double>(stepsPerFlight,(t-bay*(run+landingLength))/tread));
}
void stairs(World& w){
    w.begin("F01.Ascension",1);
    for(int flight=0;flight<flights;flight++){
        double y=stairStart+flight*(run+landingLength),z=flight*stepsPerFlight*rise;
        // Full stone steps retain the riser and bearing faces. The cap
        // line is split on east and west nosings, never on the walking strip.
        for(int k=0;k<stepsPerFlight;k++){
            double top=z+(k+1)*rise,front=y+k*tread;
            double depth=std::min(top,1.8);
            w.box({0,front+tread*.5,top-.5*depth},{7.18,tread,depth},.54+.036*std::sin((k+flight)*9.48));
            w.box({0,front-.004,top-.045},{7.19,.008,.061},.74);
        }
        if(flight<flights-1)
            w.box({0,y+run+landingLength*.5,z+stepsPerFlight*rise-.89},{7.18,landingLength,1.78},.565);
    }
    w.begin("F01.StairWalls",1);
    for(int sign:{-1,1}){
        for(int flight=0;flight<flights;flight++){
            double y=stairStart+flight*(run+landingLength),base=stairHeight(y),top=stairHeight(y+run);
            V a{3.33*sign,y,base},b{3.33*sign,y+run,top};
            for(double h:{-.45,1.02}){
                w.beam(a+up*h,b+up*h,h<0?.47:.19,h<0?1.48:.177,h<0?.30:.51);
                if(flight<flights-1)w.beam(b+up*h,b+up*h+north*landingLength,.34,h<0?1.42:.18,.39);
            }
            for(int j=0;j<11;j++){
                V p=a+(b-a)*(j*.1);
                bool large=j==0||j==10;
                w.box(p+up*.549,{large?.44:.19,large?.44:.23,1.16},.43);
                if(large){
                    course(w,p+up*1.13,.33,.10,.67,8);
                    w.cylinder(p+up*1.23,.248,.214,.52,8,.91);
                    pinnacle(w,p+up*1.75,.29,.47);
                }
            }
            if(flight>0){
                // Enclosed vault beneath each flight. The traversable
                // stair remains centred in the roof opening.
                double height=std::min(99.95,base);
                w.box({sign*3.355,y+.5*run,.5*height},{.46,run,height},.35);
                if(flight<flights-1)w.box({sign*3.355,y+run+landingLength*.5,top*.5},{.46,landingLength,top},.35);
            }
            for(int j=0;j<4;j++){
                double u0=y+j*(run/4),u1=y+(j+1)*(run/4);
                double h0=std::min(stairHeight(u0)+.08,99.9),h1=std::min(stairHeight(u1)+.08,99.9);
                V x{sign*3.54,u0,0},e{sign*3.54,u1,0};
                if(sign>0) w.quad(x,e,e+up*h1,x+up*h0,.39);
                else w.quad(e,x,x+up*h0,e+up*h1,.39);
            }
        }
    }
    w.box({0,stairEnd-.18,49.95},{7.12,.35,99.9},.46);
    w.begin("F01.Clerestory",1);
    for(int j=0;j<20;j++){
        double y=4699+10.57*j,h=stairHeight(y);
        if(h+10>99.35)break;
        double spring=h+5.2;
        // Open every landing into the larger vault. The raised clerestory
        // arches mark the landings at walking speed, from either side.
        if(j==4 || j==8 || j==11 || j==15 || j==18) continue;
        for(int sign:{-1,1}){
            V foot{sign*5.36,y,0};
            if(h>.14)w.box(foot+up*(h*.5),{1.86,2.04,h},.33);
            column(w,foot+up*h,.62,5.36,.51);
            w.box(foot+up*(spring+1.9),{1.27,1.54,3.76},.44);
            if(h<84.){
                V p{sign*13.,y,0};
                w.box(p+up*50,{1.92,3.24,100},.37);
                w.beam(foot+up*(spring+2.04),p+up*(spring+5.2),.97,1.04,.51);
                w.beam(foot+up*(h+.4),p+up*(h-std::min(3.1,h)),1.16,.55,.42);
                w.box({sign*4.71,y,h+2.12},{.68,1.07,.25},.37);
                w.cylinder({sign*4.68,y,h+2.24},.31,.16,1.00,8,.90);
            }
        }
        band(w,{0,y,spring},east,4.67,5.82,1.45,0,pi,23,.59,.008);
        band(w,{0,y-.86,spring},east,4.83,5.15,.34,0,pi,26,.33);
        if(spring+6.31<99.9)w.box({0,y,spring+5.98},{12.06,1.66,.50},.37);
    }
    w.begin("F01.LandingBays",1);
    for(int j=0;j<5;j++){
        double y=stairStart+j*(run+landingLength)+run+landingLength*.5;
        double h=stairHeight(y);
        double width=j==4?5.45:8.2,archRise=j==4?3.28:7.43;
        for(int sign:{-1,1}){
            V p{width*sign,y,h};
            w.box(p-up*h*.5,{1.98,4.4,h},.355);
            column(w,p,.92,archRise,.68);
            w.beam(p, V{sign*3.4,y,h},4.5,.55,.41);
            V buttress=p+east*(sign*9.7);
            w.box(buttress-up*h*.5,{3.21,3.11,h},.29);
            for(int k=-2;k<=2;k++){
                V x=buttress+east*(k*1.27);
                double towerH=std::min(99.-h,12.+8.*std::cos(k*pi/4));
                w.cylinder(x,1.19,.68,towerH,9,.47);
            }
            for(int k=0;k<=j;k++){
                V q{sign*3.62,y+(k-.5*j)*.79,h+.1};
                w.cylinder(q,.24,.18,1.74,8,.49);
                w.cylinder(q+up*1.74,.211,.13,.85+.51*std::sin((k+1.)*pi/(j+2)),8,.90);
            }
            if(j==1 || j==3){
                V centre{sign*6.54,y-1.46,h+6.63};
                w.beam(centre,centre+up*5.89,.076,.09,.29);
                band(w,centre,east,1.04,1.31,.21,0,2*pi,28,.70);
                w.cylinder(centre-up*1.05,.015,.55,1.05,6,.52);
                w.cylinder(centre,.55,.015,1.06,6,.74);
            }
        }
        if(j==2){
            // The midpoint is visible from either direction, including
            // while looking down towards the lower three flights.
            V c{0,y,h+8.87};
            w.begin("F01.NoonWindow",1);
            band(w,c,east,3.36,3.99,.68,0,2*pi,54,.51);
            band(w,c,east,2.88,3.20,.41,0,2*pi,48,.78);
            for(int k=0;k<12;k++){
                V d=east*std::cos(k*pi/6)+up*std::sin(k*pi/6);
                V q=east*std::cos((k+.5)*pi/6)+up*std::sin((k+.5)*pi/6);
                w.beam(c+d*1.63,c+q*3.61,.151,.151,.62);
                w.beam(c+q*3.61,c+q*5.37,.14,.14,.45);
                w.tri(c+q*1.11,c+d*3.13,c+q*2.78,.72);
            }
            band(w,c,east,1.24,1.65,.37,0,2*pi,36,.67);
            w.beam(c-up*1.54,c+up*1.59,.086,.079,.61);
            w.cylinder(c-up*1.2,0,.61,1.32,8,.849);
            w.cylinder(c+up*.12,.61,.01,1.13,8,.864);
            for(int sign:{-1,1}){
                w.beam(c+east*(sign*3.7),c+east*(sign*8.25),.26,.27,.38);
                w.beam(c+V{sign*2.18,0,3.01},c+V{sign*2.18,0,6.41},.32,.29,.43);
                V marker{sign*3.82,y,h+1.38};
                course(w,marker,.38,6.93,.55,12);
                for(int k=0;k<3;k++){
                    V p=marker+up*(1.52*k);
                    w.beam(p,p+north*1.33,.19,.16,.47);
                    w.beam(p,p-north*1.33,.19,.16,.47);
                    for(int d:{-1,1})w.cylinder(p+north*(d*1.24),.34,.21,.91,8,.90);
                }
            }
            w.begin("F01.UpperBays",1);
        }
        if(j<4){
            band(w,{0,y,h+archRise},east,width-.78,width+.96,1.73,0,pi,32,.66,.008);
            band(w,{0,y-1.,h+archRise},east,width-.91,width-.61,.32,0,pi,32,.35);
        } else {
            w.box({0,y,h+6.91},{12.65,1.72,.9},.58);
            for(int side:{-1,1})w.beam({side*width,y,h+3.13},{side*2.72,y,h+6.74},.71,.86,.49);
        }
    }
    // A visible vault and stone reveals pick up the weight of the slab.
    w.begin("F01.StairReveal",1);
    for(int sign:{-1,1}){
        w.box({sign*3.917,stairWell.y,104.3},{.77,halfDepth*2,8.60},.363);
        for(int j=0;j<6;j++){
            V p{3.61*sign,southCut+1.5+j*3.74,100.};
            w.box(p+up*4.3,{.36,.63,8.60},.46);
            for(double h:{.31,4.98,8.27})
                w.box(p+up*h,{.47,.88,.46},.62);
        }
        for(int j=0;j<3;j++){
            double y=4902.+j*2.62;
            V foot{sign*4.28,y,stairHeight(y)};
            w.box(foot+up*((99.94-foot.z)*.5),{1.21,1.22,99.94-foot.z},.48);
            w.beam(foot+up*.07,V{sign*2.93,y,99.69},.61,.57,.57);
        }
    }
    for(double y:{4894.,4897.25,4900.5,4903.75,4907.})
        w.box({0,y,99.71},{10.76,.57,.58},.48);

    w.begin("F02.StairLanding",2);
    V base{0,stairEnd,levelRise};
    const double lengthOfHole=stairEnd-southCut;
    for(int sign:{-1,1}){
        for(int j=0;j<=8;j++){
            V p=base+V{3.94*sign,-lengthOfHole*j/8,0};
            w.box(p+up*.59,{.44,.44,1.18},.59);
            course(w,p+up*1.18,.32,.11,.72,8);
            if(j%4==0)w.cylinder(p+up*1.29,.19,.033,.69,8,.72);
        }
        for(double h:{.16,.43,1.03})
            w.box(base+V{3.94*sign,-lengthOfHole*.5,h},{.18,lengthOfHole,h<.3?.32:.16},.34);
        column(w,base+V{sign*4.52,1.61,0},.72,7.6,.54);
        w.box(base+V{sign*4.52,1.61,7.83},{2.14,2.14,.55},.73);
        pinnacle(w,base+V{sign*4.52,1.61,8.1},.89,3.37);
    }
    w.box(base+V{0,-lengthOfHole-.24,.58},{8.15,.42,1.16},.50);
    band(w,base+V{0,1.61,8.12},east,3.76,5.07,1.52,0,pi,28,.64,.004);
    band(w,base+V{0,.87,8.12},east,3.85,4.13,.30,0,pi,28,.34);
}
}
void buildStair(World& w){labyrinth(w);stairs(w);highCourt(w);}
} // namespace ain
