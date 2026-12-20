#include "../Validation/Views.h"
#include <iostream>
#include <map>
#include <set>
#include <iomanip>
namespace {
using namespace ain;
void require(bool ok,const std::string& message){if(!ok)throw std::runtime_error(message);}
struct Bounds {
    V lo{1e30,1e30,1e30},hi{-1e30,-1e30,-1e30};
    void add(V p){
        lo={std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)};
        hi={std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)};
    }
    bool touches(V p,V d,double maxT) const{
        double minT=0;
        auto axis=[&](double a,double b,double x,double v){
            if(std::abs(v)<1e-11) return x>=a&&x<=b;
            double near=(a-x)/v,far=(b-x)/v;
            if(near>far) std::swap(near,far);
            minT=std::max(minT,near);maxT=std::min(maxT,far);
            return minT<=maxT;
        };
        return axis(lo.x,hi.x,p.x,d.x)&&axis(lo.y,hi.y,p.y,d.y)&&axis(lo.z,hi.z,p.z,d.z);
    }
};
struct Survey {
    const World& w;
    std::vector<Bounds> bounds;
    explicit Survey(const World& world):w(world){
        std::set<std::string> names;
        for(const auto& part:w.parts){
            require(!part.tris.empty() && names.insert(part.name).second, "empty or duplicate "+part.name);
            Bounds b;
            for(const Tri& t:part.tris){
                require(t.tone>=0&&t.tone<=1&&length(cross(t.b-t.a,t.c-t.a))>1e-10,"degenerate "+part.name);
                for(V p:{t.a,t.b,t.c}){
                    require(std::isfinite(length(p)), "nonfinite vertex");b.add(p);
                }
            }
            bounds.push_back(b);
        }
    }
    std::string nearest(V origin,V end,const char* ignore=nullptr) const {
        double hit=1.;
        std::string name;
        V d=end-origin;
        for(size_t i=0;i<w.parts.size();i++){
            const Part& part=w.parts[i];
            if(ignore && part.name==ignore)continue;
            V p=origin;
            if(!bounds[i].touches(p,d,hit)) continue;
            for(const Tri& t:part.tris){
                V u=t.b-t.a,v=t.c-t.a,q=cross(d,v);
                double det=dot(u,q);
                if(std::abs(det)<1.e-12) continue;
                V r=p-t.a;
                double a=dot(r,q)/det;
                if(a<0 || a>1) continue;
                V z=cross(r,u);
                double b=dot(d,z)/det;
                if(b<0 || a+b>1) continue;
                double k=dot(v,z)/det;
                if(k>1e-9 && k<=hit){hit=k;name=part.name;}
            }
        }
        return name;
    }
    void landmarks() const{
        std::map<std::string,V> marks={
            {"F01.Clock",{8.4,-4798.3,11.60}},
            {"F01.Transfer",{0,-4800.,3.67}},
            {"F01.PalaceVault",{0,-4667.,48.}}
        };
        for(const auto& item:marks){
            const std::string& name=item.first;V at=item.second;
            for(const auto& viewName:{"outer","start",name=="F01.PalaceVault"?"domeRear":"back"}){
                tour::Shot cam=tour::view(viewName);
                auto first=nearest(cam.eye,at);
                V f=unit(cam.aim-cam.eye),r=unit(cross(f,{0,0,1})),u=cross(r,f);
                double half=std::tan(cam.field*pi/360);
                V delta=at-cam.eye;
                double nz=dot(delta,f);
                double sx=dot(delta,r)/(nz*half),sy=dot(delta,u)/(nz*half*9/16);
                std::cout<<name<<' '<<viewName<<" | depth="<<length(delta)<<"m | first="<<first
                         <<" sensor="<<(sx+1)*.5<<","<<(1-sy)*.5<<"\n";
                require(first==name,"blocked landmark "+name+" by "+first);
                require(nz>0 && std::max(std::abs(sx),std::abs(sy))<1.,"out of frame: "+name+" at "+viewName);
            }
        }
        const auto& s=spawn();
        require(nearest({1,-4608,1.65},{0,-4667,48})=="F01.Palace","near cornice no longer obstructs dome");
        // Cast once onto the raised letters, once onto the plane immediately behind them.
        require(nearest({0,-4732,1.65},{0,-4660,1.65})=="F01.Inscription","missing bronze face of memorial");
        require(nearest({0,-4732,1.65},{0,-4660,1.65},"F01.Inscription")=="F01.Stela","blocked axis through palace gate");
        require(nearest({0,-4732,1.65},{0,-4650,1.65},"F01.Inscription")=="F01.Stela","stele not occluding the rear");
        require(nearest({0,-4641,2.87},{0,-4688,2.87},"F01.Inscription")=="F01.Stela","stele not occluding the gate");
        require(nearest({0,-4732,1.65},{0,-4681,1.65}).empty(),"gate blocks sight");
        require(nearest({0,4721,10},{0,4721,117})=="F01.Vestibule","upper chamber exposed");
        require(nearest({0,4921,106},{0,4921,141}).empty(),"visible shaft not open");
        auto prev=tour::approach(0);
        for(int i=1;i<=840;++i){
            auto curr=tour::approach(i/840.);
            std::string hit=nearest(prev.eye,curr.eye);
            require(hit.empty(),"flight hit "+hit);
            prev=curr;
        }
        require(length(prev.eye-tour::walking(s).eye)<.0001 &&
                length(prev.aim-tour::walking(s).aim)<.0001,"survey does not join player");
        std::cout<<"840 continuous survey segments clear; sight and occlusion checks passed\n";
    }
};
void horizontal(Player& p,const World& w,V goal){
    V d=goal-p.foot;d.z=0;
    p.yaw=std::atan2(d.x,d.y);
    step(w,p,{1,0,false},length(d)/3.4);
}
void regressions(const World& w){
    Player p=spawn();
    for(int n=0;n<2;n++){
        p=spawn();
        p.foot.z=w.floors[n].z; p.eyeZ=p.foot.z+eyeHeight;
        double r=w.floors[n].radius;
        p.foot.y=std::sqrt(r*r-p.foot.x*p.foot.x)-7.6;
        if(n==1) p.foot.x=140.;
        for(int side:{-1,1}){
            Player q=p;
            const double x=365.*side;
            double y=std::sqrt(r*r-x*x);
            q.foot.x=x;q.foot.y=y-3.60;
            require(canStand(w,q,q.foot),"blocked guard approach");
            horizontal(q,w,{x,y-.15,0});
            double rad=std::hypot(q.foot.x,q.foot.y);
            std::cout<<"rail probe from "<<p.foot.x<<","<<p.foot.y<<" to "<<q.foot.x<<","<<q.foot.y<<" r="<<rad<<"\n";
            require(rad<r-1.5 && rad>r-3,"end of guard bypassed or not reached");
            for(int k=360;k>=110;k-=5){
                horizontal(q,w,{k*double(side),std::sqrt((r-.59)*(r-.59)-k*k),0});
                require(std::hypot(q.foot.x,q.foot.y)<r-1.5 && canStand(w,q,q.foot),"outside edge");
            }
            std::cout<<"F"<<n+1<<" rail "<<side<<" stopped radius "<<rad<<" / "<<r<<"\n";
        }
    }
    p=spawn();p.foot={0,4992.,0};
    horizontal(p,w,{45,4992.,0});horizontal(p,w,{-45,4992,0});
    require(length(p.foot-V{-45,4992,0})<.0001,"north rear blocked");
    horizontal(p,w,{45,4992,0});
    require(length(p.foot-V{45,4992,0})<.0001,"north return blocked");
    horizontal(p,w,{45,4900,0});
    require(p.foot.y>4978 && canStand(w,p,p.foot),"maze walk-through");
    std::cout<<"Rear of north tower traversable in both directions. Wall stops at "<<p.foot.y<<"\n";
    p=spawn();p.yaw=pi*.5;
    step(w,p,{1,0,false},2.);
    require(p.foot.x>6.75 && canStand(w,p,p.foot),"annular walkway blocked between columns");
    p=spawn();horizontal(p,w,{.12,-4843.21,0});
    p.yaw=pi*.5;step(w,p,{1,0,false},2.);
    require(p.foot.x<2.3 && p.foot.x>1.4 && canStand(w,p,p.foot),"passed through inner column");
    for(int rate:{24,30,60,90,120}){
        Player walker{{1.1,4704,0},0,.18,eyeHeight};
        const double dt=1./rate;
        for(int sign:{1,-1}){
            double peak=0,dy=0,low=sign==1?0:levelRise;
            walker.yaw=sign==1?0.:pi;
            int crossed=0;
            for(int i=0;i<rate*69;i++){
                auto prev=walker;
                step(w,walker,{1,0,false},dt);
                require(canStand(w,walker,walker.foot),"unsupported");
                double dz=(walker.foot.z-prev.foot.z)*sign;
                if(dz>.1) ++crossed;
                require(dz<.205 && dz>-.01,"riser skipped or reversed");
                peak=std::max(peak,std::abs(walker.eyeZ-prev.eyeZ)*rate);
                dy=std::max(dy,std::abs(walker.eyeZ-walker.foot.z-eyeHeight));
            }
            require(crossed==600 && std::abs(std::abs(walker.foot.z-low)-levelRise)<.01,"wrong stair count");
            step(w,walker,{0,0,false},.75);
            require(std::abs(walker.eyeZ-walker.foot.z-eyeHeight)<.001,"eye does not settle");
            require(peak<5.1 && dy<=.185,"eye jump");
            std::cout<<rate<<" Hz, direction "<<sign<<" crossed "<<crossed<<" risers, peak vertical eye speed "<<peak<<", max eye error "<<dy<<"\n";
        }
        require(length(walker.foot-V{1.1,4704,0})<.001,"stair drift");
    }
}
}
int main(){
    try{
        World w;build(w);std::cout<<std::fixed<<std::setprecision(4);
        Survey(w).landmarks();regressions(w);
        return 0;
    } catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<"\n";return 1;}
}
