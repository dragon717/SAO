#pragma once
#include "Cloth.h"
#include "People/Outfit.h"
namespace ain::wear {
using people::tailoring::Cutter;
using people::tailoring::Finish;
using people::tailoring::between;
using people::tailoring::orient;
using people::BodyPose;
using people::Mesh;
constexpr double tau=2*pi;
inline double average(double a,double b,double t){return a+(b-a)*t;}
inline Basis frame(V z,V x){
    z=unit(z);if(std::abs(dot(unit(x),z))>.996)x=std::abs(z.z)<.87?play::Z:play::X;
    return orient(z,x);
}
inline Basis blend(Basis a,Basis b,double f){
    return frame(unit(between(a.z,b.z,f)),between(a.x,b.x,f));
}
struct Bolts {
    Finish shell,lining,pants,bindings,hem,shoes,belting,steel,shadow,bright,accent,gold,quilt;
    static Bolts palette(bool lady){
        return {
            lady?Finish{0xe6dfd2,.83f}:Finish{0x313d50,.76f},
            lady?Finish{0x8a243b,.74f}:Finish{0x161e2a,.88f},
            lady?Finish{0x3b3743,.88f}:Finish{0x33333b,.86f},
            lady?Finish{0x9e263b,.65f}:Finish{0x97a7ba,.52f},
            lady?Finish{0xaa3041,.79f}:Finish{0x4e6172,.85f},
            lady?Finish{0x51404a,.51f}:Finish{0x302b30,.52f},
            lady?Finish{0x72403b,.55f}:Finish{0x54443e,.58f},
            lady?Finish{0xd5d3cd,.30f,.78f}:Finish{0x8a9cb4,.34f,.76f},
            lady?Finish{0x736879,.45f,.64f}:Finish{0x475269,.41f,.7f},
            Finish{0xe1e2e6,.21f,.86f},lady?Finish{0xcb2947,.39f,.29f}:Finish{0x5292ae,.4f,.31f},
            Finish{0xca9d5e,.34f,.71f},lady?Finish{0xb68771,.88f}:Finish{0x675650,.92f}
        };
    }
};
struct Tailor {
    Mesh& mesh;
    const BodyPose& b;
    const Cloth& cloth;
    const Tailoring& d;
    const Harness armor;
    double s;
    bool lady,fine;
    Bolts dye;
    Cutter tool;
    int N;
    bool poseSoles=false;
    double floorZ=0.;
    Basis footFrames[2]{};
    double soleHeight[2]{},solePush[2]{};
    Tailor(Mesh& g,const BodyPose& actor,const Cloth& c,Harness h,bool detail):
        mesh(g),b(actor),cloth(c),d(c.pattern.cut),armor(h),s(b.scale),lady(d.light),fine(detail),
        dye(Bolts::palette(lady)),tool{g,b,lady?1:0,detail,s},N(detail?44:24){}
    template<class Point>void patch(int n,int m,Finish mat,Point sample,bool wrap=false){
        if(!fine){
            if(n>4)n=std::max(4,std::min(13,(n*2+2)/3));
            if(m>3)m=std::max(3,std::min(9,(m+1)/2));
        }
        tool.cut(n,m,mat,sample,wrap);
    }
    template<class Point>void piping(int count,Point sample,double radius,Finish finish){
        const int ring=fine?6:3;
        if(!fine&&radius<.00255)return;
        patch(ring,count,finish,[&](double u,double v){
            double a=tau*u;
            auto k=sample(std::max(0.,v-.0004)),n=sample(std::min(1.,v+.0004));
            V axis=unit(n-k);
            auto t=frame(axis,std::abs(dot(axis,b.chest.x))<.89?b.chest.x:b.chest.z);
            return sample(v)+(t.x*std::cos(a)+t.y*std::sin(a))*(radius*s);
        },true);
    }
    void rivet(V p,Basis basis,double radius=.0043){
        tool.pad(p,basis,radius,radius*.71,radius,dye.gold,.91,fine?9:5);
    }
    void strap(V from,V to,V guide,double radius,double height,Finish finish){
        Basis r=frame(to-from,guide);
        patch(fine?22:12,3,finish,[&](double u,double v){
            double x=tau*u;
            return between(from,to,v)+(r.x*std::cos(x)+r.y*std::sin(x))*(s*(radius+height*std::sin(pi*v)));
        },true);
    }
    V hip(double angle,double lift,double extra)const{
        return b.hip+b.pelvis.world({std::sin(angle)*(d.waistX+extra),std::cos(angle)*(d.waistY+extra)+d.centre,
            d.aboveHip+lift-.008*std::cos(angle)});
    }
    V upper(double angle,double t,double allowance)const{
        t=clip(t);
        const double a=std::sin(angle),f=std::cos(angle),high=ease((t-.62)/.328);
        const double chest=ease((t-.158)/.46),collar=ease((t-.833)/.167);
        const double waist=ease(t/.204);
        double rx=d.waistX-(lady?.034:.021)*waist+(lady?.019:.017)*chest+.021*high;
        double ry=d.waistY-(lady?.021:.017)*waist+(lady?.018:.013)*chest;
        if(lady)ry+=.024*std::max(0.,f)*std::exp(-std::pow((t-.564)*5.9,2));
        ry-=.008*high;
        rx=average(rx,.056,collar);ry=average(ry,.046,collar);
        const double lift=allowance+.0028*std::sin(8.*angle+1.9*t)*std::sin(pi*t)
           +.0024*std::cos(58*t+angle*2.)*std::exp(-std::pow(7.*(t-.187),2));
        Basis r=blend(b.pelvis,b.chest,ease(t/.679));
        const V w=b.hip+b.pelvis.world({0,d.centre,d.aboveHip});
        V at=between(w,b.neck,t);
        V c=w+(b.ribs-w)*.981;
        at=at+(c-between(w,b.neck,.433))*(4*t*(1.-t)*.587);
        V delta={a*(rx+lift),f*(ry+lift)+.009*std::sin(t*pi),-.016*a*a*high+.008*collar};
        return at+r.world(delta);
    }
    V hemSample(int p,double u,double v)const{
        const int m=d.rows-1,w=d.guides-1;
        double U=clip(u)*w,Vv=clip(v)*m;
        int i=std::min(w-1,int(U)),j=std::min(m-1,int(Vv));
        auto coord=[&](int col,int row)->V{return cloth.x[cloth.pattern.at(p,std::clamp(col,0,w),std::clamp(row,0,m))];};
        auto cat=[](V h,V a,V z,V l,double k){
            double s0=k*k,s1=s0*k;
            return a+(z-h)*(.5*k)+(h*2.-a*5.+z*4.-l)*(.5*s0)+(-h+a*3.-z*3.+l)*(.5*s1);
        };
        auto line=[&](int row){
            if(!fine)return between(coord(i,row),coord(i+1,row),U-i);
            return cat(coord(i-1,row),coord(i,row),coord(i+1,row),coord(i+2,row),U-i);
        };
        if(!fine)return between(line(j),line(j+1),Vv-j);
        return cat(line(j-1),line(j),line(j+1),line(j+2),Vv-j);
    }
    void skirts(){
        // All four render panels and their facings read the same solved field.
        int cols=(d.guides-1)*(fine?3:1),rows=(d.rows-1)*(fine?2:1);
        for(int p=0;p<4;p++){
            bool front=p%2==0;auto main=(!front||!lady)?dye.shell:Finish{0xb13d4e,.75f};
            auto at=[&](double u,double v){
                V x=hemSample(p,u,v);
                // Extra cloth in each gore makes two bias-cut valleys.
                // Only the interior is subdivided. Shared stitched edges remain exact.
                double sign=p>=2?1.:-1.,a=(front?0.:pi*.5)+pi*.5*u;
                V n=b.pelvis.world({sign*std::sin(a),std::cos(a),0});
                auto p1=hemSample(p,u,std::min(1.,v+.13));
                auto p0=hemSample(p,u,std::max(.0,v-.13));
                n=n-unit(p1-p0)*dot(n,unit(p1-p0));
                double fold=std::sin(pi*u)*std::sin(pi*u);
                double rise=(lady?.0059:.0047)*ease(v*3.)*fold;
                x=x+n*(rise*(1.1+std::cos(tau*(u*(lady?3.95:2.54)-.214*v))));
                // A bicubic span can bow inside a leg even when both of its
                // support points were collision-free. Project the visible layer.
                if(v>.001&&cloth.last.n>=6){
                    V projected=x;
                    for(unsigned l:{0u,1u,3u,4u})cloth.last.links[l].project(projected,.0065,n);
                    x=between(x,projected,ease(v/.116));
                }
                return x;
            };
            patch(cols,rows,main,at);
            auto roll=[&](double u,double v,double width){
                V q=at(u,v);
                V du=at(u+.0009,v)-at(u-.0009,v),dv=at(u,v+.0009)-at(u,v-.0009);
                V n=unit(cross(du,dv))*(p>=2?1.:-1.);
                return q+n*width;
            };
            if(front){
                patch(3,rows,dye.bindings,[&](double x,double v){return roll(.013+x*.035,v,.0020);});
                if(fine)patch(1,rows,dye.gold,[&](double x,double v){return roll(.058+x*.008,v,.0021);});
            }
            double extent=d.turnUnder/(front?d.front:d.back);
            auto ribbon=front&&lady?dye.shell:dye.bindings;
            patch(cols,2,ribbon,[&](double u,double y){
                return roll(u,1.-extent*(.72+.92*y),.0019);
            });
            if(fine){
                piping(cols,[&](double u){return at(u,1.);},.00195,dye.lining);
                piping(rows,[&](double v){return at(0.,v);},.00184,dye.bindings);
                piping(rows,[&](double v){return at(1.,v);},.0016,dye.lining);
                if(!front)patch(cols,2,dye.hem,[&](double u,double y){
                    return roll(u,1.-extent*(2.16+.39*y),.002);
                });
            }
        }
    }
    void blouse(){
        const int m=fine?28:13;
        patch(N,m,dye.lining,[&](double u,double v){return upper(tau*u,v,.002);},true);
        for(double k:{-1.,1.}){
            auto front=[&](double u,double v,double off){
                double gap=ladypoint(v);
                return upper(k*(gap+(pi-gap)*u),v,.008+off);
            };
            patch(N/2,m,dye.shell,[&](double u,double v){return front(u,v,0.);});
            patch(4,m,dye.bindings,[&](double u,double v){return front(.028*u,v,.0027+.0015*std::sin(pi*u));});
            if(fine){
                piping(m,[&](double v){return front(.043,v,.0024);},.00122,dye.hem);
                piping(m,[&](double v){return front(.302+.05*std::sin(pi*v),v,.001);},.00153,dye.hem);
                piping(m,[&](double v){return front(.731,v,.0009);},.0019,dye.hem);
            }
            patch(4,N/3,dye.hem,[&](double u,double v){
                return upper(k*(1.21+1.876*v),.773+.057*u-.105*std::sin(pi*v),.012);
            });
        }
        // Separate stand collar, turned top edge, front notch and throat clasp.
        auto collar=[&](double u,double v,double off){
            double a=(.162+.284*v)+(tau-.324-.568*v)*u;
            auto r=blend(b.chest,b.skull,v*.43);
            double y=std::cos(a),x=std::sin(a);
            V low=upper(a,.84,.012);
            V high=b.neck+r.world({.075*x,.063*y-.009,.061-.036*y})*s;
            return between(low,high,v)+r.world({x,y,0})*((off-.008*std::sin(pi*v))*s);
        };
        patch(N,9,dye.shell,[&](double u,double v){return collar(u,v,.0);});
        patch(N,3,dye.bindings,[&](double u,double v){return collar(u,.883+.117*v,.002);});
        piping(N,[&](double u){return collar(u,1.,0);},.0022,dye.lining);
        for(int j=0;j<4;j++){
            double t=.138+j*.137;
            auto size=ladypoint(t)+.038;
            patch(7,2,dye.belting,[&](double u,double v){return upper((u*2.-1.)*size,t+.029*(v-.5),.015);});
            for(double k:{-1.,1.})rivet(upper(k*(size-.021),t,.017),b.chest,.0037);
        }
    }
    double ladypoint(double t)const{
        return lady?.047+.287*ease((t-.618)/.379):.113+.431*ease((t-.467)/.511);
    }
    void harness(){
        // The shoulder strap, sliders and surcoat seals are separate from the
        // segmented plate and sit on the outside of the travel coat.
        if(armor.layer!=Layer::Cloth)return;
        if(!lady){
            for(double side:{1.,-1.}){
                auto strap=[&](double u,double v,double h){
                    double angle=(side>0.?0.:pi)+side*(1.162-2.089*v+.323*(u-.5));
                    return upper(angle,.055+v*.827,.019+h);
                };
                patch(8,24,dye.shoes,[&](double u,double v){return strap(u,v,.0);});
                for(double edge:{.114,.891})piping(23,[&](double v){return strap(edge,v,.0012);},.00131,dye.belting);
                for(double v:{.347,.432,.713})tool.rod(strap(-.035,v,.003),strap(1.035,v,.003),.00311,dye.steel);
                for(double u:{.023,.977})tool.rod(strap(u,.347,.003),strap(u,.432,.003),.00277,dye.steel);
                rivet(strap(.5,.511,.003),b.chest);
            }
        }else{
            auto pendant=upper(0.,.717,.017);
            tool.pad(pendant,b.chest,.023,.006,.027,dye.gold,.95,8);
            tool.pad(pendant+b.chest.y*.005,b.chest,.013,.005,.019,dye.accent,.92,8);
            for(double k:{-1.,1.}){
                patch(3,19,dye.bindings,[&](double u,double v){return upper(k*(.075+.63*v+.081*u),.641+.139*v,.015);});
                piping(17,[&](double v){return upper(k*(.176+.63*v),.622+.139*v,.016);},.00118,dye.gold);
            }
        }
    }
    void belt(){
        auto at=[&](double u,double v,double offset){
            double az=tau*u;
            return hip(az,.064*(v-.438),offset+.019+.002*std::sin(v*pi));
        };
        patch(N,5,dye.belting,[&](double u,double v){return at(u,v,.0);},true);
        for(double k:{.07,.89})patch(N,2,dye.shadow,[&](double u,double v){return at(u,k+.048*v,.0018);},true);
        V p=hip(0.,.004,.027);
        auto corner=[&](double x,double z){return p+b.pelvis.world({x,0,z});};
        for(double k:{-1.,1.}){
            tool.rod(corner(-.04,.024*k),corner(.04,.024*k),.0045,dye.gold);
            tool.rod(corner(.04*k,-.024),corner(.04*k,.024),.0045,dye.gold);
        }
        tool.rod(corner(.04,0),corner(-.009,0),.0029,dye.bright);
        for(double a:{-2.7,-1.76,-.74,.69,1.472,2.627}){
            patch(3,4,dye.shoes,[&](double u,double v){return at((a+.104*u)/tau,v,.0044);});
            rivet(hip(a+.052,.017,.026),b.pelvis,.0037);
        }
    }
    void last(int j){
        const auto from=b.ankle[j];
        V y=unit(b.toe[j]-from),up=unit(b.knee[j]-from);
        V x=unit(cross(y,up)),z=unit(cross(x,y));
        if(poseSoles){x=footFrames[j].x;y=footFrames[j].y;z=footFrames[j].z;}
        Basis axis{x,y,z};
        const size_t firstSole=mesh.vertices.size();
        // Welt, toe box and vamp. The toe last wraps the entire forefoot
        // and uses the moving foot plane for heel contact and toe-off.
        auto super=[](double n,double exponent){return std::copysign(std::pow(std::abs(n),exponent),n);};
        auto point=[&](double u,double v,double extra){
            double a=u*tau,l=super(std::sin(a),.736),f=super(std::cos(a),.731);
            double t=ease(v);
            double w=(.044+.004*f)*(1.-.358*t)+extra;
            double h=average(.081,.034,ease((f+.491)/1.293));
            double depth=(.105-.051*t+extra);
            double z0=-.004+.004*ease((f-.32)/.682);
            V pt{l*w,.055-.031*t+f*depth,z0+v*h+.007*std::sin(v*pi)};
            return from+axis.world(pt)*s;
        };
        auto sole=[&](double u,double v){
            double f=std::cos(u*tau);
            return point(u,0.,.002+.002*std::sin(pi*v))-z*((.016*(1.-v)+.001)*s)+
                z*(.0037*ease((f-.631)/.369)*s);
        };
        patch(32,4,dye.lining,sole,true);
        patch(32,1,dye.lining,[&](double u,double v){return between(sole(u,0.),from+axis.world({0,.041,-.015})*s,v);},true);
        patch(32,7,dye.shoes,[&](double u,double v){return point(u,v,0.);},true);
        patch(32,4,dye.shoes,[&](double u,double v){return between(point(u,1.,0.),from+axis.world({0,-.004,.079})*s,v);},true);
        piping(32,[&](double u){return point(u,.076,.0017);},.00186,dye.belting);
        patch(12,6,armor.at(Zone::Shin)==Layer::Plate?dye.shadow:dye.belting,[&](double u,double v){
            return point((u-.5)*(.419-.132*v),.143+.811*v,.002);
        });
        for(int i=0;i<3;i++){
            V lo=from+axis.world({-.034,.044+.012*i,.061-.007*i})*s;
            V hi=from+axis.world({.034,.044+.012*i,.061-.007*i})*s;
            tool.rod(lo,hi,.00196,dye.hem);
        }
        // Resolve the entire last as one rigid object. The ankle-to-knee
        // vector is not the sole plane when a lunge brings the shin horizontal.
        double minimum=1.e6;
        for(size_t i=firstSole;i<mesh.vertices.size();i++)minimum=std::min(minimum,mesh.vertices[i].position.z);
        double rise=std::max(0.,floorZ+.0005-minimum);
        soleHeight[j]=minimum+rise;solePush[j]=rise;
        if(rise>0.)for(size_t i=firstSole;i<mesh.vertices.size();i++)mesh.vertices[i].position.z+=rise;
    }
    void boots(int j){
        last(j);
        const auto from=b.ankle[j];auto to=b.knee[j];auto f=frame(to-from,b.pelvis.x);
        bool shin=armor.at(Zone::Shin)!=Layer::Cloth;
        double top=shin?.271:lady?.913:.821;
        auto at=[&](double u,double t,double lift){
            const double a=tau*u,q=std::sin(a),z=std::cos(a);
            double y=.041+.021*std::exp(-std::pow((t-.617)*4.,2))+.008*ease(t/.29);
            double x=.038+.018*std::exp(-std::pow((t-.638)*4.,2))+.006*ease(t/.29);
            double pleat=std::sin(61*t+z*.83)*.0024*(1.-ease(t/.57));
            return between(from,to,t)+f.world({q*(x+lift+pleat+.004),
                z*(y+lift+pleat+.0045)-.003*std::sin(t*pi),0})*s;
        };
        patch(N/2,17,dye.shoes,[&](double u,double v){return at(u,.0+top*v,.001);},true);
        for(double n:{.086,.175,top-.084}){
            if(shin&&n>.144)continue;
            patch(N/2,3,n>.3?dye.belting:dye.shadow,[&](double u,double v){return at(u,n+.062*v,.005+.002*std::sin(v*pi));},true);
            auto clasp=at(j?.24:.76,n+.032,.008);
            tool.pad(clasp,f,.007,.012,.009,dye.gold,.52);
        }
        patch(N/2,2,dye.bindings,[&](double u,double v){return at(u,top-.014*v,.003);},true);
        patch(N/2,2,dye.shoes,[&](double u,double v){return at(u,top+.008*v,.003-.024*v);},true);
        if(fine&&!shin){
            for(double line:{.068,-.068})piping(15,[&](double v){return at(line,.116+(top-.149)*v,.004);},.0018,dye.belting);
            for(int n=0;n<6;n++){
                double u=.219+.065*n;
                tool.rod(at(.068,u,.004),at(-.068,u+.043,.004),.00186,dye.belting);
                tool.rod(at(-.068,u,.005),at(.068,u+.043,.005),.00186,dye.belting);
            }
        }
    }
    void sleeves(int j){
        auto shoulder=b.shoulder[j],elbow=b.elbow[j],wrist=b.wrist[j];
        for(int track:{0,1}){
            V a=track?elbow:shoulder,x=track?wrist:elbow;
            auto F=frame(x-a,b.chest.y);
            auto point=[&](double u,double v,double lift){
                double ang=tau*u;
                double t=track?average(-.037,.974,v):average(armor.at(Zone::Shoulder)==Layer::Cloth?-.112:.049,1.033,v);
                double r=track?(.0465-.018*v+.005*std::sin(pi*v)):(.0605-.015*v+.007*std::sin(pi*v));
                if(lady)r*=.901;
                double o=std::cos(12*pi*v+2.*std::cos(ang))*.0027*std::pow(track?1.-v:v,2);
                r+=lift+o;
                auto& panel=cloth.sleeves[j][track];
                r+=d.sleeveEase*.57*std::sin(pi*v);
                double easeUnderGuard=track&&armor.at(Zone::Forearm)!=Layer::Cloth?
                    ease((v-.103)/.108)*ease((.961-v)/.11):0.;
                r-=.008*easeUnderGuard;
                return between(a,x,t)+F.world({r*std::sin(ang),r*std::cos(ang),0})*s+panel.offset(u,v)*(1.-.91*easeUnderGuard);
            };
            patch(N/2,14,dye.shell,[&](double u,double v){return point(u,v,.0);},true);
            for(double v:{.207,.807}){
                if(track&&v<.27)continue;
                if(!track&&v>.773)continue;
                patch(N/2,2,track?dye.belting:dye.hem,[&](double u,double t){return point(u,v+.056*t,.0034);},true);
            }
            if(track){
                strap(between(a,x,.87),between(a,x,.986),b.chest.x,lady?.031:.035,.0014,dye.shoes);
                strap(between(a,x,.928),between(a,x,.953),b.chest.x,lady?.033:.038,.0006,dye.bindings);
            }
        }
        // Cross the elbow using a single bias gusset, and compress its folds
        // on the inner bend. Rings are transported with the elbow plane.
        V upper=unit(elbow-shoulder),lower=unit(wrist-elbow);
        V lateral=unit(cross(upper,lower));
        if(length(lateral)<.84)lateral=unit(cross(upper,b.chest.y));
        double bend=std::acos(std::clamp(dot(upper,lower),-1.,1.));
        auto flex=[&](double u,double v){
            V p=between(elbow-upper*.074,elbow,v),q=between(elbow,elbow+lower*.073,v);
            V along=unit(between(upper,lower,v));
            V direction=unit(cross(lateral,along));
            double k=std::cos(u*tau),r=average(lady?.047:.052,lady?.046:.053,v);
            r+=std::cos(10*pi*v+k)*.0032*std::sin(pi*v)*ease(.7*bend);
            r+=.015*ease(bend/1.257)*std::sin(pi*v)*std::max(0.,-k);
            return between(p,q,v)+(direction*k+lateral*std::sin(u*tau))*(r*s);
        };
        patch(N/2,14,dye.shell,flex,true);
        bool bare=armor.at(Zone::Shoulder)==Layer::Cloth;
        tool.pad(shoulder,b.chest,lady?.053:.063,lady?.058:.068,bare?(lady?.064:.073):.047,bare?dye.shell:dye.belting,.923,fine?20:11);
    }
    void clothes(){
        blouse();skirts();belt();harness();
        for(int j:{0,1}){sleeves(j);boots(j);}
    }
};
}
