#include "Architecture.h"
namespace ain {
namespace {
using namespace arch;
constexpr double turn=2*pi;
void roofRing(World& w,V c,double r1,double r2,double base,double h,double tone,int n=64){
    for(int j=0;j<n;j++){
        V u=spoke(turn*j/n),v=spoke(turn*(j+1)/n),p=c+up*base;
        V a=p+u*r1,b=p+v*r1,d=p+u*r2+up*h,e=p+v*r2+up*h;
        w.quad(a,b,e,d,tone);
        w.quad(d-up*.31,e-up*.31,b-up*.31,a-up*.31,tone*.82);
        w.quad(a-up*.31,b-up*.31,b,a,.41);
        w.quad(d,e,e-up*.31,d,.34);
    }
}
void dome(World& w,V p,double r,double h,int bays,int rings,double tone){
    // The meridian ribs and the inner vault both lead to the lantern above.
    auto sample=[&](int i,int j,double skin){
        double a=(j/double(rings))*1.485,angle=i*turn/bays;
        return p+spoke(angle)*((r+skin)*std::cos(a))+up*((h+skin)*std::sin(a));
    };
    for(int j=0;j<rings;j++) for(int i=0;i<bays;i++){
        V a=sample(i,j,0),b=sample(i+1,j,0),c=sample(i+1,j+1,0),d=sample(i,j+1,0);
        w.quad(a,b,c,d,tone*(1.+.052*std::cos(i*.98)));
        w.quad(sample(i,j,-.27),sample(i,j+1,-.27),sample(i+1,j+1,-.27),sample(i+1,j,-.27),tone*1.37);
        if(i%3==0){
            w.beam(a,d,r*.011,r*.016,tone*1.61);
            w.beam(sample(i,j,-.28),sample(i,j+1,-.28),r*.016,r*.026,.35);
        }
        if(j%3==1) w.beam(a,b,r*.006,r*.007,tone*1.35);
    }
    course(w,p+up*(h-.28),r*.103,.42,.61,24);
    w.cylinder(p+up*h,r*.087,r*.042,r*.097,16,.30);
    pinnacle(w,p+up*(h+r*.097),r*.046,r*.26);
}
void arcSpan(World& w,V a,V b,double spring,double outer,double d,double val,int divisions=18){
    const V u=unit(b-a);const double r=length(b-a)*.5;
    V c=(a+b)*.5+up*spring;
    band(w,c,u,r-outer*.80,r+outer*.16,d,0,pi,divisions,val,.006);
    band(w,c,u,r-outer*.95,r-outer*.70,d+.12,0,pi,divisions,.43);
    // Fill the stone spandrels to the flat ring beam. The arch opening is hollow.
    V n=cross(up,u)*(d*.43);
    for(int i=0;i<divisions;i++){
        double t=i*pi/divisions,v=(i+1)*pi/divisions;
        auto edge=[&](double x){return c+(u*std::cos(x)+up*std::sin(x))*(r+.049);};
        V q=edge(t),m=edge(v);
        V hq=q+up*(r+.24-(q.z-c.z)),hm=m+up*(r+.24-(m.z-c.z));
        w.quad(q+n,hq+n,hm+n,m+n,val*.82);
        w.quad(m-n,hm-n,hq-n,q-n,val*.82);
    }
}
void forum(World& w){
    w.begin("F01.Forum",1);
    const int n=48;
    for(int j=0;j<n;j++){
        double t=(j-.5)*turn/n,u=(j+.5)*turn/n;
        const V a=spoke(t),b=spoke(u),c=spoke(j*turn/n);
        bool opening=j==0||j==24||j==12||j==11||j==13;
        bool enter=opening || j==36 || j==6 || j==18 || j==30 || j==42;
        for(double r:{43.3,49.2}){
            V p=plaza+a*r,q=plaza+b*r;
            if(j!=12&&j!=13){
                column(w,p,r<46?.63:.57,7.82,.61);
                course(w,p+up*1.19,.69,.154,.32,12);
                course(w,p+up*1.44,.65,.053,.79,12);
                if(r<46.&&j%3==1){
                    V base=p-a*.73;
                    V side=spoke(t+pi*.5);
                    w.beam(base+up*8.03-side*.925,base+up*8.03+side*.925,.118,.099,.3);
                    for(int k=0;k<4;k++){
                        V f=base+side*(k*.39-.78),g=f+side*.39;
                        w.quad(f+up*8.03,g+up*8.03,g-a*.09+up*(5.17+.10*(k%2)),
                               f-a*.09+up*(5.17+.10*(k%2)),.235);
                    }
                }
            }
            if(opening) continue;
            arcSpan(w,p,q,7.76,.72,1.09,.64);
            if(r>46 && !enter){
                w.beam(p+up*3.39,q+up*3.39,.59,6.78,.43+.057*std::cos(j*63.));
                w.beam(p+up*6.90,q+up*6.90,.76,.24,.32);
                w.beam(p+up*.47,q+up*.47,.79,.946,.52);
                V mid=(p+q)*.5-c*.34;
                // Recessed lancets and a continuous stone dado, only on closed bays.
                double angle=j*turn/n;
                V tangent=spoke(angle+pi/2);
                w.box(mid+up*1.13,{.35,6.32,.17},.62,angle);
                w.box(mid+up*3.04,{.49,2.04,.19},.66,angle);
                w.box(mid+up*4.15,{.2,1.3,2.10},.21,angle);
                for(int s:{-1,1}){
                    w.box(mid+tangent*(s*.704)+up*4.15,{.37,.17,2.11},.65,angle);
                    V wing=mid+tangent*(s*1.78);
                    w.box(wing+up*3.97,{.19,.81,1.62},.285,angle);
                    w.box(wing+up*3.07,{.36,1.17,.14},.59,angle);
                    band(w,wing+up*4.78,tangent,.39,.53,.32,0,pi,8,.61);
                }
                w.box(mid-c*.124+up*4.14,{.093,.083,2.09},.59,angle);
                w.box(mid-c*.125+up*4.62,{.094,1.30,.092},.59,angle);
                band(w,mid+up*5.17,spoke(j*turn/n+pi/2),.58,.75,.28,0,pi,12,.64);
            }
            double top=7.76+length(q-p)*.5+.24;
            w.beam(p+up*(top+.43),q+up*(top+.43),1.42,.89,.53);
            w.beam(p+up*(top+.917),q+up*(top+.917),1.66,.17,.79);
            if(r<46) {
                w.beam(p+up*12.07,q+up*12.07,.64,1.17,.49);
                w.beam(p+up*12.78,q+up*12.78,.83,.26,.70);
                w.box(p+up*12.61,{1.14,1.14,1.65},.65,t);
                w.cylinder(p+up*13.44,.75,.32,.61,8,.42,t);
                pinnacle(w,p+up*14.04,.268,.78);
            }
        }
        if(!opening){
            V p=plaza+a*42.67+up*11.77,q=plaza+b*42.67+up*11.77;
            V r=plaza+b*49.83+up*11.77,v=plaza+a*49.83+up*11.77;
            w.quad(p,v,r,q,.42);
            w.quad(p-up*.34,q-up*.34,r-up*.34,v-up*.34,.44);
            for(int k=0;k<5;k++){
                double u0=k*.2;
                w.beam(p+(q-p)*u0-up*.4,v+(r-v)*u0-up*.4,.14,.15,.37);
            }
        }
        if(j%4==0 && !opening && j!=36) lightpost(w,plaza+c*39.25,4.78);
    }
    // A darker backing behind the inner arcade makes the gap towards the
    // iron hall read as a street, with substantial abutments at both ends.
    w.begin("F01.PortalWings",1);
    for(int side:{-1,1}){
        V q=plaza+V{10.75*side,44.86,0};
        w.box(q+up*6.71,{7.75,6.28,13.42},.43);
        w.box(q+up*13.59,{8.52,6.89,.59},.66);
        w.box(q+up*14.48,{7.93,6.13,1.21},.43);
        for(int i=0;i<3;i++){
            V a=q+east*(side*(-3.44+3.17*i));
            column(w,a-north*3.21,.72,11.74,.56);
            w.box(a+up*14.16-north*3.17,{1.27,1.41,3.68},.57);
            pinnacle(w,a+up*16.-north*3.17,.55,2.48);
        }
        for(int i=0;i<8;i++){
            double a=pi*.5+side*(.20+i*turn/n),b=a+side*turn/n;
            V p=plaza+spoke(a)*48.1,t=plaza+spoke(b)*48.1;
            w.beam(p+up*4.10,t+up*4.10,1.31,8.20,.325);
            w.beam(p+up*8.23,t+up*8.23,1.64,.33,.45);
            w.beam(p+up*11.85,t+up*11.85,2.31,.51,.33);
        }
    }
    w.begin("F01.ForumPaving",1);
    for(double r:{5.12,5.43,6.89,13.4,20.3,31.5,38.7,39.0,41.2,41.65}){
        circle(w,plaza,r,r<10?.092:.142,.0028,.315,168);
    }
    for(int j=0;j<96;j++){
        double angle=j*turn/96;
        w.box(plaza+spoke(angle)*37.6+up*.002,{j%4==0?1.91:.61,.092,.002},.33,angle);
    }
    // Segmented bands follow the colonnade and continue into the north road.
    for(int k=0;k<46;k++){
        int count=(k/3+1)*16;
        for(int j=0;j<count;j++){
            double a=(j+.5*(k%2))*turn/count,b=a+turn/count;
            double dist=k*1.04+.02;
            double h=.001;
            V p=plaza+up*h;
            w.quad(p+spoke(a)*dist,p+spoke(a)*(dist+1.021),p+spoke(b)*(dist+1.021),p+spoke(b)*dist,
                   .51+.032*std::cos(j*2.01+k*35.6));
        }
    }
}
void clock(World& w) {
    // It is an independent object in the round court. Do not block the view
    // from the south arch to the entrance of the dome.
    const V p=plaza+V{8.4,1.7,0};
    w.begin("F01.Clock",1);
    for(int i=0;i<3;i++)w.box(p+up*(.145+.29*i),{5.86-.57*i,5.86-.57*i,.29},.59+.04*i);
    w.box(p+up*1.27,{4.16,4.16,.81},.51);
    w.box(p+up*1.81,{4.45,4.45,.30},.75);
    w.cylinder(p+up*1.96,2.04,1.39,7.95,8,.61,pi/8);
    for(int j=0;j<8;j++){
        V r=spoke(j*pi/4+pi/8);
        w.beam(p+r*2.05+up*1.94,p+r*1.42+up*9.94,.26,.26,.71);
    }
    course(w,p+up*9.90,1.71,.44,.35,8);
    w.box(p+up*11.68,{3.42,3.42,2.77},.56);
    for(int j=0;j<4;j++){
        V r=spoke(j*pi/2),u=spoke(j*pi/2+pi/2),q=p+r*1.73+up*11.69;
        band(w,q,u,.07,1.05,.119,0,2*pi,36,.20);
        band(w,q,u,1.05,1.24,.24,0,2*pi,36,.73);
        for(int i=0;i<12;i++){
            V d=u*std::cos(i*pi/6)+up*std::sin(i*pi/6);
            w.beam(q+r*.09+d*.82,q+r*.09+d*.99,.057,.046,.74);
        }
        w.beam(q+r*.122,q+r*.122+u*.72+up*.23,.072,.092,.79);
        w.beam(q+r*.129,q+r*.129-u*.19+up*.594,.095,.099,.83);
        column(w,p+spoke((j+.5)*pi/2)*1.94+up*13.44,.26,2.35);
    }
    w.box(p+up*13.26,{3.96,3.96,.363},.40);
    // Headstock and straps carry the bell under the belfry roof.
    w.box(p+up*15.60,{3.28,.36,.34},.27);
    for(int side:{-1,1})w.box(p+east*(side*.24)+up*15.36,{.11,.43,.53},.19);
    w.cylinder(p+up*13.77,.99,.97,.12,18,.46);
    w.cylinder(p+up*13.89,.97,.68,.32,18,.38);
    w.cylinder(p+up*14.21,.68,.51,.90,18,.38);
    w.cylinder(p+up*15.11,.51,.31,.18,18,.42);
    w.box(p+up*15.87,{3.96,3.96,.24},.57);
    w.cylinder(p+up*15.99,3.08,.21,3.9,4,.32,pi/4);
    pinnacle(w,p+up*19.82,.29,1.70);
    w.begin("F01.Transfer",1);
    course(w,plaza,2.48,.36,.51,12);
    course(w,plaza+up*.36,2.11,.24,.74,12);
    w.cylinder(plaza+up*.60,1.80,1.22,.77,12,.44);
    course(w,plaza+up*1.37,1.35,.18,.66,12);
    w.cylinder(plaza+up*1.87,.016,.86,1.91,6,.63);
    w.cylinder(plaza+up*3.78,.86,.01,1.19,6,.84);
    for(int i=0;i<6;i++){
        V a=spoke(i*pi/3)*1.44;
        w.beam(plaza+a+up*.71,plaza+a*.76+up*2.5,.113,.151,.46);
    }
}
void ironPalace(World& w){
    w.begin("F01.Palace",1);
    V c=palace;
    constexpr double r=29.8;
    constexpr int cells=48;
    for(int i=0;i<cells;i++){
        double a=i*turn/cells,b=(i+1)*turn/cells;
        V u=spoke(a),v=spoke(b),p=c+u*r,q=c+v*r;
        bool open=i>=34&&i<38;
        double h=open?15.:0.;
        w.beam(p+up*(h+24)*.5,q+up*(h+24)*.5,1.41,24-h,.295);
        w.beam(p+up*24.14,q+up*24.14,2.69,.74,.501);
        w.beam(p+up*22.91,q+up*22.91,1.83,.92,.20);
        if(!open){
            w.beam(p+up*.71,q+up*.71,2.52,1.44,.365);
            w.beam(p+up*2.48,q+up*2.48,1.93,.65,.21);
            w.beam(p+up*16.57,q+up*16.57,1.82,.71,.43);
            if(i%2==0) column(w,p+u*.42,.736,22.72,.38);
            V mid=(p+q)*.5+unit(u+v)*.716;
            w.box(mid+up*10.12,{.092,1.69,9.82},.124,(a+b)*.5);
            V across=spoke((a+b)*.5+pi/2);
            band(w,mid+up*15.03,across,.031,.831,.11,0,pi,10,.145);
            band(w,mid+up*15.03,across,.85,1.076,.19,0,pi,10,.426);
            for(int sign:{-1,1})
                w.box(mid+across*(sign*.884)+up*10.12,{.18,.111,9.82},.39,(a+b)*.5);
            w.box((p+q)*.5-unit(u+v)*.75+up*12.57,{.10,2.02,9.31},.16,(a+b)*.5);
        }
        if(i%3==0 && i!=36){
            column(w,c+u*27.25,1.03,21.18,.43);
            w.beam(c+u*27.25+up*21.2,c+u*28.91+up*24.12,1.5,1.7,.31);
        }
    }
    w.begin("F01.PalaceVault",1);
    roofRing(w,c,31.65,29.17,24.18,.96,.39,72);
    dome(w,c+up*24.5,29.94,28.3,72,14,.228);
    for(int side:{-1,1}){
        V p=c+V{side*34.,-6,0};
        course(w,p,9.38,15.51,.31,32);
        course(w,p+up*15.51,10.1,1.12,.50,32);
        dome(w,p+up*16.63,9.64,10.21,36,8,.243);
        for(int j:{-1,1}){
            V spireBase=c+V{side*(j<0?31.:23.),j*23.,0};
            double tall=j<0?42.:48.;
            w.cylinder(spireBase,4.12,2.63,tall,12,.29);
            for(double h:{1.,12.,tall-5.,tall-.68})course(w,spireBase+up*h,h<13?4.16:3.41,1.05,.423,12);
            pinnacle(w,spireBase+up*(tall+.36),3.37,j<0?24.:26.);
        }
    }
    w.begin("F01.IronGate",1);
    V door=c-north*30.64;
    for(int side:{-1,1}){
        V q=door+east*(side*8.54);
        w.box(q+up*8.5,{3.81,6.43,17.},.346);
        for(int k:{-1,1})column(w,q+east*(k*1.08)-north*3.31,.821,10.12,.44);
        w.box(q+up*17.37,{4.71,6.87,.73},.59);
        pinnacle(w,q+up*17.73,1.42,7.19);
        w.box(door+V{side*6.87,2.68,5.61},{1.23,3.95,11.22},.177);
        lightpost(w,q-north*5.42,5.34);
    }
    for(int k=0;k<4;k++)
        band(w,door+V{0,-3.23+.56*k,9.04},east,5.43+k*.52,6.11+k*.52,.83,0,pi,27,k%2?.323:.645,.008);
    band(w,door+up*8.87,east,5.60,8.65,4.32,0,pi,35,.39);
    w.beam(door+V{-9.5,-3,16.85},door+V{0,-3.,20.45},1.12,.97,.53);
    w.beam(door+V{9.5,-3,16.85},door+V{0,-3.,20.45},1.12,.97,.53);
    w.begin("F01.Stela",1);
    for(int k=0;k<3;k++)
        w.box(c+V{0,6.,.185+k*.37},{16.1-k*1.2,5.64-k*.82,.37},.42+.075*k);
    w.box(c+V{0,6.,6.81},{12.33,2.53,11.47},.164);

    w.box(c+V{0,6.,12.76},{13.53,3.46,.67},.48);
    w.box(c+V{0,6.,13.3},{12.58,2.81,.53},.25);
    circle(w,c,17.72,.38,.003,.321);
    for(int sign:{-1,1})for(int j=-2;j<=2;j++){
        column(w,c+V{sign*14.,7.4*j,0},.62,12.84,.46);
        lightpost(w,c+V{sign*8.69,8.*j,0},3.74);
        if(j<2) arcSpan(w,c+V{sign*14.,7.4*j,0},c+V{sign*14.,7.4*(j+1),0},12.8,.64,.95,.55);
        else w.box(c+V{sign*14.,0,16.78},{1.39,31.6,.58},.40);
    }
}
void axisRoad(World& w){
    w.begin("F01.Avenue",1);
    for(int sign:{-1,1}){
        for(int j=0;j<10;j++){
            V p=plaza+V{10.2*sign,51.4+j*4.45,0};
            w.box(p+up*1.68,{2.91,4.59,2.67+.38*std::sin(j)},.31);
            w.box(p+up*.61,{3.25,4.60,1.22},.48);
        }
        for(int j=0;j<5;j++){
            V p=plaza+V{7.89*sign,52.+j*9,0};
            lightpost(w,p,4.3);
            w.box(p+V{sign*2.64,3.02,.415},{2.92,6.79,.83},.58);
            w.box(p+V{sign*2.64,3.02,.96},{3.01,6.91,.26},.37);
            for(int k=0;k<4;k++) w.cylinder(p+V{sign*2.72,k*1.59+.6,1.09},1.30,.86,.98,7,.298,j*1.075);
        }
    }
    for(int j=0;j<39;j++){
        V p=plaza+V{0,47.+j*1.39,0};
        for(int k=-4;k<=4;k++)
            w.box(p+V{k*1.521,0,.001},{1.48,1.363,.001},.497+.071*std::cos(j*5.57+k*.61));
    }
    // A pair of small seats make the player-scale side lane legible.
    for(int side:{-1,1})for(int j=0;j<3;j++){
        V p=plaza+V{16.*side,54.+j*8.,0};
        for(int k:{-1,1}) w.box(p+V{0,1.27*k,.23},{.74,.31,.46},.38);
        w.box(p+up*.508,{.92,3.68,.13},.52);
        w.box(p+V{.41*side,0,.87},{.09,3.63,.74},.32);
    }
}
}
void buildCapital(World& w){forum(w);clock(w);ironPalace(w);axisRoad(w);}
} // namespace ain
