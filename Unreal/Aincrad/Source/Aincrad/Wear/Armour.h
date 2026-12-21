#pragma once
#include "Tailor.h"
namespace ain::wear {
struct Armour:Tailor{
    using Tailor::Tailor;
    bool metal(Zone z)const{return armor.at(z)==Layer::Plate;}
    bool pad(Zone z)const{return armor.at(z)!=Layer::Cloth;}
    static double groove(double x){
        double a=std::abs(std::sin(pi*x));return std::min(1.,a*4.);
    }
    static double wadding(double u,double v){
        double a=groove(u+v),k=groove(u-v);
        return .0029*a*k+.00195*std::abs(std::sin(pi*(u+v))*std::sin(pi*(u-v)));
    }
    void doublet(){
        for(int side:{0,1}){
            Zone part=side?Zone::Back:Zone::Chest;
            if(!pad(part))continue;
            double base=side?pi:0.;
            auto vest=[&](double u,double v,double offset){
                double a=2.*u-1.,armhole=ease((v-.48)/.47)*ease((std::abs(a)-.436)/.56);
                double angle=base+a*(1.568-.591*armhole);
                double top=.943-.042*std::cos(tau*u+pi);
                double bottom=.109+.049*std::abs(a);
                double lift=(metal(part)?.013:.022)+offset+wadding(7.4*u,5.74*v)-.004*armhole;
                return upper(angle,average(bottom,top,v),lift);
            };
            patch(fine?64:24,fine?55:15,dye.quilt,[&](double u,double v){return vest(u,v,0.);});
            for(double x:{.0,.961}){
                patch(3,N/2,dye.belting,[&](double u,double v){return vest(x+.039*u,v,.0038);});
                patch(N/2,3,dye.belting,[&](double u,double v){return vest(u,x+.039*v,.0038);});
            }
            if(!side && !metal(part)){
                patch(5,25,dye.shoes,[&](double u,double v){return vest(.466+.068*u,v,.005);});
                for(int i=0;i<5;i++){
                    double t=.139+i*.172;
                    patch(9,2,dye.shadow,[&](double u,double v){return vest(.417+.166*u,t+.038*v,.007);});
                    for(double q:{.438,.562})rivet(vest(q,t+.017,.009),b.chest);
                }
            }
        }
    }
    void cuirass(bool back){
        if(!metal(back?Zone::Back:Zone::Chest))return;
        double k=back?-1.:1.,depth=back?.117:lady?.155:.146;
        auto point=[&](double u,double v,double extra){
            double x=2.*u-1.,a=x*(1.285-.196*ease((v-.472)/.47));
            double mid=std::cos(a),edge=std::abs(x);
            double shape=.93+.085*std::sin(2.44*v)-.094*ease((v-.709)/.27);
            double w=(lady?.161:.176)*shape;
            double top=.031+.024*std::pow(1.-edge,2)+.017*edge*edge;
            double lower=(lady?.214:.239)-.048*edge+.007*std::cos(pi*x);
            double ridge=std::exp(-std::abs(x)*12.4)*(back?.016:.009);
            double z=-average(lower,top,v);
            double y=(depth-.036*std::pow(2.*v-1.,2.)+.012*std::sin(pi*v)+ridge)*(mid+.147*edge);
            return b.neck+b.chest.world({(w+extra)*std::sin(a),k*(y+extra*mid),z})*s;
        };
        patch(N,19,dye.steel,[&](double u,double v){return point(u,v,0.);});
        for(double p:{0.,1.}){
            patch(N,3,dye.shadow,[&](double u,double v){return point(u,p,.001-v*.012);});
            patch(3,19,dye.shadow,[&](double u,double v){return point(p,v,.001-u*.016);});
            piping(N,[&](double u){return point(u,p,.0025);},.00425,dye.bright);
            piping(18,[&](double v){return point(p,v,.0025);},.00375,dye.bright);
        }
        for(double side:{-1.,1.}){
            auto rib=[&](double t){return point(.5+side*(.026+.427*t),.171+.501*std::pow(t,.825),.003);};
            piping(19,rib,.0034,dye.shadow);
            piping(15,[&](double t){return point(.5+side*(.066+.387*t),.24+.5*std::pow(t,.86),.003);},.00195,dye.gold);
            for(int n=0;n<4;n++)rivet(point(.5+.472*side,.106+.251*n,.004),b.chest,.0045);
        }
        if(!back){
        auto emblem=point(.5,.57,-.0015);
        tool.pad(emblem,b.chest,.030,.007,.040,dye.shadow,.72,12);
        tool.pad(emblem+b.chest.y*(k*.008),b.chest,.023,.007,.031,dye.gold,.58,10);
        tool.pad(emblem+b.chest.y*(k*.016),b.chest,.012,.008,.024,dye.accent,1.14,8);
        }
        if(back)return;
        // One track carries the fauld. The three formed rings slide along
        // the track and always nest by decreasing radii. Their side returns
        // live under the breastplate and outside the cloth belt.
        V saddle=b.hip+b.pelvis.z*(d.aboveHip+.035);
        V top=b.neck-b.chest.z*(s*(lady?.177:.191));
        double throwM=length(top-saddle);
        Basis carriage=frame(top-saddle,b.pelvis.x+b.chest.x);
        double spacing=std::clamp(throwM*.307,.018*s,.039*s);
        V midpoint=(top+saddle)*.5;
        for(int i=0;i<3;i++){
            double t=double(i)/2.;
            V center=midpoint+carriage.z*((1.-i)*spacing);
            auto at=[&](double u,double v,double edge){
                double a=(u-.5)*tau,f=std::cos(a),side=std::sin(a);
                double dip=(f>0?.022:.012)*std::pow(std::abs(f),4.);
                double rx=(lady?.167:.181)-.012*t+edge-.004*v;
                double ry=(lady?.141:.143)-.012*t+edge-.005*v;
                return center+carriage.world({side*rx,f*ry,(v-.5)*.055-dip+.007})*s;
            };
            Finish finish=i==1?dye.shadow:dye.steel;
            patch(N,6,finish,[&](double u,double v){return at(u,v,0.);},true);
            patch(N,2,dye.bright,[&](double u,double v){return at(u,.078*v,.0016);},true);
            patch(N,2,dye.shadow,[&](double u,double v){return at(u,.003,-.0047*v);},true);
            for(double u:{.167,.338,.662,.833})rivet(at(u,.207,.003),carriage,.0039);
        }
    }
    void shoulder(int j){
        if(!pad(Zone::Shoulder))return;
        const double k=j?1.:-1.;
        const V S=b.shoulder[j],arm=unit(b.elbow[j]-S);
        const V right=b.chest.x*k,top=b.chest.z;
        // Parallel transport an open armpit from the rest humerus. A shared
        // hinge keeps the quilt lining on the inside of the steel shell.
        const V v=cross(-top,arm);
        double cosine=std::clamp(dot(-top,arm),-.995,1.);
        auto transport=[&](V x){return x+cross(v,x)+cross(v,cross(v,x))/(1.+cosine);};
        V normal=transport(right);
        normal=unit(normal-arm*dot(arm,normal));
        if(length(normal)<.65)normal=unit(cross(arm,b.chest.y));
        V across=unit(cross(normal,arm))*k;
        double raised=ease((.72-cosine)/1.35);
        double radius=lady?.072:.082;
        V origin=S+arm*(.048*s)+right*(.007+.016*raised)*s;
        auto radial=[&](double a){return normal*std::cos(a)+across*std::sin(a);};
        double lift=ease((std::acos(cosine)-.782)/1.923); V front=b.chest.y;
        auto mount=[&](double u,double t,double offset){
            // Bias strap is anchored at the chest and back yokes. It's the
            // compliant connection between the sliding cap and the torso.
            double a=pi*t,c=std::cos(a),sn=std::sin(a);
            double x=.096+(lady?.051:.058)*(u-.448);
            V flat=b.neck+right*(x*s)+front*((.089+.014*sn)*c*s)+top*((-.082+.123*sn)*s);
            double w=sn*sn;
            V target=S+right*s*(.057*(u-.75)+.012*lift)+top*s*(.071-.017*u+.013*lift)+front*.109*c*s;
            V seam=unit(top*sn+front*c);
            return between(flat,target,w*.69)+seam*(s*offset);
        };
        patch(fine?8:4,fine?24:11,metal(Zone::Shoulder)?dye.shoes:dye.belting,[&](double u,double t){
            return mount(u,t,.002+.0031*std::sin(pi*u));
        });
        if(fine){
            for(double u:{.096,.91})piping(20,[&](double t){return mount(u,t,.003);},.00167,dye.gold);
            for(double t:{.172,.771})tool.rod(mount(.046,t,.006),mount(.957,t,.006),.0032,dye.shadow);
            for(double t:{.224,.826})rivet(mount(.503,t,.007),b.chest,.0049);
        }
        auto backing=[&](double u,double t,double offset){
            double a=(2.*u-1.)*2.013;
            double edge=std::cos(a);
            double slide=average(.095,.047,raised);
            double run=average(slide,-.071,t)-.009*std::sin(pi*t)+.01*edge;
            double cap=ease((t-.56)/.51);
            double r=(radius-.009+offset)*(.974-.36*cap-.116*raised)
                     +wadding(4.7*u,3.789*t)*(1.-.801*raised);
            return origin+(arm*run+radial(a)*r)*s;
        };
        if(!metal(Zone::Shoulder)){
            patch(fine?38:14,fine?29:11,dye.quilt,[&](double u,double t){return backing(u,t,.002);});
            for(double t:{.08,.58})patch(N/2,3,dye.belting,[&](double u,double w){return backing(u,t+.053*w,.0048);});
            for(double u:{.014,.983})piping(15,[&](double z){return backing(u,z,.003);},.00252,dye.shoes);
            for(double u:{.124,.88})rivet(backing(u,.615,.008),b.chest);
            for(double t:{.805,.961})piping(N/2,[&](double u){return backing(u,t,.004);},.0026,dye.belting);
            for(double d0:{.27,.39,.51})piping(N/2,[&](double u){return backing(u,d0,.0046);},.0011,dye.belting);
            return;
        }
        auto dome=[&](double u,double t,double off){
            double a=(u-.5)*3.746;
            double angle=.062+1.498*t;
            double size=radius+.005+off;
            double crown=.026-std::cos(pi*(u-.5))*.003;
            double z=crown-std::sin(angle)*(radius+.032);
            double distance=size*std::cos(angle)*(1.+.045*std::cos(2.*a));
            return origin+(arm*(z+.006*std::cos(a)*std::cos(angle))+
                           radial(a)*distance+normal*(.006-.012*t))*s;
        };
        patch(N/2,16,dye.steel,[&](double u,double t){return dome(u,t,.0);});
        patch(N/2,4,dye.shadow,[&](double u,double t){return dome(u,.003,-.011*t);});
        patch(N/2,5,dye.shadow,[&](double u,double t){return dome(u,t*.68,-.008);});
        piping(N/2,[&](double u){return dome(u,.012,.002);},.00347,dye.bright);
        for(double t:{.022,.978})piping(14,[&](double z){return dome(t,z,.0001);},.00292,dye.shadow);
        piping(14,[&](double t){return dome(.5,t,.001);},.0023,dye.gold);
        for(double u:{.17,.83})rivet(dome(u,.149,.003),b.chest,.0043);
        // Sliding lames inherit one tendon frame. The outer upper ring covers
        // the top of the smaller ring below, even at maximum abduction.
        for(int i=0;i<2;++i){
            double station=.019+.027*i-.013*raised*i;
            auto lame=[&](double u,double t,double extra){
                double a=(2.*u-1.)*1.659;
                double r=radius-.005-i*.0069+.006*(1.-t)+extra;
                double z=(1.-t)*.045+.009*std::cos(a);
                return origin+(arm*(station+z-.006)+radial(a)*r+normal*.006)*s;
            };
            patch(N/2,4,i?dye.steel:dye.shadow,[&](double u,double z){return lame(u,z,.0);});
            piping(N/2,[&](double u){return lame(u,.02,.001);},.0028,dye.bright);
            for(double u:{.139,.861})rivet(lame(u,.49,.003),b.chest,.00376);
        }
    }
    void segment(int j,Zone part,V from,V to,V direction,double r0,double r1,double u0,double u1){
        if(!pad(part))return;
        auto basis=frame(to-from,direction);
        auto patchPoint=[&](double u,double v,double allowance,double angle){
            double a=angle*(u-.5)*2.;
            double t=average(u0,u1,v);
            double ridge=std::pow(std::max(0.,std::cos(a)),12.);
            double r=average(r0,r1,v)+allowance+.0052*std::sin(pi*v);
            if(part==Zone::Shin)r+=.006*std::sin(pi*v)-.008*ease((v-.64)/.36);
            return between(from,to,t)+basis.world({r*std::cos(a),r*std::sin(a),-.016*ridge*(1.-v)})*s;
        };
        patch(fine?36:15,fine?25:9,dye.quilt,[&](double u,double v){
            return patchPoint(u,v,wadding(6.1*u,4.47*v),pi);
        },true);
        for(double t:{.059,.812})patch(N/2,3,dye.belting,[&](double u,double v){return patchPoint(u,t+.095*v,.007+.002*std::sin(pi*v),pi);},true);
        for(double end:{0.,1.}){
            patch(N/2,3,dye.shoes,[&](double u,double v){return patchPoint(u,end,.004-.019*v,pi);},true);
            piping(N/2,[&](double u){return patchPoint(u,end,.004,pi);},.0022,dye.belting);
        }
        if(!metal(part))return;
        auto plate=[&](double u,double v,double lift){
            return patchPoint(u,v,lift+.012+.007*std::exp(-std::abs(u-.5)*17.),1.817);
        };
        patch(N/2,11,dye.steel,[&](double u,double v){return plate(u,v,.0);});
        for(double q0:{0.,1.}){
            piping(N/2,[&](double u){return plate(u,q0,.0017);},.0031,dye.bright);
            piping(11,[&](double v){return plate(q0,v,.0005);},.0032,dye.shadow);
        }
        piping(11,[&](double v){return plate(.5,v,.0018);},.0027,dye.bright);
        for(double t:{.121,.836})rivet(plate(j?.841:.159,t,.0028),basis);
    }
    void hinge(int j,Zone part,V start,V mid,V stop){
        if(!pad(part))return;
        bool knee=part==Zone::Knee;
        double r=knee?.059:.041;
        V a=unit(start-mid),b0=unit(stop-mid);
        V outward=unit(-a-b0);
        if(length(outward)<.36)outward=knee?b.pelvis.y:-b.chest.y;
        V edge=unit(cross(a,b0));
        if(length(edge)<.4)edge=b.pelvis.x;
        if(dot(edge,b.pelvis.x)*(j?1.:-1.)<0)edge=-edge;
        auto axis=frame(outward,edge);
        auto center=mid+outward*(.016*s);
        tool.pad(center,axis,r*.944,r*1.084,r*.811,dye.belting,.88,20);
        if(knee){
            // Two leather garters clamp the fabric above and below the
            // hinge. The links run to the pivot on the outside of the knee.
            for(int section:{0,1}){
                V along=section?b0:a;
                V direction=unit(edge-along*dot(edge,along));
                V anchor=mid+along*(s*(section?.096:.104));
                double radius=section?.072:.078;
                strap(anchor-along*(.015*s),anchor+along*(.015*s),direction,radius,.002,dye.shoes);
                auto mount=anchor+direction*(radius*s);
                V joint=center+edge*((r+.006)*s);
                V sideway=unit(cross(mount-joint,direction));
                auto bridge=[&](double u,double v){
                    return between(joint,mount,v)+sideway*((u-.5)*(.035-.009*v)*s)+direction*(.0038*std::sin(u*pi));
                };
                patch(5,6,metal(part)?dye.shadow:dye.shoes,bridge);
                for(double t:{0.,1.})tool.rod(bridge(t,0.),bridge(t,1.),.0018,dye.belting);
                rivet(mount,axis,.0056);
                // Relief-shaped upper and lower wings slide under the knee
                // bowl. Their lateral pivots are shared with both garters.
                V front=unit(outward-along*dot(along,outward));
                if(length(front)<.8)front=b.pelvis.y;
                V base=mid+along*((section?.057:.068)*s);
                double half=section?1.69:1.58;
                auto wing=[&](double u,double v){
                    double theta=half*(2.*u-1.),curve=std::cos(theta);
                    double size=(metal(part)?.077:.072)+.004*(1.-v)+.003*curve;
                    if(!metal(part))size+=wadding(u*4.9,v*1.73)*.57-.003*ease((-dot(a,b0)+.46)/1.419);
                    double end=.011*curve*curve;
                    return base+((front*curve+direction*std::sin(theta))*size+
                         along*((v-.5)*.076+end))*s;
                };
                patch(N/2,8,metal(part)?dye.shadow:dye.quilt,wing);
                for(double t:{.04,.958})piping(N/2,[&](double u){return wing(u,t);},.0026,metal(part)?dye.bright:dye.belting);
            }
            if(!metal(part)){
                strap(mid+a*(.047*s),mid+a*(.066*s),edge,.063,.002,dye.belting);
                strap(mid+b0*(.049*s),mid+b0*(.067*s),edge,.059,.002,dye.belting);
            }
        }
        if(metal(part)){
            auto cap=[&](double u,double v){
                double t=std::sin(v*1.57),e=std::cos(v*1.567),w=tau*u;
                return center+axis.world({(r+.006)*e*std::sin(w),(r+.023)*e*std::cos(w),
                    t*(r+.005)+.009*std::cos(2.*w)*e+.008*std::pow(std::cos(w),10.)*e})*s;
            };
            patch(N/2,9,dye.steel,cap,true);
            piping(N/2,[&](double u){return cap(u,.03);},.0039,dye.shadow);
            for(double u:{.0,.5})piping(9,[&](double v){return cap(u,v);},.0024,dye.bright);
            tool.pad(center+axis.x*((r+.007)*s),axis,.006,.017,.016,dye.gold,.78);
        }else{
            double squeeze=ease((dot(a,b0)+.831)/1.25);
            auto padPoint=[&](double u,double v){
                double x=std::sin(tau*u)*std::cos(1.563*v),y=std::cos(tau*u)*std::cos(1.563*v);
                double z=std::sin(1.563*v);
                return center+axis.world({r*1.068*x,r*1.32*y,r*(.233+.836*z-.166*z*squeeze)+wadding(x*2.38,y*1.48)+squeeze*.0047*std::cos(15.*y)})*s;
            };
            patch(fine?36:15,fine?16:7,dye.quilt,padPoint,true);
            piping(24,[&](double u){return padPoint(u,.14);},.0035,dye.belting);
        }
    }
    void make(){
        if(armor.layer==Layer::Cloth)return;
        doublet();cuirass(false);cuirass(true);
        if(armor.at(Zone::Chest)==Layer::Quilted){
            if(!lady){
                auto band=[&](double u,double v){return upper(1.09-2.08*v+.304*(u-.5),.116+.755*v,.036);};
                patch(6,24,dye.shoes,band);
                for(double z:{.33,.45,.731})tool.rod(band(.01,z),band(.99,z),.00348,dye.steel);
                for(double u:{0.,1.})piping(22,[&](double v){return band(u,v);},.00188,dye.belting);
            }else{
                for(double k:{-1.,1.}){
                    patch(4,20,dye.accent,[&](double u,double v){return upper(k*(.021+.864*v+.103*u),.59+.28*v,.037);});
                    piping(16,[&](double v){return upper(k*(.127+.864*v),.59+.28*v,.038);},.00182,dye.bright);
                }
                tool.pad(upper(0.,.619,.044),b.chest,.019,.012,.033,dye.gold,.81,9);
                tool.pad(upper(0.,.619,.051),b.chest,.012,.009,.025,dye.accent,.87,9);
            }
        }
        for(int j:{0,1}){
            double k=j?1.:-1.;
            V S=b.shoulder[j],E=b.elbow[j],W=b.wrist[j],T=b.thigh[j],K=b.knee[j],A=b.ankle[j];
            shoulder(j);
            segment(j,Zone::Forearm,E,W,b.chest.x*k+b.chest.y*.45,.055,lady?.037:.041,.205,.875);
            segment(j,Zone::Thigh,T,K,b.pelvis.x*k+b.pelvis.y*.688,.079,.066,.198,.763);
            segment(j,Zone::Shin,K,A,b.pelvis.y,.056,.045,.096,.867);
            hinge(j,Zone::Elbow,S,E,W);hinge(j,Zone::Knee,T,K,A);
        }
    }
};
}
