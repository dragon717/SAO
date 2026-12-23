#pragma once
#include "Expression.h"
#include "Scalp.h"
namespace study {
using neutral::ramp;
using neutral::bell;
using neutral::blend;
// Control points for the styles below use millimetres about the midpoint of
// both eyes. All sections are swept in 3D with transported local normals.
struct Groom {
    Geometry& g;
    V root;
    int role;
    bool lady;
    double s;
    Scalp skin;
    int seed=319;
    double random(){seed=(seed*48271LL)%2147483647;return seed/2147483647.;}
    V at(V local)const{return root+local*(s*.001);}
    Groom(Geometry& out,const Paired& p):g(out),root(p.center),role(p.number),lady(role<4),
        s((neutral::cast[role].height-p.center.z)/.103),skin(p,s){seed+=157*role;}
    void point(V p,V n,double tone,double x,double t,int tag=94){
        V q=at(p);
        g.points.push_back({float(q.x),float(q.y),float(q.z),float(tone),float(n.x),float(n.y),float(n.z),0,
                            float(x),float(t),float(tag),0});
    }
    static V cubic(V a,V b,V c,V d,double t){
        double f=1-t;return a*(f*f*f)+b*(3*f*f*t)+c*(3*f*t*t)+d*(t*t*t);
    }
    void connect(unsigned index,int i,int j,int cols){
        if(i&&j){
            const I k=index+j*(cols+1)+i;
            g.indices.insert(g.indices.end(),{k-cols-2,k-cols-1,k,k-cols-2,k,k-1});
        }
    }
    template<class F>void ribbon(F path,V normal,double width,double thick,double pigment,int rows=25,
            double end=.006,double start=.86,double twist=.18,int cols=12,bool loose=false){
        const auto oldStart=path(0.);
        const auto anchor=skin.project(oldStart);
        const auto pole=I(g.points.size());
        skin.roots.push_back({pole,anchor,length(oldStart-anchor.p)*s,I(cols+1)});
        point(anchor.p,anchor.normal,pigment,0.,0.);
        auto base=I(g.points.size());double phase=2*pi*random();
        const bool faceLock=loose && oldStart.y>-108. && path(1.).y> -132.;
        auto contact=[&](double t,V q){
            if(faceLock){
                if(q.z< -47.)return 0.;
                double release=ramp(26.,-28.,q.z)*ramp(.48,.89,t);
                return (1.-ramp(-14.,-47.,q.z))*(1.-std::max(release,.64*ramp(.48,.94,t)));
            }
            if(loose)return 1.-ramp(.085,.237,t);
            double nape=q.y < -86.?-37.:-8.;
            return 1.-ramp(nape+25.,nape-20.,q.z)*ramp(.44,.95,t);
        };
        auto seated=[&](double t){
            if(t<=0.)return anchor.p;
            V q=path(t);double bind=contact(t,q);
            if(bind<.0001)return q;
            const auto h=skin.project(q);
            double volume=std::clamp(length(q-skin.center)-h.distance,0.,9.);
            double loft=(.38+thick*.82+volume*.29)*ramp(.0,.29,t);
            return (h.p+unit(q-skin.center)*loft)*bind+q*(1.-bind);
        };
        for(int j=1;j<=rows;++j){
            double t=j/double(rows);
            V axisPoint=seated(t);
            V tangent=unit(seated(std::min(1.,t+.001))-seated(std::max(.0,t-.001)));
            double bind=contact(t,path(t));
            V guide=unit(axisPoint-skin.center);
            V x=unit(cross(unit(normal*(1.-bind)+guide*bind),tangent));
            if(length(x)<.9)x=unit(cross(std::abs(tangent.z)>.8?Y:Z,tangent));
            V y=unit(cross(tangent,x));normal=y;
            double roll=twist*(t-.46)+.046*std::sin(phase+4.15*t);
            V side=x*std::cos(roll)+y*std::sin(roll),up=y*std::cos(roll)-x*std::sin(roll);
            const double out=std::pow(ramp(0.,.185,t),.52)*(start+(1.-start)*std::sin(std::min(.5,t*1.95)*pi))*
                (end+(1.-end)*std::pow(1.-ramp(.41,1.,t),.652));
            for(int i=0;i<=cols;++i){
                double a=i*(2.*pi/cols),f=std::sin(a),h=std::cos(a);
                double ridges=.073*std::cos(5.*a+phase+1.31*t)+.023*std::cos(8.*a);
                V q=axisPoint+(side*(width*f)+up*(thick*h*(1.+ridges)))*out;
                if(bind>.0001 && (faceLock||!loose||t<.12)){
                    const auto surf=skin.project(q);
                    double gap=length(q-skin.center)-surf.distance;
                    const double target=.055+ramp(.0,.28,t)*(.42+thick*.72*(1.+h));
                    double cap=faceLock?2.4+thick*2.:1.+thick*1.95;
                    double height=blend(target,std::clamp(gap,.06,cap),ramp(.17,.50,t));
                    q=q*(1.-bind)+(surf.p+unit(q-skin.center)*height)*bind;
                }
                V n=unit(side*(thick*(f+.062*std::sin(a*5.+phase)))+up*(width*h)+tangent*(.12*t*width));
                double brightness=pigment*(.915+.081*std::sin(t*pi)+.053*std::cos(phase+a*4.)+.043*h);
                point(q,n,brightness,f*width,t*length(path(1)-path(0))*.01+phase);
                if(j==1 && i>0)g.indices.insert(g.indices.end(),{pole,base+I(i)-1,base+I(i)});
                connect(base,i,j-1,cols);
            }
        }
    }
    void lock(V a,V b,V c,V d,double width,double thick,double pigment=.47,
              V normal=Y,double twist=.32,double end=.007){
        auto path=[&](double t){return cubic(a,b,c,d,t);};
        ribbon(path,normal,width,thick,pigment,width<1.2?21:29,end,.76,twist,width<1.2?6:12);
    }
    void wisp(V a,V b,V c,V d,double width=.43,double tone=.497){
        lock(a,b,c,d,width,width*.62,tone,Y,.23);
    }
    void orb(V center,V size,double value){
        auto start=I(g.points.size());
        for(int i=0;i<=14;++i)for(int j=0;j<=24;++j){
            double f=pi*(i/14.-.5)*.9999,h=2*pi*j/24.;
            V n{std::cos(f)*std::sin(h),std::cos(f)*std::cos(h),std::sin(f)};
            point(center+V{n.x*size.x,n.y*size.y,n.z*size.z},n,value,h,f,0);
            connect(start,j,i,24);
        }
    }
    V shell(double theta,double fraction,double extra=0.)const{
        const double c=std::cos(theta),d=std::sin(theta);
        double last=1.851-.736*c-.061*std::pow(c,4)+.021*std::cos(6*theta)+.009*std::sin(15*theta);
        if(role==6||role==3)last-=.028*c;
        double f=fraction*last;
        double groove=1.34*std::sin(13*theta+fraction*2.)+.97*std::cos(19*theta-3*fraction);
        double x=(84.5+extra+groove)*d*std::sin(f);
        double y=-69.+(108.+extra+groove)*c*std::sin(f);
        double z=10.+(111.+extra+groove)*std::cos(f);
        const auto hit=skin.project({x,y,z});
        const auto dir=unit(hit.p-skin.center);
        const double foundation=.07+(.62+.097*groove)*(1.-ramp(.91,1.,fraction));
        const double extra0=std::max(0.,extra)*(1.-ramp(.62,1.,fraction));
        return hit.p+dir*(foundation+extra0);
    }
    void scalp(){
        auto first=I(g.points.size());
        for(int j=0;j<=30;++j)for(int i=0;i<=96;++i){
            double a=i*(2*pi/96.),t=.0001+.9999*j/30.;
            V p=shell(a,t),n=unit(p-V{0,-69,10});
            point(p,n,.40,60*a,t*1.58);
            connect(first,i,j,96);
        }
        int count=62;
        for(int k=0;k<count;++k){
            double ang=2*pi*(k+.13*(random()-.5))/count;
            double d=std::sin(ang),f=std::cos(ang),side=d>0?1.:-1.;
            const double arch=3.4+7.4*random(),kink=.15+.23*random();
            const bool cropped=role==4||role==5||role==6;
            auto path=[&](double t){
                if(f>.40)t=1.-t;
                double a=ang+side*kink*(t-1.)*(1.-t)+.038*std::sin(4*t+k);
                auto q=shell(a,.04+.981*t,2.+arch*std::sin(pi*t));
                double drop=f>.58?0.:(cropped?37.:26.);
                double tip=ramp(.65,1.,t);
                q.z-=tip*drop*(.58+.62*std::cos(k*3.68));
                if(f>.40)q.z+=.17*tip;
                else {q.x+=tip*d*(cropped?12.:3.);q.y-=tip*(cropped?13.:6.);}
                return q;
            };
            ribbon(path,Z,7.3+4.3*random(),3.2+2.45*random(),.421+.089*random(),28,.015,.42,.26);
        }
    }
    void front(){
        const double part[]={-34.,5.,14.,33.,-31.,-15.,44.,-9.};
        double b=part[role];
        for(double sign:{-1.,1.}){
            bool sweep=sign*b<0.;
            int n=sweep?11:7;
            for(int j=0;j<n;++j){
                double t=(j+.24)/n;
                double fan=std::sin(pi*t),fuzz=2.*random()-1.;
                V a{b*(.87-.38*t)+sign*8.*t,-11.-53*t,94.+12.*t+3.*fuzz};
                V q{b+sign*(9.+51.*t),60.-13*t,125.+13*fan+3*fuzz};
                V r{b*.16+sign*(25.+79*t),53.-68*t*t,48.+26*t+9*fuzz};
                V end{b*.32+sign*(51.+39*t),23.-65*t*t,-17.-49*t+12*fuzz};
                if(role==0){
                    q.x=b+sign*(40.+27*t);r.x=(69.+31*t)*sign;
                    r.z=61.-38*t;end.x=sign*(91.-8.*t);end.z=-67.-28*t+7*fuzz;
                    if(sweep){r.x+=14*sign;r.y+=12;end.z+=18*(1.-t);}
                }else if(role==1||role==2||role==3||role==7){
                    r.x=sign*(77.+26.*t);end.x=sign*(83.+11.*t);
                    end.z=7.+31.*std::sin(5*t)+8*fuzz;end.y=-21.-68*t;
                    if(role==7){q.x=b+sign*(28.+52*t);r.x=sign*(66.+33*t);end.z-=33.;}
                    if(role==3){q.x+=sign*19;r.y+=11;end.y-=27.;}
                }else if(role==4||role==5){
                    q.x+=sign*(role==5?33.:-11.);q.z+=8*std::sin(2*pi*t);
                    r={b*.33+sign*(27.+71*t),56.-41*t,52.+30.*fuzz};
                    end={b*(1.-t)+sign*(12.+76.*t),38.-49*t*t,15.-39.*t+18*fuzz};
                    if(role==4 && sweep){q.x+=31;r.x-=10.;end.x+=13.*t;end.z-=7.;}
                    if(role==5){r.x-=sign*22.*fan;end.z+=11.;end.x+=sign*12.*std::sin(8*t);}
                }else{
                    // Open, asymmetric side part. Wind travels across the
                    // forehead and terminates behind the ear.
                    q.x+=sweep?-49.:15.;q.z+=17.*fan;
                    r={sign*(83.+26.*t),48.-41*t,56.-21.*t+10*fuzz};
                    end={sign*(61.+49*t),22.-80*t,-5.-39*t+11*fuzz};
                    if(!sweep)end.y-=29.;
                }
                double w=(sweep?13.:11.)*(.81+.39*random());
                if(role==0||role==2||role==3||role==7){
                    if(sweep)r.x-=sign*22*(1.-t);
                    end.x*=.94;
                }
                lock(a,q,r,end,w,4.4+1.25*fan,.416+.101*random(),Y,sign*(.32+.19*t));
                for(int h=0;h<2;++h){
                    V shift{sign*(h?6.:-4.),5.+random()*3,4.*fuzz};
                    wisp(a,q+shift+Z*6.,r+shift,end+V{sign*(8.+random()*7),3.,10.*fuzz},h?.38:.65,.48+.12*random());
                }
            }
            for(int j=0;j<10;++j){
                double k=j/9.,f=std::sin(pi*k);
                double z=role==0?-121.+14*std::cos(4*k):lady?-53.-18*f:-37.-12*f;
                double lift=role==4||role==5||role==6?29.:0.;
                V end{(77.+10*f)*sign,-6.-97*k,z+lift+14*std::cos(11*k)};
                if(role==7||role==2)end.z-=66.*(1.-k);
                if(role==6){end.x+=sign*15.;end.y-=34.;}
                V a{51.*sign,-48,83.},q{(93+9*f)*sign,-1.-92*k,79.};
                V r{(104.-3.*k)*sign,1.-91*k,-23.-12*f};
                if(role==1||role==3){q.y-=32*k;r.y-=24.;end.y-=24;end.z+=28;}
                lock(a,q,r,end,11.+3*f,5.4,.425+.053*random(),{sign,.14,0},sign*.48);
            }
        }
    }
    void plume(V a,V b,V c,V d,double width,double thick,double pigment=.465,V normal=Y,
               double twist=.37,double end=.007,int steps=38){
        auto path=[&](double t){return cubic(a,b,c,d,t);};
        ribbon(path,normal,width,thick,pigment,steps,end,.69,twist,width<1.5?6:12,true);
    }
    void make(){scalp();front();finish();}
    void finish();
    void finishForehead();
};
}
#include "Hairstyles.inl"
