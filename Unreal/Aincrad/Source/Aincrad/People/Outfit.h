#pragma once
#include "People/Performance.h"

namespace ain::people::tailoring {
struct Finish { uint32_t rgb; float rough=.8f,metal=0; };
inline V between(V a,V b,double f){return a+(b-a)*f;}
inline Basis orient(V z,V right){
    z=unit(z);
    V y=unit(cross(z,right));
    if(length(y)<.5)y=unit(cross(z,std::abs(z.y)<.8?Y:X));
    return {cross(y,z),y,z};
}
inline uint32_t tint(uint32_t c,double f){
    auto channel=[&](int n){return uint32_t(std::min(255.,double(c>>n&255)*f+.5))<<n;};
    return channel(16)|channel(8)|channel(0);
}
struct Cutter {
    Mesh& mesh;
    const BodyPose& p;
    int role;
    bool fine;
    double s;
    Finish hide{0x603e2d,.59f}, dark{0x392922,.65f}, welt{0x956641,.54f},
           steel{0x889095,.36f,.88f}, brass{0xb4945c,.42f,.8f},
           iron{0x485158,.45f,.74f}, wool{0x202d39}, shirt{0xbba37b}, skirt{0x32625e};
    bool bespoke=false,withApron=true,withPouch=true;
    // Tangents from the actual cut include pleats and folds. Average the duplicate UV seam.
    template<class F> void cut(int n,int m,Finish mat,F point,bool wrap=true){
        auto first=uint32_t(mesh.vertices.size());
        auto at=[&](int i,int j)->Vertex&{return mesh.vertices[first+i+j*(n+1)];};
        for(int j=0;j<=m;++j)for(int i=0;i<=n;++i){
            V a=point(double(i)/n,double(j)/m);
            double u=i?at(i-1,j).u+length(a-at(i-1,j).position):0;
            double v=j?at(i,j-1).v+length(a-at(i,j-1).position):0;
            double fade=1+.038*std::sin(39*u+13*v)*std::cos(20*v)+.022*std::cos(81*v-31*u);
            double scuff=mat.rough<.7f?std::max(0.,cos(95*u+63*v)*sin(37*v)-.67):0;
            mesh.add({a,{},u,v,tint(mat.rgb,fade+scuff*.19),float(mat.rough+scuff*.12),mat.metal});
            if(i&&j){uint32_t d=first+i+j*(n+1);mesh.quad(d-n-2,d-n-1,d,d-1);}
        }
        for(int j=0;j<=m;++j)for(int i=0;i<=n;++i){
            V du=at(i==n?(wrap?1:n):i+1,j).position-at(i?i-1:(wrap?n-1:0),j).position;
            V dv=at(i,std::min(j+1,m)).position-at(i,std::max(j-1,0)).position;
            at(i,j).normal=unit(cross(du,dv));
        }
    }
    // Closed rolled borders, rivets, buckles and the satchel share this rounded section.
    void pad(V c,Basis b,double x,double y,double z,Finish mat,double power=1,int n=8){
        auto shape=[&](double a){return std::copysign(std::pow(std::abs(a)<1e-9?0.:std::abs(a),power),a);};
        cut(n,4,mat,[&](double u,double v){
            double a=2*pi*u,h=(v-.5)*3.139;
            return c+b.world({x*shape(cos(a))*shape(cos(h)),y*shape(sin(a))*shape(cos(h)),z*shape(sin(h))})*s;
        });
    }
    void rod(V a,V b,double r,Finish f){
        Basis frame=orient(b-a,p.chest.x);
        cut(6,1,f,[&](double u,double v){return between(a,b,v)+frame.world(radial(u*2*pi))*(r*s);});
    }
    void dress(){
        bool lady=role==1,smith=role==2,guard=!role;
        if(!bespoke){
            if(lady)wool=shirt;
            if(smith){wool={0x776955};hide={0x54392a,.68f};}
        }
        const Basis C=p.chest,P=p.pelvis;
        int N=fine?40:(lady?20:16),L=fine?18:(lady?11:8);
        // Natural waist is the datum shared by the coat, apron and belt.
        V W=p.waist;
        double width=lady?.136:smith?.174:.154,depth=lady?.099:smith?.126:.111;
        auto body=[&](double a,double t,double offset){
            double x=cos(a),y=sin(a),h=smooth(t*2.2);
            V center=between(W,p.neck,t);
            double chest=sin(pi*t), shoulder=smooth((t-.5)/.29);
            double rx=width+.021*chest+.031*shoulder;
            double ry=depth+.013*chest+.003*shoulder;
            if(lady)ry+=.017*std::max(0.,y)*exp(-35*(t-.58)*(t-.58));
            double taper=smooth((t-.665)/.335);
            rx+=(.080-rx)*taper;ry+=(.069-ry)*taper;
            double d=offset+(.005*sin(9*a+t*4)+.004*sin(15*a-3*t)+.006*sin(32*t+3*sin(3*a)))*(.31+.69*(1-h));
            if(!guard){
                // Sloped shoulder and a curved armscye under the sleeve head.
                rx+=.021*exp(-95*(t-.789)*(t-.789))*x*x;
                ry-=.008*exp(-35*(t-.821)*(t-.821));
                d+=.004*sin(8*a-11*t)*sin(t*pi);
                d+=.006*sin(12*a+4*sin(t*5))*exp(-28*(t-.22)*(t-.22));
            }
            V local{x*(rx+d),y*(ry+d),-.024*x*x*taper};
            if(!guard)local.z+=.017*x*x*exp(-58*(t-.77)*(t-.77));
            return center+between(P.world(local),C.world(local),h)*s;
        };
        if(!bespoke)standardUpper(body,N,C,guard,lady,smith);
        lower(body,guard,lady,smith,N,L,C,P,W,width,depth);
    }
    template<class Surface>void standardUpper(Surface body,int N,Basis C,bool guard,bool lady,bool smith){
        cut(N,fine?24:8,wool,[&](double u,double t){return body(2*pi*u,guard?t*.934:t*.855,0);});
        auto strip=[&](double start,double end,double half,Finish mat,double lift){
            cut(fine?6:2,fine?16:8,mat,[&](double u,double t){
                if(!guard)t*=.855;
                double a=start+(end-start)*t+(2*u-1)*half;
                return body(a,t,lift+.003*sin(pi*u));
            },false);
        };
        strip(pi*.5,pi*.5,.066,guard?Finish{0x303e47}:dark,.003);
        if(guard){
            strip(2.62,.56,.143,hide,.01);
            strip(3.66,5.72,.143,hide,.01);
            for(double edge:{-.121,.121}){
                strip(2.62+edge,.56+edge,.007,welt,.014);
                strip(3.66+edge,5.72+edge,.007,welt,.014);
            }
        }
        if(smith){
            strip(.71,1.04,.13,dark,.006);strip(2.43,2.10,.13,dark,.006);
            cut(14,8,hide,[&](double u,double v){return body(pi*.5+(u-.5)*(2.25-v),v*.715,.012);},false);
        }
        if(fine){
            // Top-stitch on the doublet placket and the shoulder strap.
            for(int j=0;j<28;++j){
                double t=.026+j*.029;
                auto seam=[&](double h){
                    double a=guard?2.62-2.06*h+.096:pi*.5+.048;
                    return body(a,h,guard?.016:.007);
                };
                rod(seam(t),seam(t+.014),.00094,guard?welt:Finish{0xc3a377});
            }
            if(guard){
                for(double t:{.32,.41}){
                    double a=2.62-2.06*t;
                    rod(body(a-.14,t-.017,.017),body(a+.14,t+.017,.017),.0035,brass);
                }
                for(double side:{-1.,1.}){
                    double a=2.62+side*.14;
                    rod(body(a-2.06*.32,.32-.017*side,.017),body(a-2.06*.41,.41-.017*side,.017),.0028,brass);
                }
            }
            if(smith)for(double side:{-1.,1.})
                pad(body(pi*.5+side*.46,.68,.018),C,.01,.006,.01,brass);
        }
        if(fine&&!smith)for(int j=1;j<=6;++j){
            double t=j*.126;
            pad(body(1.58,t,.009),C,.006,.004,.006,guard?brass:dark);
        }
        // Bias-wrapped cowl. The lower edge droops over the sternum.
        // The neck cut is in skull space. Fold the standing collar back inside it.
        auto collar=[&](double a,double v){
            double x=cos(a),y=sin(a),front=std::max(0.,y);
            double radius=lady?.063:guard?.067:.082;
            double rim=smooth((v-.69)/.31);
            double h=.009*sin(3*a+.5)+.004*sin(6*a+2*v);
            V bottom=body(a,.789-.045*front,-.003);
            if(!guard)bottom=body(a,.855,0);
            double r=radius+(guard?0.:.021*std::max(0.,-y)*sin(pi*v))+.005*sin(4*a+v)+.007*sin(v*pi)-.027*rim;
            V rolled=p.eyes+p.skull.world({r*x,-.088+(r-.004)*y,-(guard?.152:.133)-.011*front+.008*sin(v*pi)+h*.42-.024*rim})*s;
            double f=std::min(v/.75,1.);
            V crown=body(a,.943,.001)+C.z*(.005*s);
            if(!guard)crown=crown+C.world({.033*x,-.031*std::max(0.,-y),0})*s;
            return between(between(bottom,crown,f),between(crown,rolled,f),f);
        };
        cut(N,fine?14:6,guard?Finish{0x51473a}:wool,[&](double u,double v){return collar(2*pi*u,v);});
        if(fine&&!guard){
            cut(N,2,lady?Finish{0x8a704e}:dark,[&](double u,double v){
                return collar(2*pi*u,.621+.022*v)+C.world(radial(2*pi*u))*(.0015*s);
            });
        }
        if(!guard){
            // Reinforced shoulder seams are sewn along the bias toward the sleeve heads.
            if(fine)for(double side:{-1.,1.}){
                cut(2,14,lady?Finish{0x978262}:Finish{0x574634},[&](double u,double v){
                    double a=(side>0?0.:pi)+(.043*u-.021)+.19*sin(pi*v);
                    return body(a,.736+.171*v,.003);
                },false);
            }
        }
        if(guard){
            // A single bias-cut wrap. The throat follows the head, the trailing end
            // is anchored below the left clavicle. Diagonal folds converge at the tuck.
            auto wrap=[&](double a,double t){
                double x=cos(a),y=sin(a),front=std::max(0.,y);
                double tuck=exp(-9*(1-cos(a-2.42)));
                double v=smooth((t-.74)/.26),b=smooth(t/.19);
                double h=(t-.11)/.72;
                double path=h+.132*sin(a*2+.2)+.22*x+.053*cos(a*3-4*h);
                double pleat=(.009*sin(path*17)+.003*sin(32*path+.7)+.003*sin(a*9+t*5))*(1-.65*tuck)*(1-.95*smooth((t-.63)/.19));
                double r=.162-.058*t+.022*sin(t*pi)+pleat-.021*tuck-.032*(1-b)-.049*v;
                r-=.009*front*smooth((t-.52)/.3);
                // Pinched folds running from the tuck toward the opposite shoulder.
                double crease=t-.62-.115*x-.052*sin(3*a);
                r+=front*(.009*exp(-420*crease*crease)-.010*exp(-780*(crease-.062)*(crease-.062)));
                double z=-.078+.147*t-.083*front*front*(1-t)-.041*x*(1-t)+.012*sin(3*a+t*3)
                      -.028*tuck-.020*v+.015*(1-b);
                V low=p.neck+C.world({x*r,y*r*.96,z})*s;
                V high=p.eyes+p.skull.world({x*r,-.082+y*r*.95,-.10-.035*front-.011*x-.033*v+pleat*.4-.012*std::max(0.,-y)})*s;
                return between(low,high,smooth((t-.52)/.32));
            };
            cut(fine?52:20,fine?26:9,Finish{0x6e6050,.92f},[&](double u,double t){return wrap(2*pi*u,t);});
            cut(fine?52:20,1,Finish{0x574939,.91f},[&](double u,double v){
                double a=2*pi*u;
                return between(wrap(a,.827),p.eyes+p.skull.world({.039*cos(a),-.084+.035*sin(a),-.134})*s,v);
            });
        }
    }
    template<class Surface>void lower(Surface body,bool guard,bool lady,bool smith,int N,int L,Basis C,Basis P,V W,double width,double depth){
        // Linen breeches continue over the hips and meet the waistband under the coat.
        cut(N,6,Finish{0x403b37},[&](double u,double v){
            double a=2*pi*u,r=.002+.998*std::min(1.,sqrt(v*3.8));
            return between(p.hip-P.z*(.069*s),W,v)+P.world({.161*r*cos(a),.103*r*sin(a),0})*s;
        });
        auto hem=[&](double a,double t,double extra){
            double x=cos(a),y=sin(a),f=1-t;
            double reach=std::max(.01,length(p.hip-W)/s);
            double motion=std::max(0.,dot(unit(p.knee[0]-p.thigh[0]),P.y)*(.5-.5*x))+
                          std::max(0.,dot(unit(p.knee[1]-p.thigh[1]),P.y)*(.5+.5*x));
            double lift=guard?.06*motion*std::max(0.,y):0.;
            double drop=f*(reach+(lady?.75:smith?.35:.37)-lift);
            double d=drop-reach;
            double pleat=(.019*sin(10*a+2*f)+.013*sin(15*a-f)+.005*sin(6*a))*f;
            double rx=width+.066*smooth(drop/.18)+(lady?.082:.043)*f+extra+pleat;
            double ry=depth+.051*smooth(drop/.18)+(lady?.085:.051)*f+extra+pleat;
            double weight=smooth(.5+x*1.1);
            V center=between(W,p.hip,sat(drop/reach));
            if(d>0){
                auto deflect=[&](int i){
                    V upper=p.knee[i]-p.thigh[i],lower=p.ankle[i]-p.knee[i];
                    double u=d*s/length(upper);
                    double bend=std::max(0.,(d*s-length(upper))/length(lower));
                    V articulated=upper*std::min(u,1.)+lower*bend;
                    if(lady){
                        double mix=.5*(u+bend);
                        return between((upper+lower)*(mix*.70),articulated,.48);
                    }
                    return guard?between(-P.z*d,articulated,.76):articulated;
                };
                center=center+between(deflect(0),deflect(1),weight);
            }
            if(lady)center=center-P.z*(.014*f);
            double notch=guard?(.075*pow(std::max(0.,y),24)+.052*pow(std::max(0.,-y),14))*f*f:0;
            V fabric=center+P.world({rx*x,ry*y,notch+f*(.012*sin(5*a)+.006*sin(9*a))})*s;
            if(guard||smith)for(int side=0;side<2;++side){
                V leg=p.knee[side]-p.thigh[side];
                double along=sat(dot(fabric-p.thigh[side],leg)/dot(leg,leg));
                V delta=fabric-(p.thigh[side]+leg*along);
                double dist=length(delta)/s;
                double clearance=.106+.009*(1-along)+.021*smooth((along-.67)/.33)+extra;
                if(dist<clearance)fabric=fabric+unit(delta)*((clearance-dist)*s);
            }
            return fabric;
        };
        int sections=fine?56:(lady?28:20);
        // A hip-length arming doublet, with a separate hanging back panel.
        // The fronts terminate above hip flexion. The leg defences articulate with the thighs.
        auto jacket=[&](double u,double v,double extra){
            double f=1-v,a=pi*.5+2*pi*u+(.111-.222*u)*f;
            double x=cos(a),y=sin(a);
            double rise=std::max(0.,y)*(.010+.033*std::max(0.,dot(unit(p.knee[x>0]-p.thigh[x>0]),P.y)));
            double fold=f*(.005*sin(10*a+f)+.003*sin(17*a-2*f))+extra;
            return between(W,p.hip,f)+P.world({x*(width+.029*f+fold),y*(depth+.032*f+fold),
                f*(rise-.012+.007*sin(4*a))})*s;
        };
        if(guard||smith){
            cut(N,fine?9:5,wool,[&](double u,double v){return jacket(u,v,0);},false);
            cut(N,2,dark,[&](double u,double v){return jacket(u,.066*v,.002);},false);
            cut(N,1,dark,[&](double u,double v){return jacket(u,.026*(1-v),-.009*(1-v));},false);
            for(double j:{.0,.982})cut(2,6,hide,[&](double u,double v){return jacket(j+.018*u,v,.003);},false);
        }
        if(guard){
            auto tail=[&](double u,double v,double off){
                double x=2*u-1,f=1-v;
                double ripple=.014*sin(12*x+f)+.008*sin(21*x-2*f);
                double sweep=std::max(0.,-dot(unit(p.knee[x>0]-p.thigh[x>0]),P.y));
                return between(W,p.hip,std::min(1.,f*3))+P.world({x*(.147+.052*f),
                    -.111-.063*f+.043*x*x+f*ripple-off-.19*sweep*f*f,
                    -.274*smooth((f-.32)/.68)+f*(.062*x*x+.016*sin(6*x))})*s;
            };
            cut(fine?30:12,fine?14:6,wool,[&](double u,double v){return tail(u,v,0);},false);
            cut(fine?30:12,2,dark,[&](double u,double v){return tail(u,.058*v,.002);},false);
        }else{
            if(lady){
                cut(sections,fine?16:7,skirt,[&](double u,double v){return hem(2*pi*u,v,0);});
                cut(sections,2,Finish{0x224542},[&](double u,double v){return hem(2*pi*u,.032*v,.003);});
            }
            if(withApron){
            auto apron=[&](double u,double v,double off){
                double x=1-2*u,f=1-v;
                if(lady)return hem(pi*.5-x*(1.16-.3*f),.146+.854*v,.015+off);
                double a=x*1.18,round=smooth(f*3.9);
                double ripple=(.009*sin(8*x+f*2)+.005*sin(13*x-3*f)+.003*sin(f*27+3*x))*round;
                double advance=std::max(0.,dot(unit(p.knee[x>0]-p.thigh[x>0]),P.y));
                return W+P.world({sin(a)*(.184+.029*round)+.015*f,
                   .144*cos(a)+round*(.047+.032*x*x)+ripple+off+.29*f*f*advance,
                   -.505*f+f*(.036*x*x+.009*sin(x*5)+.011*x)})*s;
            };
            int strips=fine?32:14;
            cut(strips,fine?21:9,hide,[&](double u,double v){return apron(u,v,0);},false);
            cut(strips,2,dark,[&](double u,double v){return apron(u,.025*v,.002);},false);
            cut(strips,1,dark,[&](double u,double v){return apron(u,0,(v-1)*.006);},false);
            for(double edge:{0.,1.}){
                cut(2,fine?21:9,dark,[&](double u,double v){return apron(edge+.019*(u-edge),v,.002);},false);
                cut(1,fine?21:9,dark,[&](double u,double v){return apron(edge,v,-.006*std::abs(edge-u));},false);
            }
            if(fine&&lady){
                // Scalloped hem stitches on the linen apron.
                for(int j=0;j<36;++j)rod(apron(.028+j*.026,.046,.0025),apron(.041+j*.026,.046,.0025),.00091,welt);
            }
            if(fine&&smith){
                // Patch pocket follows the apron instead of hanging from the belt.
                cut(13,8,dark,[&](double u,double v){return apron(.17+.34*u,.38+.287*v+.016*u,.004+.009*sin(pi*u)*v);},false);
                cut(13,2,welt,[&](double u,double v){return apron(.17+.34*u,.65+.015*v+.016*u,.005+.009*sin(pi*u));},false);
                for(double u:{.19,.49})pad(apron(u,.638+.016*u,.009),P,.006,.004,.006,brass);
            }
            }
        }
        auto belt=[&](double a,double t,double off){
            return W+P.world({cos(a)*(width+.017+off),sin(a)*(depth+.022+off),.051*(t-.55)+.006*cos(a)})*s;
        };
        // Turn the belt edges back into the garment. The lining closes the gap during a twist.
        cut(N,3,dark,[&](double u,double t){return belt(u*2*pi,t,0);});
        for(int edge=0;edge<2;++edge)cut(N,2,dark,[&](double u,double v){
            double a=u*2*pi;
            V anchor=edge?body(a,.058,-.012):lady?hem(a,.963,-.012):jacket((a-pi*.5)/(2*pi),.83,-.01);
            return between(belt(a,edge,0),anchor,edge?v:1-v);
        });
        for(double h:{.04,.91})cut(N,1,welt,[&](double u,double t){return belt(u*2*pi,h+.044*t,.001);});
        if(fine){
            for(double a:{.22,.85,2.25,3.53,5.18}){
                cut(4,4,hide,[&](double u,double t){return belt(a+(u-.5)*.104,t*1.2-.1,.005+.002*sin(u*pi));},false);
                pad(belt(a,.77,.008),P,.004,.004,.004,brass);
            }
            for(double a:{1.11,1.23,1.35})pad(belt(a,.48,.001),P,.004,.003,.004,Finish{0x17110e});
        }
        V buckle=belt(pi*.5,.5,.003);
        pad(buckle-P.y*(.004*s),P,.044,.007,.027,hide,.4);
        for(double sign:{-1.,1.}){
            V side=P.x*(.038*s),up=P.z*(.025*s);
            rod(buckle+side*sign-up,buckle+side*sign+up,.004,brass);
            rod(buckle+up*sign-side,buckle+up*sign+side,.004,brass);
        }
        rod(buckle-P.x*(s*.04),buckle+P.x*(s*.009),.003,brass);
        double ba=2.66;
        if(withPouch){
        Basis bagB{P.x*sin(ba)-P.y*cos(ba),P.x*cos(ba)+P.y*sin(ba),P.z};
        V bag=belt(ba,0,.044)-P.z*(.052*s);
        pad(bag,bagB,.079,.038,.065,hide,.48,12);
        pad(bag+bagB.world({0,.029,.023})*s,bagB,.08,.018,.036,dark,.48,12);
        if(fine){
            pad(bag+bagB.world({0,.048,.005})*s,bagB,.013,.005,.039,hide,.52);
            for(int j=-5;j<=5;++j){
                V a=bag+bagB.world({.011*j,.046,-.004+.00038*j*j})*s;
                rod(a,a+bagB.x*(s*.006),.0011,welt);
            }
        }
        pad(bag+bagB.y*(.054*s),bagB,.009,.005,.009,brass);
        }
        for(int i=0;i<2;++i){

            V A=p.ankle[i],K=p.knee[i],H=p.thigh[i],S=p.shoulder[i],E=p.elbow[i],R=p.wrist[i];
            Basis calf=orient(K-A,P.x),thigh=orient(H-K,calf.x);
            Basis foot;
            foot.y=unit(p.toe[i]-A+calf.z*(.076*s));
            foot.x=unit(cross(foot.y,calf.z));foot.z=cross(foot.x,foot.y);
            // A continuous folded knee insert keeps the boot mouth closed at full flexion.
            if(!lady)pad(K,orient(calf.z+thigh.z,calf.x),.067,.072,.076,Finish{0x413a33},.88,fine?14:8);
            // Last narrows at the arch and widens across the metatarsals.
            auto shoe=[&](double u,double t,bool sole){
                double a=2*pi*u,b=sin(a),x=cos(a);
                double h=(sole?.024*t:.022+.095*t*(.7-.46*b));
                double round=sole?1.:1-.13*t*t-.81*pow(t,6);
                double y=.055+.134*b*round-.057*pow(t,3)*(!sole);
                return A+foot.world({x*(.058+.009*b-.009*cos(5*b))*round,y,h-.087})*s;
            };
            cut(L,2,Finish{0x251e19},[&](double u,double t){return shoe(u,t,true);});
            cut(L,6,dark,[&](double u,double t){return shoe(u,t,false);});
            cut(L,1,dark,[&](double u,double t){return between(A-foot.z*(s*.087),shoe(u,0,true),.001+.999*t);});
            if(!lady)cut(L,12,Finish{0x403b37},[&](double u,double t){
                double a=u*2*pi,r=.063+.016*t+.006*sin(4*t)+.003*sin(19*t+3*sin(a));
                Basis trouser=orient(between(calf.z,thigh.z,smooth(t*4)),thigh.x);
                return between(K,H,t*1.01-.04)+trouser.world({r*cos(a),1.1*r*sin(a),0})*s;
            });
            if(guard){
                // Three overlapped, leather-backed tassets sit on each moving thigh.
                for(int row=0;row<3;++row){
                    auto defence=[&](double u,double v,double lift){
                        double t=.48+row*.142+.182*v;
                        double a=pi*(u*1.03-.015)+(i?-.54:.54);
                        double r=.087+.004*row-.004*v+lift;
                        return between(K,H,t)+thigh.world({r*cos(a),r*1.06*sin(a),.019*(1-sin(pi*u))})*s;
                    };
                    cut(L,fine?4:2,row==2?wool:Finish{0x28333b,.66f},[&](double u,double v){return defence(u,v,0);},false);
                    if(fine){
                        cut(L,1,dark,[&](double u,double v){return defence(u,.088*v,.001);},false);
                        for(double u:{.14,.86})pad(defence(u,.24,.002),thigh,.004,.004,.004,brass);
                    }
                }
            }
            auto boot=[&](double a,double t,double off){
                double r=.052+.021*sin(3.1*t)+.012*t+.004*sin(28*t+2*sin(a))*(1-t)+off;
                return between(A,K,t)+calf.world({r*cos(a),r*1.09*sin(a)-.008*sin(t*pi),0})*s;
            };
            cut(L,10,dark,[&](double u,double t){return boot(u*2*pi,t*(lady?.54:1.01)-.08,0);});
            for(double h:{.11,.73,.845})if(!lady||h<.4)cut(L,3,hide,[&](double u,double t){return boot(u*2*pi,h+t*.076,.004+.003*sin(t*pi));});
            if(fine&&!lady){
                for(double h:{.11,.73}){
                    double a=i?.68:2.46;
                    for(double dh:{.008,.066})rod(boot(a-.17,h+dh,.009),boot(a+.17,h+dh,.009),.0022,brass);
                    for(double da:{-.17,.17})rod(boot(a+da,h+.008,.009),boot(a+da,h+.066,.009),.0022,brass);
                }
                cut(2,12,hide,[&](double u,double t){return boot(4.68+u*.085,.12+.74*t,.002);},false);
            }
            if(guard){
                Basis knee=orient(calf.z+thigh.z,calf.x);
                auto poleyn=[&](double u,double t,double lift){
                    double a=pi*(u*1.08-.04),ridge=std::max(0.,1-std::abs(u-.5)*8);
                    double y=sin(a),x=cos(a),flare=sin(t*pi);
                    return K+knee.world({x*(.069+.014*flare),.012+y*(.061+.016*flare+lift+.016*ridge),
                        (t-.5)*(.118+.059*y)+.009*x*(i?1:-1)})*s;
                };
                cut(L,6,iron,[&](double u,double t){return poleyn(u,t,0);},false);
                for(double z:{0.,.945})cut(L,2,steel,[&](double u,double t){return poleyn(u,z+.055*t,.002);},false);
                if(fine){
                    for(double u:{.12,.88})pad(poleyn(u,.53,.003),knee,.005,.005,.005,brass);
                    for(int j=0;j<2;++j)cut(L,3,j?iron:steel,[&](double u,double t){
                        return poleyn(u,.02+.16*t,.003)-calf.z*(s*(.037-.014*j));
                    },false);
                }
            }
            V fore=unit(E-R),upper=unit(S-E);
            Basis arm=orient(upper,C.x);
            V axis=cross(upper,fore);
            V transported=arm.x+cross(axis,arm.x)+cross(axis,cross(axis,arm.x))/std::max(.0001,1+dot(upper,fore));
            Basis cuff=orient(fore,transported);
            auto sleeve=[&](double a,double t,double off){
                double q=smooth((t-.79)/.42);
                double along=bespoke && t>1.88?1.88+.177*smooth((t-1.88)/.44):t;
                V center=t<1?between(R,E,t):between(E,S,along-1);
                double w=lady?.90:smith?1.02:.98;
                double r=t<1?.041+.021*sin(t*2.66):.052+.023*smooth((t-1)/.84);
                r+=.006*exp(-42*(t-1.59)*(t-1.59))+.006*exp(-60*(t-.75)*(t-.75));
                if(lady)r+=.013*exp(-18*(t-.51)*(t-.51))+.007*exp(-20*(t-1.83)*(t-1.83));
                double crease=exp(-9*(t-1)*(t-1));
                double wrinkle=.0038*sin(7*a+t*4)+.002*sin(12*a+t*7)+
                    (.002+.004*crease)*sin(23*t+2.4*sin(2*a+t)+i)+.002*crease*sin(47*t+sin(3*a))
                    +.005*sin(5*a+t*7)*sin(3*t);
                r=(r+wrinkle*(t<1?.47:1))*w+off;
                if(bespoke)r*=1.-(guard?.164:.266)*smooth((t-1.1)/.7);
                if(t>1.94)r*=sqrt(std::max(.0001,1-pow((t-1.94)/.38,2)));
                Basis curve=orient(unit(between(fore,upper,q)),between(cuff.x,arm.x,q));
                center=center+((p.neck-S)*(bespoke?.37:.50)-C.z*(.012*s))*smooth((t-1.80)/.52);
                return center+curve.world({r*cos(a)*.96,r*sin(a)*(1+.085*sin(t*3)),0})*s;
            };
            cut(L,fine?39:15,wool,[&](double u,double t){return sleeve(2*pi*u,t*2.25+.07,0);});
            auto binding=[&](double lo,double hi,Finish f,double extra){
                cut(L,fine?4:2,f,[&](double u,double t){return sleeve(2*pi*u,lo+(hi-lo)*t,extra+.003*sin(pi*t));});
            };
            binding(.026,.19,hide,.005);
            cut(L,3,dark,[&](double u,double v){return sleeve(2*pi*u,.026+.021*(1-v),-.019*(1-v)+.005*v);});
            if(fine){
                for(double h:{.046,.16})binding(h,h+.009,welt,.008);
                cut(2,26,guard?Finish{0x161f28}:Finish{0x856b4a},[&](double u,double v){
                    return sleeve(4.58+.16*v+.039*u,.2+1.79*v,.0015);
                },false);
            }
            if(!lady){
                binding(.185,.79,hide,.005);
                for(double h:{.22,.63})binding(h,h+.086,dark,.011);
                if(guard&&fine){
                    for(double h:{.24,.58})for(double a:{.6,1.6,2.6}){
                        pad(sleeve(a+(i?pi:0),h,.021),cuff,.004,.004,.004,steel);
                    }
                }
                if(guard)cut(L,6,iron,[&](double u,double t){
                    return sleeve(2*pi*(.05+.46*u)+(i?pi:0),.17+t*(.52+.11*sin(pi*u)),.019);
                },false);
            }
            if(guard){
                // Shingled spaulder with a rolled edge and peened fasteners.
                for(int k=0;k<3;++k){
                    auto plate=[&](double u,double t,double extra){
                        double a=pi*(u-.5)*1.18+(i?0:pi),h=1.46+.19*k+.25*t;
                        double r=.092+.003*k-.009*t+.005*std::exp(-40*t)+extra;
                        return between(E,S,h-1)+(p.neck-S)*(.32*smooth((h-1.86)/.23))+arm.world({r*cos(a),r*sin(a),0})*s;
                    };
                    if(k==2){
                        // Return the upper rim into the padded sleeve, including its two side wings.
                        cut(L,fine?8:4,steel,[&](double u,double v){
                            V rim=plate(u,1,0);
                            V root=between(S,p.neck,.46)+C.z*(.002*s);
                            return between(rim,root,v*.995)+arm.z*(.033*s*sin(v*pi));
                        },false);
                    }
                    cut(L,4,k==2?steel:iron,[&](double u,double t){return plate(u,t,0);},false);
                    cut(L,1,steel,[&](double u,double t){return plate(u,.054*t,.001);},false);
                    if(fine)for(double u:{.17,.83})pad(plate(u,.35,.001),arm,.005,.005,.005,brass);
                }
            }
        }
    }
};
} // namespace ain::people::tailoring
namespace ain::people {
inline void outfit(Mesh& out,const BodyPose& p,int variant,bool detailed){
    tailoring::Cutter{out,p,variant,detailed,p.scale}.dress();
}
}
