#include "Architecture.h"
namespace ain {
namespace {
using namespace arch;
constexpr double tau=2*pi;
double variation(int i){
    double x=std::sin(i*173.287+12.127)*10934.6611;
    return x-std::floor(x);
}
// A hanging light is built in one local frame. The glass, brackets and
// light emitter retain the same axis when mounted on another wall.
void lantern(World& w,V p,V outward,double s){
    V axis=unit(cross(outward,up));
    auto at=[&](double d,double h,double side=0.){return p+(outward*d+up*h+axis*side)*s;};
    w.beam(at(0,.68),at(1.04,.68),s*.08,s*.085,.29);
    w.beam(at(0,.37),at(.56,.68),s*.058,s*.059,.41);
    w.beam(at(.848,.26),at(.848,.72),s*.038,s*.04,.30);
    V c=at(.848,0.);
    course(w,c-up*(.289*s),.242*s,.082*s,.38,8);
    w.cylinder(c-up*(.209*s),.17*s,.221*s,.411*s,8,.92);
    for(int j=0;j<8;j++){
        V d=spoke(j*tau/8);
        w.beam(c-up*(.21*s)+d*(.169*s),c+up*(.211*s)+d*(.223*s),.022*s,.022*s,.24);
    }
    course(w,c+up*(.195*s),.262*s,.049*s,.44,8);
    w.cylinder(c+up*(.24*s),.31*s,.041*s,.19*s,8,.32);
    w.cylinder(c-up*(.48*s),.018*s,.105*s,.195*s,8,.46);
}
void corbel(World& w,V p,double r,double z,double h){
    for(int k:{0,1,2,3,4}){
        double t=k/4.;
        double a=r*(1.+.09*std::sin(pi*t)),b=r*(1.+.09*std::sin(pi*(t+.25)));
        w.cylinder(p+up*(z+h*t),a,b,h*.25,20,k==2?.317:.472);
    }
}
void gateCraft(World& w){
    w.begin("F01.Lanterns",1);
    for(int i=0;i<24;i++){
        double a=tau*(i+.25)/24;
        if(std::abs(std::cos(a))<.15||std::abs(std::sin(a))<.035)continue;
        V v=spoke(a);
        lantern(w,plaza+v*43.02+up*4.12,-v,1.6);
    }
    lantern(w,plaza+V{3.99,-43.63,2.48},unit({-.85,-.52,0}),1.17);
    for(int side:{-1,1}){
        lantern(w,plaza+V{side*7.43,41.72,4.61},-north,1.57);
        lantern(w,palace+V{side*8.63,-34.18,5.30},-north,2.06);
        for(int j=-2;j<=2;j++){
            V a=palace+V{side*13.5,7.4*j,5.32};
            lantern(w,a,east*(-side),1.48);
        }
    }
    w.begin("F01.PierSculpture",1);
    for(int j:{35,36,37,38}){
        double a=(j-.5)*tau/48.;
        V p=plaza+spoke(a)*43.3;
        double r=.63;
        for(double z:{.29,.72,1.45,5.78,6.17}) corbel(w,p,r*(z>5?.848:1.035),z,.081);
        for(int k=0;k<10;k++){
            V d=spoke(k*tau/10.);
            w.beam(p+d*(r*.991)+up*1.59,p+d*(r*.868)+up*5.76,.044,.053,.46);
        }
        if(j==36||j==37){
            double sign=j==36?-1.:1.;
            V twin=p+east*(sign*1.44);
            column(w,twin,.53,7.82,.55);
            w.box((p+twin)*.5+up*.164,{2.88,1.52,.328},.49,a+pi/2);
            w.box((p+twin)*.5+up*7.96,{2.88,1.68,.428},.49,a+pi/2);
        }
    }
    w.begin("F01.Balustrade",1);
    for(int j=0;j<48;j++){
        if(j==0||j==24||std::abs(j-12)<=1)continue;
        double a=(j-.5)*tau/48,b=(j+.5)*tau/48;
        V l=plaza+spoke(a)*43.3,r=plaza+spoke(b)*43.3;
        for(int i=1;i<8;i++){
            V p=l+(r-l)*(i/8.)+up*12.87;
            w.cylinder(p,.146,.107,.66,7,.54);
            course(w,p+up*.69,.166,.127,.74,7);
        }
        w.beam(l+up*13.73,r+up*13.73,.35,.19,.68);
    }
    w.begin("F01.BellBronze",1);
    V clockAt=plaza+V{8.4,1.7,0};
    for(double h:{.85,1.48,1.91,3.,9.67,10.1}){
        double r=h>9?1.72:(h>2?2.07:2.38);
        course(w,clockAt+up*h,r,.082,.52,8);
    }
    for(int i=0;i<4;i++){
        V d=spoke(i*pi/2.);
        V u=spoke((i+1)*pi/2.);
        for(int j:{-1,1}){
            V p=clockAt+d*1.76+u*(1.70*j);
            w.cylinder(p+up*10.05,.174,.135,3.42,8,.62);
            pinnacle(w,p+up*13.46,.218,.94);
        }
        for(int side:{-1,1}){
            // Seat each raking strut inside the diagonal face of the octagonal shaft.
            V root=clockAt+(d+u*side)*.91+up*8.78;
            V head=clockAt+d*1.81+u*(side*1.67)+up*10.33;
            w.beam(root,head,.33,.358,.445);
            w.beam(head,head-u*(side*1.745),.447,.391,.637);
            w.cylinder(head-up*.52,.036,.286,.56,10,.448);
        }
        V c=clockAt+d*1.86+up*11.69;
        band(w,c,u,1.23,1.34,.12,0,tau,48,.73);
        for(int k=0;k<24;k++){
            V dir=u*std::cos(k*pi/12)+up*std::sin(k*pi/12);
            w.beam(c+dir*1.27,c+dir*1.34,.046,.065,.51);
        }
        for(int j=-2;j<=2;j++){
            V p=clockAt+d*2.091+u*(j*.69)+up*1.30;
            band(w,p,u,.16,.218,.11,0,tau,14,.70);
        }
    }
}
void wing(World& w,V centre,double size,int seed){
    // Small irregular groups give the hedges volume at arm's length.
    for(int j=0;j<42;j++){
        int code=seed*79+j*11;
        double a=variation(code)*tau,phi=variation(code+1)*1.55;
        V u=spoke(a),v=spoke(a+pi/2.);
        double r=size*(.71+.44*variation(code+2));
        V start=centre+u*(r*std::cos(phi)*.87)+up*(r*.81*std::sin(phi));
        V end=start+u*(.21*r)+up*(.23*r);
        V mid=(start+end)*.5;
        double wide=r*(.09+.082*variation(code+3));
        w.tri(start,mid-v*wide,end,.38+.255*variation(code+4));
        w.tri(start,end,mid+v*wide-up*(.047*r),.29+.19*variation(code+5));
    }
}
void borders(World& w){
    w.begin("F01.Boxwood",1);
    for(int sign:{-1,1}){
        for(int j=0;j<166;j++){
            V p=plaza+V{sign*(8.78+variation(j+9)*.47),49.82+j*.264,1.65+1.12*variation(j*7)};
            wing(w,p,.466+.38*variation(j*73),j*sign);
        }
    }
    for(int j=0;j<16;j++){
        double a=tau*(j+.5)/16;
        if(j==3||j==4||j==11||j==12)continue;
        V p=plaza+spoke(a)*41.57;
        course(w,p,.724,.74,.46,10);
        w.cylinder(p+up*.74,.885,.90,.31,10,.36);
        for(int k=0;k<5;k++)wing(w,p+spoke(k*tau/5.)*.33+up*(1.04+variation(j+k)*.32),.54,j*77+k);
    }
}
void stalls(World& w){
    w.begin("F01.ShopLamps",1);
    for(int j=0;j<7;j++){
        double y=-4777.5+j*21.35;
        V p{66,y,6.23};
        for(int s:{-1,1}){
            w.beam(p+V{8.17*s,0,1.04},p,.061,.061,.32);
            lantern(w,p+V{7.92*s,1.51,-2.04},east*(-s),1.13);
        }
        lantern(w,p+V{-.848,0,-.68},east,1.23);
    }
    w.begin("F01.Passage",1);
    for(int side:{-1,1}){
        V p{66.+side*6.8,-4691,0};
        w.box(p+up*3.48,{3.62,5.27,6.96},.48);
        for(int i:{-1,1}) column(w,p+V{-side*1.44,i*2.53,0},.44,6.81,.55);
        w.box(p+up*7.18,{4.23,5.92,.64},.57);
        for(int i=0;i<6;i++)column(w,p+spoke(i*tau/6.)*1.54+up*7.50,.26,3.93);
        course(w,p+up*11.43,2.15,.43,.38,12);
        pinnacle(w,p+up*11.86,2.31,5.93);
    }
    for(double dy:{-2.12,2.12}){
        band(w,{66,-4691+dy,6.92},east,4.59,5.86,.86,0,pi,21,.55,.006);
        band(w,{66,-4691+dy,6.92},east,4.71,4.96,1.10,0,pi,24,.36);
    }
    w.box({66,-4691,12.92},{12.3,5.12,.48},.39);
}
// Clusters of bent sprays with a clear trunk and an irregular outer silhouette.
// Use the same geometry for the shadow and primary camera.
void yew(World& w,V p,double height,double width,int seed){
    auto& part=w.parts.back();
    const auto first=part.tris.size();
    V lean=spoke(seed*17.5)*(.13*width);
    V stem=p+up*(height*.79)+lean;
    w.beam(p,stem,.14*width,.13*width,.214);
    const int count=20;
    for(int i=0;i<count;i++){
        int key=seed*647+i*37;
        double f=(i+.33)/count;
        V base=p+(stem-p)*(.17+f*.812);
        V axis=spoke(i*2.399963+seed*6.91);
        double r=width*(.71+.43*variation(key+1))*std::pow(1.-f,.546);
        V branch=base+axis*r+up*(height*(.03+.08*variation(key+2)));
        if(i<13) w.beam(base,branch,.057*width,.047*width,.23);
        V bud=branch-axis*r*.31;
        double thick=width*(.23+.18*variation(key+7))*(1.-.54*f);
        double extent=height*(.137+.08*variation(key+3));
        for(int j=0;j<9;j++){
            auto edge=[&](int n){
                double theta=tau*(n%9)/9+key;
                return bud+spoke(theta)*(thick*(.67+.53*variation(key+4+(n%9))))+
                    up*(extent*(-.25+.48*variation(key+13+(n%9))));
            };
            V a=edge(j),b=edge(j+1);
            double hue=.37+.23*variation(key+j)+f*.135;
            w.tri(a,b,bud+up*extent-axis*(r*.24),hue);
            w.tri(b,a,bud-up*(.24*extent),hue*.78);
            V m=(a+b)*.5;
            V tip=bud+(m-bud)*1.34+up*(extent*(.01+.67*variation(key+j*2)));
            w.tri(a,tip,bud+up*(extent*.68),hue*.89);
            w.tri(tip,b,bud+up*(extent*.68),hue*.94);
            if(j%2==0){
                for(int k=0;k<6;k++){
                    V sprig=m+(tip-m)*(k*.163),toward=unit(sprig-bud);
                    V radial=unit(cross(toward,up));
                    V lobe=sprig+(toward*.67+radial*((k%2==0?1:-1)*.75)+up*.14)*(.331*thick);
                    w.tri(sprig-radial*(.08*thick),lobe,sprig+up*(.31*thick),hue*1.19);
                }
            }
        }
    }
    part.plant(first,p,height,seed*17.5,1);
}
void upperGarden(World& w){
    const V c{0,stairEnd+22,levelRise};
    w.begin("F02.Copse",2);
    for(int s:{-1,1}){
        for(int j=0;j<14;j++){
            int seed=s*113+j*7;
            V p=c+V{s*(11.63+2.11*variation(seed)),-13.+2.*j,0};
            yew(w,p,7.4+variation(seed+1)*7,2.07+variation(seed+7)*1.68,seed);
        }
        for(int j=0;j<15;j++){
            int k=s*14+j*7;
            double x=s*(3.94+2.52*j);
            yew(w,c+V{x,15.67+4.93*variation(k),0},3.53+7.4*variation(k+1),2.38+variation(k+2),k);
        }
    }
    w.begin("F02.Fell",2);
    for(int j=-6;j<=6;j++){
        if(j==0) continue;
        V p=c+V{5.76*j,21.9+1.11*std::sin(7.2*j),0};
        double summit=(j<0?8.81:12.12)+4.3*std::sin(j*7.1)+1.52*std::abs(j);
        double width=5.061+.58*std::cos(1.73*j);
        double shift=1.1*std::sin(j*1.52);
        for(int k=0;k<10;k++){
            auto point=[&](int n,int tier){
                double theta=(n%10)*tau/10.;
                double f=tier*.143;
                double r=(1.0-.80*f+.071*std::cos(4.5*tier)+.16*variation(j*277+n%10))*width;
                return p+spoke(theta)*r+up*(f*summit*(.941+.134*variation(31*j+n%10)))+east*(f*shift);
            };
            for(int m=0;m<7;m++){
                double value=.34+.20*variation(j*83+k)+m*.012;
                w.quad(point(k,m),point(k+1,m),point(k+1,m+1),point(k,m+1),value);
                if(m==3 || m==6){
                    V a=point(k,m),b=point(k+1,m);
                    w.tri(a,b,(a+b)*.5+unit(a-p-up*(a.z-p.z))*.42+up*.18,.826);
                }
            }
            w.tri(point(k,7),point(k+1,7),p+up*(summit*1.047)+east*shift,.714);
        }
    }
    w.begin("F02.Lattice",2);
    for(int k=0;k<48;k++){
        double phi=k*tau/48.;
        if(std::sin(phi+tau/96)<-.831)continue;
        V tangent=spoke(phi+pi/2.);
        V p=c+spoke(phi)*10.33,b=c+spoke(phi+tau/48.)*10.33;
        w.cylinder(p,.114,.074,1.23,8,.312);
        if(std::sin(phi+tau*1.5/48)<-.831)w.cylinder(b,.114,.074,1.23,8,.312);
        for(double h:{.17,1.04,1.19})w.beam(p+up*h,b+up*h,.087,.083,.568);
        V q=(p+b)*.5+up*.63;
        for(int s:{-1,1}){
            w.beam(q+up*(s*.42),q+tangent*.34,.045,.045,.444);
            w.beam(q+up*(s*.42),q-tangent*.34,.045,.045,.444);
        }
        if(k%3==0){
            V a=c+spoke(phi)*10.05;
            course(w,a+up*.67,.48,.144,.263,14);
            course(w,a+up*4.54,.515,.27,.34,14);
            for(double z:{.81,1.21,4.53,4.83,5.13})course(w,a+up*z,.498,.068,.666,16);
        }
    }
    for(double x:{-2.03,2.03}){
        for(double r:{-.24,.0,.24}) w.box(c+V{x+r,-14,.0018},{r==0?.139:.051,12.,.0005},r==0?.314:.56);
        for(int k=0;k<12;k++){
            V p=c+V{x,k-19.54,.0022};
            w.box(p,{.131,.131,.0004},.690,pi*.25);
        }
    }
    for(int i=0;i<48;i++){
        double a=tau*i/48;
        V d=spoke(a),l=spoke(a+pi/2.);
        double r=i%6==0?2.04:i%2==0?1.:.49;
        V p=c+d*4.28+up*.0019;
        w.tri(p-l*.235,p+d*r,p,.28);
        w.tri(p,p+d*r,p+l*.235,.64);
    }
}
void comingHome(World& w){
    w.begin("F01.Yews",1);
    for(int side:{-1,1})for(int j=0;j<10;j++){
        V p=plaza+V{side*10.26,51.4+j*4.45,0};
        yew(w,p,5.87+2.4*variation(j),1.87,j-2*side);
    }
    w.begin("F01.Ashlar",1);
    for(int s:{-1,1}){
        for(int k=0;k<10;k++){
            double y=4890.+k*2.31;
            double lo=88.+k*1.085;
            w.box({s*4.23,y,(lo+100)*.5},{1.54,2.34,100.-lo},.38);
            w.box({s*3.735,y,99.30},{.73,2.29,.68},.22);
            if(k>5)w.box({s*3.49,y,99.65},{.47,2.24,.17},.79);
        }
    }
    // Mark the one hundred metre overhead span. The edge catches light
    // as we cross it, while the ceiling remains visible from below.
    w.begin("F01.GateLintel",1);
    for(int i=-21;i<=21;i++){
        V d=spoke(-pi/2+i*.0085),t=spoke(i*.0085);
        V p=d*4978.+up*100;
        V end=p-d*46.;
        V edge=end-t*21.09,finish=end+t*21.09;
        w.beam(p-up*1.61,end-up*1.61,3.69,3.22,.36);
        w.beam(edge-up*1.78,finish-up*1.78,7.82,3.56,.321);
        w.beam(edge-up*3.71,finish-up*3.71,8.93,.52,.517);
        for(int s:{-1,1}){
            w.beam(end-up*3.56,end+t*(11.44*s)-up*1.39,.91,1.65,.43);
            w.beam(end-d*(-3.)-up*1.6,p+t*(s*17.8)-up*5.8,.92,1.04,.36);
        }
        for(double z:{-6.1,-2.43}){
            w.beam(p-t*21.21+up*z,p+t*21.21+up*z,9.51,2.72,.53);
        }
        for(int s:{-1,1}){
            w.beam(p+up*(-11.33),p+t*(s*17.81)+up*(-5.37),1.96,1.72,.33);
        }
        if(std::abs(i)%6==3){
            V base=d*4973.;
            w.cylinder(base,5.46,3.19,74.,12,.31);
            w.cylinder(base+up*74.,3.19,8.41,21.7,12,.48);
            for(double z:{4.,69.,76.,88.})course(w,base+up*z,z<85?5.03:7.65,2.48,.60,12);
            for(int s:{-1,1}){
                w.beam(base+up*67.,p+t*(s*36.)-up*5,3.58,3.66,.40);
            }
        }
    }
    w.begin("Basal.Entrance",1);
    for(int i=-11;i<=11;i++){
        double a=-pi/2.+(i+.5)*.026;
        V d=spoke(a),t=spoke(a+pi/2.);
        V p=d*5007.-up*8.1,q=d*5845.-up*298.;
        double gap=21.+4.3*(i%2);
        w.beam(p,q,gap*2.13,21.6,.31);
        w.beam(p+up*10.,q+up*9.7,gap*.42,3.4,.60);
        for(int j=1;j<=8;j++){
            V r=p+(q-p)*(j/9.);
            w.beam(r-t*gap,r+t*gap,3.71,34.8,.42);
        }
        V lip=d*5011.-up*5;
        w.beam(lip-t*65.,lip+t*65.,5.8,7.6,.27);
        if(i==-1 || i==0){
            course(w,lip,6.,12.,.40,10);
            w.cylinder(lip+up*12.,4.67,2.91,18.2,9,.38);
            pinnacle(w,lip+up*30.2,3.17,9.2);
        }
    }
}
void lodestone(World& w){
    w.begin("F01.Seal",1);
    for(double z:{.157,.304,.418,.608,1.331,1.539}){
        double r=z<.39?2.473:z<.62?2.103:1.356;
        course(w,plaza+up*z,r+.037,.052,.526,12);
    }
    for(int i=0;i<36;i++){
        V d=spoke(i*tau/36.),side=spoke(i*tau/36.+pi/2.);
        V p=plaza+d*1.322+up*1.59;
        if(i%6==0){
            V q=plaza+d*1.20+up*2.341;
            band(w,q,side,.095,.177,.213,0,tau,12,.665);
            w.beam(q-d*.114,q+d*.153,.127,.14,.804);
        }
        w.beam(p,p-d*(i%3==0?.444:.186),.031,.034,.67);
    }
    for(double r:{.41,.52,.82,1.24})circle(w,plaza,r,.045,1.561,.81,48);
    for(int i=0;i<60;i++){
        double a=i*tau/60;
        double size=i%5==0?.32:.156;
        V d=spoke(a),l=spoke(a+pi/2.);
        V q=plaza+d*2.814+up*.005;
        w.tri(q-l*.075,q+d*size,q+l*.075,.47);
    }
}
void marketCraft(World& w){
    w.begin("F01.ShopSigns",1);
    for(int s:{-1,1}){
        for(int i=0;i<11;i++){
            const double y=-4859.+i*17.5;
            V building{66.+s*12.65,y,0};
            if(std::abs(y+4800)<11||std::abs(y+4684)<7||(s<0&&length(building-plaza)<57))continue;
            V p{66.+s*8.17,y,0};
            if((i+2*s)%3==0 && !(s>0 && i==4))continue;
            V bracket=p+V{0,-5.9,5.46},tip=bracket-east*(s*2.69);
            w.beam(bracket,tip,.094,.114,.21);
            w.beam(bracket-up*.81,bracket-east*(s*1.27),.071,.086,.289);
            V crest=tip+east*(s*.91)-up*1.152;
            for(int j:{-1,1}){
                V a=crest+east*(j*.56);
                w.beam(a+up*.52,a+up*1.22,.054,.062,.34);
            }
            if((i+s)%3!=0){
                // Painted board, with relief readable from either approach.
                w.box(crest,{1.69,.135,1.16},.30);
                for(int k:{-1,1}){
                    w.box(crest+up*(k*.54),{1.78,.19,.088},.54);
                    V face=crest+north*(k*.08);
                    if(i%2==0 && i!=6){
                        w.beam(face-east*.43+up*.15,face-east*.22-up*.22,.074,.073,.71);
                        w.beam(face+east*.43+up*.15,face+east*.22-up*.22,.074,.073,.71);
                        w.box(face-up*.22,{.50,.057,.071},.71);
                        w.box(face+up*.15,{.97,.061,.077},.71);
                    }else{
                        w.beam(face-east*.38-up*.34,face+east*.33+up*.30,.08,.095,.71);
                        w.beam(face+east*.14+up*.40,face+east*.46+up*.06,.11,.16,.71);
                    }
                }
                continue;
            }
            band(w,crest,east,.836,.967,.157,0,tau,24,.566);
            band(w,crest,east,.77,.818,.182,0,tau,26,.64);
            for(int j=0;j<24;j++){
                V a=[](double t){return east*std::cos(t)+up*std::sin(t);}(j*tau/24.);
                V b=east*std::cos((j+1)*tau/24.)+up*std::sin((j+1)*tau/24.);
                w.tri(crest,crest+a*.845,crest+b*.845,i%3==1?.413:.454);
            }
            for(int dir:{-1,1}){
                V c=crest+north*(.046*dir);
                int n=4+i%3;
                for(int j=0;j<n;j++){
                    double a=tau*j/n;
                    V ray=east*std::cos(a)+up*std::sin(a),across=cross(north,ray);
                    w.tri(c+across*.142,c+ray*.661,c-across*.142,.71);
                    w.tri(c+across*.142,c-across*.142,c-ray*.094,.71);
                }
                w.beam(c-north*.07,c+north*.07,.245,.245,.57);
            }
            if((i+s)%2==0)continue;
            V pot=p+V{-s*3.325,-5.49,0};
            course(w,pot,.44,.115,.39,11);
            w.cylinder(pot+up*.115,.39,.672,.73,14,.448);
            w.cylinder(pot+up*.845,.672,.59,.225,14,.45);
            course(w,pot+up*1.03,.69,.14,.70,14);
            for(int k=0;k<5;k++)wing(w,pot+up*(1.2+.16*k)+spoke(k*2.4)*.22,.47,81*i+k);
        }
    }
    w.begin("F01.WaterGarden",1);
    for(int s:{-1,1}){
        for(int k=0;k<12;k++){
            V p{(s<0?-70.:95.)+1.31*std::sin(6.91*k),-4868.+k*17.64,0};
            if(k==4||k==8)continue;
            course(w,p,3.95,.54,.363,12);
            course(w,p+up*.54,4.1,.16,.573,12);
            course(w,p+up*.70,3.67,.041,.277,12);
        }
    }
    w.begin("F01.YardTrees",1);
    for(int s:{-1,1})for(int k=0;k<12;k++){
        if(k==4||k==8)continue;
        V p{(s<0?-70.:95.)+1.31*std::sin(6.91*k),-4868.+k*17.64,0};
        yew(w,p+up*.72,8.2+4.*variation(73*k),3.31+1.54*variation(k+17),k*12);
    }
}
void ledger(World& w){
    // A cast bronze frieze and worn inscriptions on both faces of the iron
    // memorial. Marks are decorative and carry no simulated player state.
    w.begin("F01.Inscription",1);
    for(int s:{-1,1}){
        const V face=palace+V{0,6.+s*1.269,0};
        for(int i=-4;i<=4;i++){
            V g=face+east*(i*1.342);
            for(int j=0;j<26;j++){
                int seed=1801*i+176*j;
                V line=g+V{-.487,0,1.526+j*.347};
                int letters=5+int(4*variation(seed+91));
                for(int k=0;k<letters;k++){
                    V start=line+east*(.121*k);
                    int key=seed+k*6;
                    double height=.111+.079*variation(key+4);
                    V a=start+up*height,b=start+east*.087+up*(height*.84);
                    V foot=start+east*(.05+.031*variation(key));
                    double t=.468+.29*variation(key+7);
                    auto slash=[&](V p,V q){
                        V d=unit(cross(north,q-p))*.0129;
                        w.quad(p+d,p-d,q-d,q+d,t);
                    };
                    slash(a,foot);
                    if(variation(key+3)>.39)slash(b,foot);
                    if(variation(key+1)>.33)slash(a,b);
                    else slash(start+up*(height*.55),b);
                }
            }
            V crest=g+up*11.39;
            band(w,crest,east,.296,.346,.045,0,tau,18,.623);
            for(int k=0;k<5;k++){
                double angle=k*tau/5;
                V d=up*std::cos(angle)+east*std::sin(angle);
                w.tri(crest,crest+d*.27,crest+cross(north,d)*.087,.686);
            }
        }
        for(int i=0;i<=9;i++){
            V g=face+east*((i-4.5)*1.342);
            w.beam(g+up*1.25,g+up*12.14,.047,.054,.532);
        }
        for(double z:{1.28,10.74,12.08})w.beam(face+V{-6.05,0,z},face+V{6.05,0,z},.074,.08,.47);
    }
    V peak=palace+V{0,6.,14.48};
    band(w,peak,east,1.51,1.79,.62,0,tau,40,.631);
    band(w,peak,east,.98,1.13,.32,0,tau,42,.731);
    for(int i=0;i<16;i++){
        V d=east*std::cos(i*tau/16)+up*std::sin(i*tau/16);
        w.beam(peak+d*.98,peak+d*(i%2==0?2.11:1.53),.128,.121,.450);
    }
    for(int side:{-1,1}){
        V post=palace+V{side*6.18,6.,1.09};
        column(w,post,.372,11.49,.326);
        w.beam(peak+V{side*1.43,0,.64},post+up*12.37,.271,.414,.477);
        pinnacle(w,post+up*12.3,.412,2.14);
    }
    w.cylinder(peak-up*.95,.01,.54,.92,6,.871);
    w.cylinder(peak-up*.03,.54,.014,.98,6,.865);
}
}
void buildCraft(World& w){gateCraft(w);borders(w);stalls(w);upperGarden(w);comingHome(w);marketCraft(w);ledger(w);lodestone(w);}
} // namespace ain
