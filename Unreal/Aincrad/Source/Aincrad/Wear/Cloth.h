#pragma once
#include "Sleeves.h"
#include "People/Performance.h"
namespace ain::wear {
using play::Basis;
struct LinkBody{
    V a{},b{};double base=0,end=0;
    double project(V& at,double skin,V fallback)const{
        V ab=b-a;double u=clip(dot(at-a,ab)/std::max(.00001,dot(ab,ab)));
        V delta=at-a-ab*u;
        double r=base+(end-base)*u+skin;
        if(dot(delta,delta)>=r*r)return 0;
        double mag=length(delta);
        V n=mag>.000001?delta/mag:fallback;
        at=at+n*(r-mag);return r-mag;
    }
};
struct Support {
    Basis basis;
    V hip{};
    std::array<LinkBody,10> links{};
    unsigned n=0;
    V arm[2][3]{};V armFront{0,1,0};
    double floorZ=0.,pad=0.;
    V world(V p)const{return hip+basis.world(p);}
    V local(V p)const{return basis.local(p-hip);}
    void add(V a,V b,double r,double t){if(n<links.size())links[n++]={a,b,r,t};}
    static Support forPose(const people::BodyPose& b,bool light,Harness kit,double floor=0.){
        Support f;f.hip=b.hip;f.basis=b.pelvis;f.floorZ=floor;
        auto& p=b.pelvis;double s=b.scale;
        f.armFront=b.chest.y;
        for(int j:{0,1}){f.arm[j][0]=b.shoulder[j];f.arm[j][1]=b.elbow[j];f.arm[j][2]=b.wrist[j];}
        double base=light?.098:.089;
        double casing=kit.at(Zone::Knee)==Layer::Plate?.019:kit.at(Zone::Knee)==Layer::Quilted?.009:0.;
        double hipGuard=kit.at(Zone::Thigh)==Layer::Plate?.026:kit.at(Zone::Thigh)==Layer::Quilted?.014:0.;
        f.pad=hipGuard;
        for(int j:{0,1}){
            f.add(b.thigh[j],b.knee[j],s*(base+hipGuard*.65),s*(.066+casing*1.11));
            f.add(b.knee[j],b.ankle[j],s*(.055+casing),s*(.047+.42*casing));
            f.add(b.ankle[j],b.toe[j],.049*s,.032*s);
        }
        V seat=b.hip-p.y*(light?.032:.023)*s-p.z*.019*s;
        f.add(seat-p.x*.047*s,seat+p.x*.047*s,(light?.101:.091)*s,(light?.101:.091)*s);
        f.add(b.hip-p.y*.006*s,b.hip+p.z*.135*s,(light?.086:.08)*s,(light?.061:.063)*s);
        // The outside forearm presses onto a coat. It may indent the free
        // panel, but cannot be projected radially through the pinned waist.
        for(int j:{0,1})f.add(b.elbow[j],b.wrist[j],(.034+casing*.64)*s,.029*s);
        return f;
    }
    double contact(V& x,double gap,V normal,int count=1)const{
        double largest=0.;
        for(int k=0;k<count;k++){
            double dist=0;
            for(unsigned i=0;i<n;++i){
                const auto& link=links[i];
                double d=std::max(link.base,link.end)+gap;
                if(x.z<std::min(link.a.z,link.b.z)-d||x.z>std::max(link.a.z,link.b.z)+d)continue;
                if(x.x<std::min(link.a.x,link.b.x)-d||x.x>std::max(link.a.x,link.b.x)+d)continue;
                if(i>=8){
                    V projected=x;
                    if(count==1&&link.project(projected,gap,normal)>0.){
                        double inward=std::min(.0029,std::max(0.,dot(x-projected,normal)));
                        x=x-normal*inward;
                    }
                }else dist=std::max(dist,link.project(x,gap,normal));
            }
            if(x.z<floorZ+gap){dist=std::max(dist,floorZ+gap-x.z);x.z=floorZ+gap;}
            largest=std::max(largest,dist);
            if(dist<.000002)break;
        }
        return largest;
    }
};
struct Cloth {
    Pattern pattern;
    Relax optimizer;
    Sleeve sleeves[2][2];
    std::vector<V> x,prev,goals,localBase,prevGoals,normal;
    std::vector<double> lagrange;
    bool trained=true,ready=false;
    Support last{};
    unsigned steps=0,resets=0;
    double clock=0,peakStretch=0,seamGap=0,bodyDepth=0,hemOffset=0,anchorError=0;
    double maxTravel=0,lowest=10;
    static constexpr double dt=1./60.;
    bool cut(const Tailoring& draft){
        if(!pattern.build(draft))return false;
        auto n=pattern.vertices.size();
        x.resize(n);prev.resize(n);goals.resize(n);prevGoals.resize(n);localBase.resize(n);normal.resize(n);
        lagrange.resize(pattern.links.size());
        reset();return true;
    }
    void reset(){
        ready=false;clock=0;steps=0;maxTravel=0;lowest=10.;
        optimizer.reset(pattern);
        for(auto& arm:sleeves)for(auto& s:arm)s.reset();
    }
    void anchors(const Support& body){
        for(unsigned i=0;i<x.size();i++){
            const auto& v=pattern.vertices[i];
            auto& l=body.links[v.side*3];V dir=unit(l.b-l.a),front=body.basis.y,up=body.basis.z;
            double f=v.v;double weight=clip(dot(front,v.normal.x*body.basis.x+v.normal.y*front)+.06);
            double ahead=std::max(0.,dot(dir,front)),rear=std::max(0.,-dot(dir,front));
            double lift=clip(1.+dot(up,dir));
            double y=std::max(0.,-v.initial.z+.034);
            V pt=body.world(v.initial);
            V n=body.basis.world(v.normal);
            V carry=front*(weight*y*ahead*.919)+up*(lift*y*weight*.86);
            carry=carry-front*(clip(-v.normal.y)*y*rear*.86);
            carry=carry+body.basis.x*((v.side?1.:-1.)*lift*(.062+.052*weight)*ease(f));
            if(v.panel%2==1){
                pt=pt+(up-play::Z)*(std::max(0.,-v.initial.z)*ease(f)*.84);
                carry=carry*(.89-.31*f);
            }
            pt=pt+carry+n*(ease(f*4.)*body.pad);
            goals[i]=pt;normal[i]=n;localBase[i]=body.world(v.initial);
            if(!v.mobile)x[i]=pt;
        }
    }
    void elastic(bool reverse,double wet){
        constexpr double compliance[]={.0000008,.000003,.000092,.00055,0.};
        for(size_t e=0;e<pattern.links.size();e++){
            auto k=reverse?pattern.links.size()-1-e:e;
            const auto& l=pattern.links[k];
            const double a=pattern.vertices[l.a].mobile,b=pattern.vertices[l.b].mobile;
            if(a+b<=0)continue;
            V q=x[l.a]-x[l.b];double d=length(q);
            if(d<.0000000001)continue;
            double alpha=compliance[unsigned(l.type)]*(1.+.43*wet)/(dt*dt);
            double increment=(-(d-l.natural)-alpha*lagrange[k])/(a+b+alpha);
            lagrange[k]+=increment;
            V correction=q*(increment/d);
            x[l.a]=x[l.a]+correction*a;x[l.b]=x[l.b]-correction*b;
        }
    }
    void closeSeams(const Support& body){
        for(auto& l:pattern.links)if(l.type==EdgeKind::Stitch){
            V common=(x[l.a]+x[l.b])*.5;x[l.a]=x[l.b]=common;
        }
        // At the kick pleat the two seam allowances carry a few millimetres
        // of thickness. Keep their unstitched edges on opposite sides.
        const auto& d=pattern.cut;
        for(int j=1;j<d.rows;j++){
            unsigned l=pattern.at(1,d.guides-1,j),r=pattern.at(3,d.guides-1,j);
            double q=pattern.vertices[l].y-d.backSeam;
            if(q<=0.)continue;
            double gap=.0045+.017*ease(q/.17);
            double move=.5*std::max(0.,gap-dot(x[r]-x[l],body.basis.x));
            x[r]=x[r]+body.basis.x*move;
            x[l]=x[l]-body.basis.x*move;
        }
    }
    void collision(const Support& body,int depth,bool centers){
        for(size_t i=0;i<x.size();++i)if(pattern.vertices[i].mobile)
            body.contact(x[i],.006,normal[i],depth);
        if(!centers)return;
        const auto& d=pattern.cut;
        for(int p=0;p<4;p++)for(int j=1;j<d.rows;j++)for(int i=1;i<d.guides;i++){
            unsigned a=pattern.at(p,i,j),b=a-d.guides;
            V mid=(x[a]+x[b]+x[a-1]+x[b-1])*.25,adjust=mid;
            if(body.contact(adjust,.004,normal[a])<.00001)continue;
            V delta=bounded(adjust-mid,.041)*(j==1?1.99:1.);
            for(auto k:{a,b,a-1,b-1})if(pattern.vertices[k].mobile)x[k]=x[k]+delta;
        }
    }
    // The hip, a tucked thigh and the floor can form a concave pocket.
    // Resolve a trapped guide along the nearest open ray. Use one result
    // for both ends of a stitch and move the velocity reference with it.
    void freeTrapped(const Support& body){
        auto hard=body;
        hard.n=std::min(8u,body.n);
        for(unsigned i=0;i<x.size();i++){
            if(!pattern.vertices[i].mobile)continue;
            V test=x[i];
            if(hard.contact(test,.0009,normal[i])<.00002)continue;
            V next=test;
            if(hard.contact(next,.0009,normal[i],3)>.00002){
                V origin=x[i],best=next;
                double cost=.36;
                for(int d=-2;d<12;++d){
                    V axis=d==-2?normal[i]:d==-1?play::Z:play::radial(d*pi/6.);
                    V pos=origin;
                    for(int k=0;k<24;++k){
                        V checkAt=pos;double depth=hard.contact(checkAt,.0018,normal[i]);
                        if(depth<.000015){
                            double distance=length(pos-origin)+.004*(1.-dot(axis,normal[i]));
                            if(distance<cost){cost=distance;best=pos;}
                            break;
                        }
                        pos=pos+axis*std::max(.002,depth*.88);
                        pos.z=std::max(pos.z,body.floorZ+.004);
                        if(length(pos-origin)>cost)break;
                    }
                }
                next=best;
            }
            prev[i]=prev[i]+(next-x[i])*.86;x[i]=next;
        }
        for(auto& edge:pattern.links)if(edge.type==EdgeKind::Stitch)x[edge.b]=x[edge.a];
    }
    void measure(const Support& body){
        peakStretch=seamGap=bodyDepth=hemOffset=anchorError=0.;
        lowest=10.;
        for(size_t k=0;k<x.size();k++){
            auto& v=pattern.vertices[k];V z=x[k];
            if(!v.mobile)anchorError=std::max(anchorError,length(z-goals[k]));
            if(v.mobile)bodyDepth=std::max(bodyDepth,body.contact(z,0.,normal[k]));
            if(v.v>.99)hemOffset=std::max(hemOffset,length(x[k]-localBase[k]));
            lowest=std::min(lowest,x[k].z);
        }
        for(const auto& l:pattern.links){
            double d=length(x[l.a]-x[l.b]);
            if(l.type==EdgeKind::Stitch)seamGap=std::max(seamGap,d);
            if(l.type==EdgeKind::Warp||l.type==EdgeKind::Weft)
                peakStretch=std::max(peakStretch,d/l.natural-1.);
        }
    }
    void step(const Support& body,V wind={},double wetness=0.,int iterations=12){
        if(x.empty())return;
        if(ready&&length(body.hip-last.hip)>1.5){reset();++resets;}
        double wet=clip(wetness);
        for(int side:{0,1})for(int part:{0,1}){
            V a=body.arm[side][part],b=body.arm[side][part+1];
            auto& piece=sleeves[side][part];
            double len=length(b-a);
            if(len<.001)continue;
            if(!ready||piece.xyz.empty())piece.cut(len,pattern.cut.light,part,pattern.cut.sleeveEase*1000.);
            piece.step(a,b,body.armFront,dt,wind,wet,trained);
        }
        anchors(body);
        if(!ready){
            x=prev=prevGoals=goals;last=body;
            for(int j=0;j<6;j++){
                std::fill(lagrange.begin(),lagrange.end(),0.);
                elastic(j%2,wet);collision(body,2,false);
            }
            closeSeams(body);prev=x;ready=true;
        }
        const V delta=body.hip-last.hip;
        const V relative=bounded(wind-delta/dt,11.);
        for(size_t i=0;i<x.size();i++){
            const auto& q=pattern.vertices[i];
            if(!q.mobile){prev[i]=x[i];continue;}
            double v=q.v;
            V turn=body.basis.world(last.basis.local(x[i]-last.hip))-(x[i]-last.hip);
            V carried=delta+bounded(turn,.126)*(.97-.39*v);
            V adjusted=bounded(goals[i]-prevGoals[i]-carried,.05);
            V inertia=bounded(x[i]-prev[i],.077)*(.922-.028*wet);
            V air=bounded(relative+inertia*(-.35/dt),10.);
            double flow=dot(air,normal[i]);
            V drag=(air*2.61+normal[i]*(flow*std::abs(flow)*.84))*((.26+.74*v)/(1.+.79*wet));
            double spring=(q.panel%2==1?17.:48.)+85.*(1.-v);
            V force=V{0,0,-9.81}+drag+(goals[i]-x[i])*spring;
            if(q.panel%2==1){
                const double nearFloor=ease((body.floorZ+.131-x[i].z)/.14);
                force=force+body.basis.x*((q.side?1.:-1.)*nearFloor*(4.5+2.3*std::cos(q.u*8.))*v)
                       -body.basis.y*(nearFloor*6.35*v)+play::Z*(nearFloor*std::sin(q.u*10.6)*7.);
            }
            double follow=.854-.615*v;
            V old=x[i];
            x[i]=x[i]+bounded(inertia+force*(dt*dt)+carried*follow+adjusted*.49,.147);
            prev[i]=old+carried*follow+adjusted*.30;
        }
        if(trained)optimizer.apply(pattern,x);
        std::fill(lagrange.begin(),lagrange.end(),0.);
        for(int it=0;it<iterations;it++){
            elastic((it&1)!=0,wet);
            if(it==0||it==iterations/2||it+1==iterations)collision(body,1,it==iterations-1);
        }
        for(int k=0;k<5;++k){
            for(auto& edge:pattern.links)if(edge.type==EdgeKind::Weft&&pattern.vertices[edge.a].mobile){
                V d=x[edge.b]-x[edge.a];double a=length(d);
                if(a>edge.natural*1.051){
                    V push=d*(.5*(a-edge.natural*1.051)/a);
                    x[edge.a]=x[edge.a]+push;x[edge.b]=x[edge.b]-push;
                }
            }
            for(auto& edge:pattern.links)if(edge.type==EdgeKind::Warp){
                V d=x[edge.b]-x[edge.a];double a=length(d);
                if(a>edge.natural*1.065)x[edge.b]=x[edge.a]+d*(edge.natural*1.065/a);
            }
            collision(body,2,false);closeSeams(body);
        }
        if(body.hip.z-body.floorZ<.34 || body.basis.z.z<.24)freeTrapped(body);
        for(unsigned i=0;i<x.size();i++)if(pattern.vertices[i].mobile){
            V d=x[i]-prev[i];
            if(x[i].z<=body.floorZ+.00601)d=d*.419;
            maxTravel=std::max(maxTravel,length(d));prev[i]=x[i]-bounded(d,.059);
        }
        prevGoals=goals;last=body;++steps;
    }
    // One simulation clock for the actor. Rendering a second eye reads x again.
    void advance(const Support& body,double elapsed,V wind={},double wet=0.){
        if(elapsed<=0||!std::isfinite(elapsed))return;
        if(elapsed>.25)reset();
        clock+=std::min(elapsed,dt*4);
        while(clock+1.e-10>=dt){step(body,wind,wet);clock-=dt;}
    }
};
}
