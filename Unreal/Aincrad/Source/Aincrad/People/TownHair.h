#pragma once
#include "People/TownStyle.h"
#include "Play/Goldsmith.h"

namespace ain::people::town {
struct Coiffure {
    tailoring::Cutter tool;
    const BodyPose& p;
    Local id;
    const Identity& m;
    double clock;
    bool fine;
    using Surface=tailoring::Finish;
    const Surface gold{0xe4b969,.32f,.76f},jade{0x99d5c1,.30f,.12f},linen{0xe0d0b4,.74f},red{0xaa3023,.52f};
    Coiffure(Mesh& mesh,const BodyPose& pose,Local role,double time,bool near):
        tool{mesh,pose,0,near,pose.scale},p(pose),id(role),m(style(role)),clock(time),fine(near){}
    V H(V a)const{return headPoint(p,a);}
    void bead(V at,V size,Surface mat,double round=1.){
        tool.pad(H(at),p.skull,size.x,size.y,size.z,mat,round,fine?12:8);
    }
    void bar(V a,V b,double radius,Surface mat){tool.rod(H(a),H(b),radius,mat);}
    void lock(V a,V b,V c,V d,double w,double depth,V outward,uint32_t color,
              int divisions=10,double baseWidth=.38,bool strand=true){
        int rows=fine?divisions:std::max(4,divisions/2),cols=fine?8:5;
        auto path=[&](double t){return play::smith::spline(a,b,c,d,t);};
        Mesh& g=tool.mesh;
        auto start=unsigned(g.vertices.size());
        V old=outward;
        for(int j=0;j<=rows;++j){
            double t=double(j)/rows;
            const V dir=unit(path(std::min(1.,t+.01))-path(std::max(0.,t-.01)));
            V wide=unit(cross(dir,old));
            if(length(wide)<.7)wide=unit(cross(dir,std::abs(dir.z)<.9?Z:Y));
            V raised=unit(cross(wide,dir));old=raised;
            double width=baseWidth+(1.-baseWidth)*std::sin(pi*std::min(.5,t*1.57));
            double r=width*(.018+.982*std::pow(1.-smooth((t-.43)/.57),.62));
            for(int i=0;i<cols;++i){
                double ang=2*pi*i/cols;
                double x=std::sin(ang),y=std::cos(ang);
                V q=path(t)+(wide*(w*x)+raised*(depth*y))*r;
                double shine=std::pow(std::max(0.,y),2.);
                double tint=(.069+.34*gauss((t-.372-.056*x)/.085)+.153*x)*shine;
                if(i==0 && strand)tint+=.13;
                auto hue=tintMix(color,m.glint,strand?tint:0.);
                hue=tailoring::tint(hue,.79+.20*shine+.088*t);
                V n=unit(wide*(x*depth)+raised*(y*w)+dir*(t>.69?w*.6:0.));
                g.add({H(q),p.skull.world(n),0.,0.,hue,strand?.614f:.76f,0});
                if(j>0){
                    auto previous=start+(j-1)*cols+i,after=start+(j-1)*cols+(i+1)%cols;
                    g.quad(previous,after,after+cols,previous+cols);
                }
            }
        }
    }
    void cap(){
        double crown=id==Local::Warden?.014:id==Local::Orchard?.009:.0;
        auto base=[&](double a,double t,double extra){
            const double f=std::cos(a),x=std::sin(a);
            double polar=t*(1.926-.718*f-.125*f*f+.049*std::sin(a*4.));
            double ripple=.0024*std::sin(17.*a-3.*t)+.0022*std::cos(9*a+4*t);
            double side=.097+(id==Local::Potter?.007:.0);
            return V{(side+extra+ripple)*x*std::sin(polar)*m.width,
              -.061+(.109+extra+ripple)*f*std::sin(polar),
              .021+(.128+crown+extra+ripple)*std::cos(polar)};
        };
        tool.cut(fine?46:26,fine?22:11,Surface{m.hair,.63f},[&](double u,double t){
            return H(base(2*pi*u,.008+.992*t,.0));
        });
        const int n=fine?29:18;
        for(int j=0;j<n;++j){
            double a=2*pi*(j+.021*std::sin(j*11.))/n,side=std::sin(a);
            double s=side>0?1.:-1.;
            V end=base(a,1.,.002);
            bool male=!lady(id);
            if(std::cos(a)>.62)end.z+=male?.002:.011;
            else{
                end.z-=(male?.043:.046)+.02*std::sin(j*3.49);
                end.x+=side*(male?.014:.005);
            }
            if(id==Local::Warden){end.y-=.018;end.z+=.025;}
            V b=base(a-.28*s,.465,.020),c=base(a,.814,.019);
            lock(base(a-.73*s,.058,.002),b,c,end,.019+.003*std::sin(j*5.),.010,
                 unit({.12*side,.12*std::cos(a),1.}),m.hair,10,.45);
        }
    }
    void fringe(){
        const bool male=!lady(id);
        const double split=id==Local::Potter?-.028:id==Local::Warden?.039:id==Local::Orchard?-.018:
                           id==Local::Smith?-.007:id==Local::Bard?.009:.003;
        const bool wind=id==Local::Smith||id==Local::Orchard;
        for(double s:{-1.,1.}){
            double wave=id==Local::Warden?.018:id==Local::Herbalist?.007:.0;
            int n=male?8:6;
            for(int j=0;j<n;++j){
                double f=j/double(n-1),curl=std::sin(j*2.213+s*2.6);
                double flag=wind?.028:.0;
                double lengthZ=.024+.026*(1.-std::abs(f-.5)*2.)-.091*std::pow(f,4.);
                if(male)lengthZ-=.012;
                if(id==Local::Bard && j==1)lengthZ-=.064;
                if(id==Local::Potter&&j>=n-2)lengthZ-=.065;
                double z=lengthZ+.017*curl-flag*(.3+.54*std::sin(j*3.1));
                if(id==Local::Warden)z+=.026*(1.-f);
                if(id==Local::Potter)z+=.032*(1.-f);
                double x=split*(.87-.68*f)+s*(.009+.087*f);
                V end{x,.030-.059*std::pow(f,2.7),z};
                if(j==0){end.x=split+s*.006;end.z=wind?-.006:id==Local::Potter?.073:.038;}
                if(id==Local::Warden)end.x-=.068*(1.-f);
                if(id==Local::Bard)end.x+=s*.036*(1.-f);
                if(wind){
                    end.x+=s*.012*std::sin(5*f);
                    end.z+=.011;
                    if(id==Local::Smith)end.x-=.032*(1.-f);
                    if(id==Local::Orchard){end.x+=s*.008*(1.-f);end.z+=.014;}
                }
                if((id==Local::Herbalist||id==Local::Scout||id==Local::Courier)&&f<.77)
                    end.z+=.017;
                V a{split*.68+s*.029*f,-.078-.012*f,.149-.008*f+wave*.43};
                V b{split-s*.024+s*.056*f,.036,.155+.018*curl+wave};
                V c{split+.05*s+s*.04*f,.065-.045*f,.078+.022*curl+wave};
                if(id==Local::Warden){b.x-=.026;c.x-=.053*(1.-f);c.z+=.012;}
                if(id==Local::Herbalist||id==Local::Bard){c.x+=s*.032;c.z+=.014;}
                if(id==Local::Potter){b.x+=.006;c.x+=s*.029;}
                if(id==Local::Smith){b.x+=.034;c.x-=.019;c.z-=.015;}
                if(id==Local::Orchard){b.x+=s*.068;b.z+=.010;c.x-=s*.042;c.z-=.024;}
                if(id==Local::Scout){b.x+=s*.044;b.z+=.011;c.x+=s*.022;end.x+=s*.021;}
                if(id==Local::Courier)end.z-=.024*(1.-f);
                auto color=tintMix(m.hair,m.glint,.05+.065*std::sin(j*s+2.));
                lock(a,b,c,end,.009+.017*std::sin(pi*(f*.7+.09)),.0063,Y,color,16,.58);
                if(fine && j%2==0){
                    a.x+=.004*s;c.x+=.009*s;b.z+=.009;
                    lock(a,b,c,end+V{.009*s,.002,.013},.0016,.001,Y,tintMix(m.hair,m.glint,.34),14);
                }
            }
            for(int j=0;j<5;++j){
                double f=j*.25,w=.016+.007*std::sin(3.*f);
                double endZ=male?-.046:-.089;
                if(id==Local::Potter)endZ=-.112;
                if(id==Local::Bard||id==Local::Herbalist)endZ=-.142;
                V a{.047*s,-.063,.132},b{(.094+.013*f)*s,-.016-.048*f,.104};
                V c{(.096+.003*j)*s,.002-.06*f,.012};
                V d{(.071+.022*f)*s,.005-.058*f,endZ+.028*std::sin(j*1.74)};
                if(wind){d.x+=s*.024*std::sin(j*2.07);d.z+=.042;}
                if(id==Local::Warden){d.y-=.047;d.z+=.070;d.x+=s*.013;}
                if(id==Local::Smith)d.z+=.046;
                if(id==Local::Orchard){d.z+=.045;d.x+=s*.022;}
                if(id==Local::Courier||id==Local::Herbalist)d.z+=.035;
                if(id==Local::Scout && s<0)d.z+=.044;
                lock(a,b,c,d,w,.010,{s,.27,0},m.hair,12);
            }
        }
    }
    void mane(){
        const double swing=.012*std::sin(clock*1.79+int(id));
        if(id==Local::Herbalist||id==Local::Bard||id==Local::Potter){
            double fall=id==Local::Potter?.103:id==Local::Bard?.268:.396;
            for(int k=-6;k<=6;++k){
                double f=k/6.;
                double w=id==Local::Potter?.112:.124;
                V tip{w*f*.87+swing,-.176+.094*f*f,-fall+.047*f*f+.025*std::sin(4*k)};
                if(id==Local::Potter)tip.y+=.043;
                lock({.066*f,-.117,.092},{.094*f,-.184+.050*f*f,.067},
                     {w*f*1.08,-.194+.056*f*f,-.6*fall},tip,.028,.021,{0,-1,.1},m.hair,14,.85);
            }
            if(id==Local::Herbalist){
                bead({.046,-.103,.130},{.059,.057,.066},{m.hair,.56f});
                for(int j=0;j<5;++j){
                    double a=j*2*pi/5;
                    V l{.046+.061*std::cos(a),-.087,.12+.053*std::sin(a)};
                    lock({.0,-.126,.095},l+Y*.071+Z*.037,l-Y*.035+Z*.039,
                         {.069,-.15,.105},.026,.019,Y,m.hair,14,.73);
                }
            }
        }
        if(id==Local::Courier||id==Local::Bard){
            const double high=id==Local::Courier?.141:.045;
            V root{.042,-.155,high};
            for(int j=-5;j<=5;++j){
                double f=j/5.;
                const bool courier=id==Local::Courier;
                V tip{(courier?.23:.16)+.069*f+2*swing,-.298+.043*f,-(courier?.143:.298)+.029*std::sin(4*j)};
                lock(root,{(courier?.192:.107)+.091*f,-.22,high+.119+.026*f},
                     {(courier?.213:.115)+.057*f,-.275,high-.119},tip,.025,.019,{0.,-1.,.2},m.hair,16,.81);
            }
            bead(root,{.045,.036,.037},id==Local::Courier?red:gold);
            for(double s:{-1.,1.}){
                V edge{.134+.071*s,-.189,.154+s*.023};
                if(id==Local::Bard)edge.z-=.105;
                auto ribbon=id==Local::Courier?red:Surface{0x643758};
                lock(root,edge+Z*.046,edge-Z*.051,root,.019,.013,Y,ribbon.rgb,14,.41,false);
                if(id==Local::Courier)
                    lock(root,edge+Z*.025,{.221,-.178,.056*s},{.304+swing+s*.043,-.19,.057*s-.053},.017,.003,Y,
                        ribbon.rgb,15,.76,false);
                else lock(root,edge,{.145,-.215,-.104},{.152+swing,-.222,-.209+s*.022},.008,.004,Y,
                    gold.rgb,13,.67,false);
            }
        }
        if(id==Local::Scout){
            auto curve=[&](double t){
                return smith::spline({.028,-.151,.005},{.174,-.131,-.062},
                                     {.169,.119,-.138},{.105+swing,.104,-.348},t);
            };
            for(int i=0;i<3;++i){
                auto strand=[&](double t){
                    const double phi=15.8*t+2*pi*i/3.;
                    return curve(t)+V{.021*std::cos(phi),.014*std::sin(2.*phi),.002*std::sin(phi)};
                };
                tool.cut(fine?9:5,fine?54:25,Surface{tintMix(m.hair,m.glint,.23*i),.58f},[&](double u,double t){
                    V d=unit(strand(t+.002)-strand(t-.002));
                    V h=unit(cross(d,Y));
                    return H(strand(t)+(h*std::cos(u*2*pi)+cross(h,d)*std::sin(u*2*pi))*(.0211-.006*t));
                });
            }
            bead(curve(1.),{.029,.027,.023},{0x5c3627},.48);
            lock(curve(1.),curve(1.)-Z*.067,curve(1.)-Z*.082+X*.022,curve(1.)-Z*.117+X*.011,.027,.021,Y,m.hair,10,.78);
        }
    }
    void detail(){
        if(id==Local::Potter){
            V pivot{.095,-.008,.037};
            for(int n=-2;n<=2;n++)bead(pivot+V{.003*n,-.002*n,-.007*n},{.012,.014,.007},jade,.62);
            bar(pivot+Z*.018-X*.006,pivot-Z*.023+X*.014,.002,gold);
        }else if(id==Local::Herbalist){
            V bud{.083,.012,.043};
            bar({.113,-.04,.093},{-.021,-.131,.117},.0044,jade);
            bead({.107,-.036,.094},{.016,.01,.012},jade);
            for(int i=0;i<5;++i){
                double t=2*pi*i/5.;
                V dir=X*std::cos(t)+Z*std::sin(t),tip=bud+dir*.028;
                lock(bud,bud+Y*.008+dir*.009,tip+Y*.003,tip,.012,.006,Y,0xe4bdd8,7,.35,false);
            }
            bead(bud+Y*.008,{.006,.004,.006},gold);
        }else if(id==Local::Courier){
            V point{.091,-.039,.108};
            bead(point,{.008,.005,.019},gold);
            for(double k:{-1.,1.})lock(point,point+V{.021*k,.005,.015},point+V{.023*k,0,.022},
                point+V{.041*k,.005,.022},.009,.004,Y,gold.rgb,8,1.,false);
        }
        if(id==Local::Orchard||id==Local::Warden)return;
        for(double s:{-1.,1.}){
            if(s<0. && id==Local::Bard)continue;
            V ear{.086*s,-.013,-.026};
            bead(ear,{.004,.004,.005},gold);
            if(id==Local::Smith||id==Local::Scout)continue;
            V gem=ear+V{.005*s,.024+.004*std::sin(clock*2),id==Local::Bard?-.053:-.033};
            bar(ear,gem,.0014,gold);
            if(id==Local::Bard){
                bead(gem,{.007,.007,.007},gold);
                for(int j=-2;j<=2;++j)bar(gem,gem+V{j*.003,.004,-.032},.0017,gold);
            }else bead(gem,{.0059,.006,.011},id==Local::Courier?red:jade);
        }
    }
    void parting(){
        // Comb over the scalp instead of radiating every lock from the crown.
        // A tapered secondary strand shadows the edge of each broad panel.
        const double rootX[]={-.032,.011,.014,.028,-.038,-.009,.052,-.026};
        const int direction=id==Local::Warden||id==Local::Scout||id==Local::Herbalist?-1:1;
        const bool longSide=id==Local::Potter||id==Local::Bard||id==Local::Herbalist;
        for(int k=0;k<7;++k){
            double f=k/6.,side=direction;
            double length0=longSide?.09:.036;
            double width=id==Local::Warden?.016:.011;
            V a{rootX[int(id)]-.014*f*side,-.040,.145-.009*f};
            V b{a.x+.026*side,.049,.16+.024*f};
            V c{(.043+.035*f)*side,.080-.037*f,.056+.029*f};
            V d{side*(.008+.088*f),.038-.046*f,.024+.011*std::sin(8.1*f)-length0*f*f};
            if(id==Local::Warden){c.x-=.013;d.z+=.022*f;d.x+=.022;}
            if(id==Local::Bard||id==Local::Herbalist){d.x+=side*.021;d.z+=.030*(1.-f);}
            if(id==Local::Orchard){b.x+=.04;c.x-=.04;d.x-=.025;d.z+=.02;}
            if(id==Local::Courier||id==Local::Scout)d.z+=.034*(1.-f);
            auto color=tintMix(m.hair,m.glint,.07+.051*std::cos(4.1*k));
            lock(a,b,c,d,width+.004*f,.0048,Y,color,16,.71);
            if(fine)lock(a,b+Y*.005+Z*.004,c+V{.006*side,.009,.003},d+V{.011*side,.004,-.004},
                         .0016,.0008,Y,tintMix(color,m.glint,.29),15,.55);
        }
        if(longSide){
            for(double s:{-1.,1.}){
                V start{.066*s,-.015,.084};
                lock(start,{.097*s,.041,.033},{.036*s,.039,-.034},{.091*s,.018,-.133},
                    .0045,.0025,Y,m.hair,18,.61);
            }
        }
        if(id==Local::Smith||id==Local::Orchard||id==Local::Warden){
            for(double s:{-1.,1.})for(int i=0;i<4;++i){
                double v=i/3.;
                lock({s*.034,-.063,.14},{.098*s,-.095,.102-v*.043},
                    {.107*s,-.121,.018+.037*v},{(.124+.01*std::sin(v*4))*s,-.157,.047-.060*v},
                    .012,.007,{s,0,.7},m.hair,11);
            }
        }
    }
    void make(){cap();mane();fringe();parting();detail();}
};
}
