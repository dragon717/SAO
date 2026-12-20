// Offline mesh audit. Link the world builders only. No calls into movement or its collision queries.
#include "../Source/Aincrad/Spatial/Space.h"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace {
using namespace ain;
struct Sample { double frame,time; V foot; double yaw,pitch,eye,forward,right,use; };
void require(bool ok,const std::string& msg) {
    if(!ok) throw std::runtime_error(msg);
}
double sq(V v){ return dot(v,v); }
double clamp01(double x){ return std::clamp(x,0.,1.); }
bool hit(const Tri& t,V a,V b) {
    V d=b-a,u=t.b-t.a,v=t.c-t.a,h=cross(d,v),q=a-t.a,k=cross(q,u);
    double det=dot(u,h);
    if(std::abs(det)<1e-12) return false;
    double x=dot(q,h)/det,y=dot(d,k)/det,z=dot(v,k)/det;
    return x>=-1e-10 && y>=-1e-10 && x+y<=1+1e-10 && z>=0 && z<=1;
}
// Squared distance between two finite segments, including parallel edges.
double edge(V a,V b,V c,V d) {
    V u=b-a,v=d-c,w=a-c;
    double A=sq(u),B=dot(u,v),C=sq(v),D=dot(u,w),E=dot(v,w);
    if(C<1e-18) return sq(w+u*clamp01(-D/A));
    double det=A*C-B*B;
    double s=det>1e-14*A*C ? clamp01((B*E-C*D)/det) : 0;
    double t=clamp01((B*s+E)/C);
    return sq(w+u*clamp01((B*t-D)/A)-v*t);
}
bool penetrates(const Tri& t,V foot) {
    V a=foot+V{0,0,.505}, b=foot+V{0,0,1.50};
    constexpr double r=.298; // 2 mm contact tolerance
    if(hit(t,a,b)) return true;
    V n=unit(cross(t.b-t.a,t.c-t.a));
    for(V p:{a,b}) if(std::abs(dot(n,p-t.a))<r &&
            hit(t,p-n*r,p+n*r)) return true;
    return std::min({edge(a,b,t.a,t.b),edge(a,b,t.b,t.c),edge(a,b,t.c,t.a)})<r*r;
}
struct Face {
    const Part* owner; const Tri* t;
    double x0,x1,y0,y1,z0,z1;
    Face(const Part& p,const Tri& f):owner(&p),t(&f),
        x0(std::min({f.a.x,f.b.x,f.c.x})),x1(std::max({f.a.x,f.b.x,f.c.x})),
        y0(std::min({f.a.y,f.b.y,f.c.y})),y1(std::max({f.a.y,f.b.y,f.c.y})),
        z0(std::min({f.a.z,f.b.z,f.c.z})),z1(std::max({f.a.z,f.b.z,f.c.z})){}
};
void plates(const World& w) {
    double previous=1e10;
    for(int i=0;i<100;i++){

        double r=w.floors[i].radius,z=i*108.6;
        const auto& f=w.floors[i];
        auto label="F"+std::string(i<9?"0":"")+std::to_string(i+1)+".Plate";
        require(f.number==i+1 && std::abs(f.z-z)<.001 && r>0 && r<previous &&
                (i>1 || std::abs(r-(5000-18*i))<.001) &&
                (i==99 || std::abs(f.clear-100)<.001),label+" datum");
        previous=r;
        double lo=1e9,hi=-1e9,m=0,area=0,bottom=0;
        for(auto& p:w.parts) if(p.name==label) {
            require(p.floor==i+1,label+" association");
            for(auto& t:p.tris){
                Face face(p,t);
                lo=std::min(lo,face.z0); hi=std::max(hi,face.z1);
                for(V v:{t.a,t.b,t.c}) m=std::max(m,std::hypot(v.x,v.y));
                double s=std::abs(cross(t.b-t.a,t.c-t.a).z)*.5;
                if(face.z0>z-.001) area+=s;
                if(face.z1<z-8.599) bottom+=s;
            }
        }
        require(std::abs(lo-z+8.6)<.001 && std::abs(hi-z)<.001 &&
                std::abs(m-r)<.001,label+" mesh radius or elevation");
        require(std::abs(area/(pi*r*r)-1)<.002 && bottom/(pi*r*r)>.96,label+" surface area");
    }
    std::cout<<"100 plates: radius, elevation, thickness, cap areas OK\n";
}
// Separate broad phase: 4 m northing bins, built from raw world triangles.
// Never query the walker's acceleration structure or use its ground heights.
struct Survey {
    std::vector<Face> faces;
    std::vector<std::vector<size_t>> rows{2502};
    static int bin(double y){return std::clamp(int((y+5002.)*.25),0,2501);}
    Survey(const World& w){
        for(auto& part:w.parts) for(auto& t:part.tris){
            Face f(part,t);
            if(f.z0>111 || f.z1<-.01) continue;
            for(int j=bin(f.y0-.31);j<=bin(f.y1+.31);++j) rows[j].push_back(faces.size());
            faces.push_back(f);
        }
    }
    double check(V p,bool interpolated=false) const {
        double best=-1e30;
        bool atSeam=false;
        auto& subset=rows[bin(p.y)];
        for(size_t j:subset){
            const Face& f=faces[j];
            if(p.x<f.x0-1e-7 || p.x>f.x1+1e-7 || p.y<f.y0-1e-7 || p.y>f.y1+1e-7 ||
               p.z+.206<f.z0 || p.z-.206>f.z1 || f.z1<best) continue;
            const Tri& t=*f.t;
            V n=cross(t.b-t.a,t.c-t.a);
            if(n.z<=0 || n.z<length(n)*.96) continue;
            V dz{0,0,.206};
            double z=p.z+dot(n,t.a-p)/n.z;
            if(hit(t,p+dz,p-dz)) best=std::max(best,z);
            // A CSV may round the centre from one side of a shared tread
            // edge to the other. Accept only a real surface within 0.1 µm.
            if(!interpolated && std::abs(z-p.z)<.002 && std::abs(best-p.z)>.002){
                for(V e:{V{1e-7,0,0},V{-1e-7,0,0},V{0,1e-7,0},V{0,-1e-7,0}})
                    atSeam |= hit(t,p+e+dz,p+e-dz);
            }
        }
        if(atSeam && std::abs(best-p.z)>.002) best=p.z;
        if(best<-1e20) throw std::runtime_error("no standing surface");
        // The intermediate point lies on one of two real treads, never the
        // imaginary ramp between them. Recorded frames must match exactly.
        if(!interpolated && std::abs(best-p.z)>.002)
            throw std::runtime_error("surface z="+std::to_string(best));
        p.z=best;
        for(size_t j:subset){
            const Face& f=faces[j];
            if(p.x<f.x0-.30 || p.x>f.x1+.30 || p.y<f.y0-.30 || p.y>f.y1+.30 ||
               p.z+.205>=f.z1 || p.z+1.8<f.z0) continue;
            if(penetrates(*f.t,p)) throw std::runtime_error("body hits "+f.owner->name);
        }
        return best;
    }
};
void stairs(const World& w,const Survey& survey){
    for(auto& part:w.parts) if(part.name=="F02.Plate"){
        for(double x:{-3.64,0.,3.64}) for(double y:{4908.51,4920.,4930.99})
            for(auto& t:part.tris) require(!hit(t,{x,y,99.99},{x,y,108.61}),"F02 stair opening blocked");
        for(V p:{V{-3.66,4920,108.6},V{3.66,4920,108.6},V{0,4908.49,108.6},V{0,4931.01,108.6}}){
            bool rim=false;
            for(auto& t:part.tris) rim |= hit(t,p+V{0,0,.01},p-V{0,0,.01});
            require(rim,"missing F02 stair rim");
        }
    }
    for(int flight=0;flight<6;++flight){
        for(int i=0;i<100;i++){
            V p{0,4705.+38.5*flight+.335*(i+.5),.181*(100*flight+i+1)};
            try{survey.check(p);}catch(...){
                std::cerr<<"flight "<<flight+1<<" tread "<<i+1<<" y="<<p.y<<" z="<<p.z<<" ";
                throw;
            }
        }
        if(flight<5) survey.check({0,4705.+38.5*flight+36.,18.1*(flight+1)});
    }
    std::cout<<"F02 aperture, 600 tread centres and 5 landings OK\n";
}
void route(const Survey& survey,const std::string& path,const std::string& mode){
    std::ifstream in(path);
    std::string line;
    require(bool(std::getline(in,line)) && line.find("frame,time,x,y,z,yaw,pitch,eye,forward,right,use")==0,"missing CSV or header");
    Sample first{},prev{},at{};
    size_t frames=0;
    double distance=0,peak=0,eyeError=0,eyeSpeed=0,top=0,upper=0,up=0,down=0;
    try{
        while(std::getline(in,line)){
            std::replace(line.begin(),line.end(),',',' ');
            std::istringstream row(line);
            Sample s{};
            for(auto v:{&s.frame,&s.time,&s.foot.x,&s.foot.y,&s.foot.z,&s.yaw,&s.pitch,&s.eye,&s.forward,&s.right,&s.use})
                require(bool(row>>*v) && std::isfinite(*v),"invalid CSV row "+std::to_string(frames+2));
            at=s;
            if(!frames) first=prev=s;
            V d=s.foot-prev.foot;
            double h=std::hypot(d.x,d.y),dt=s.time-prev.time;
            if(frames){
                require(dt>0 && dt<=.101 && s.frame==prev.frame+1,"missing frame or sampling below 10 Hz");
                peak=std::max(peak,h/dt);
                eyeSpeed=std::max(eyeSpeed,std::abs(s.eye-prev.eye)/dt);
                require(peak<=3.405,"walk speed");
                require(eyeSpeed<=5.1,"eye jump");
            }
            eyeError=std::max(eyeError,std::abs(s.eye-s.foot.z-1.65));
            require(eyeError<=.185,"eye height");
            distance+=h;
            top=std::max(top,s.foot.z);
            if(s.foot.z>=108.598 && s.foot.y>4931.) upper+=h;
            int steps=std::max(1,int(std::ceil(h/.065)));
            double level=survey.check(prev.foot);
            for(int i=1;i<=steps;++i){
                double u=double(i)/steps;
                at.foot=prev.foot+d*u;
                at.time=prev.time+dt*u;
                double z=survey.check(at.foot,i!=steps);
                require(std::abs(z-level)<=.206,"discontinuous support");
                if(z>level) up+=z-level; else down+=level-z;
                level=z;
            }
            prev=s;
            ++frames;
        }
        require(frames>0,"empty trace");
        if(mode=="welcome"){
            require(length(first.foot-spawn().foot)<.001 && length(prev.foot-V{0,-4781.29,0})<.01,
                    "intro walk did not end beyond the clock");
            require(distance>66.&&peak<2.4,"intro pace");
        }else require(length(prev.foot-first.foot)<.15,"did not return to start");
        if(mode=="shore")require(distance>332 && distance<336 && top>3.91,"pier walk incomplete");
        if(mode=="stand") require(distance<.01 && eyeError<.002,"not stationary");
        if(mode=="south" || mode=="full"){
            require(first.foot.y< -4600 && std::abs(first.foot.z)<.002,"not a southern start");
            require(distance>=(mode=="full"?19000.:150.),"trip too short");
        }
        if(mode=="north" || mode=="full"){
            require(first.foot.y<=4705. && std::abs(first.foot.z)<.002 &&
                    top>=108.598 && upper>1 && up>=108.598 && down>=108.598,"incomplete stair round trip");
        }
    }catch(...){
        std::cerr<<std::setprecision(10)<<"frame="<<at.frame<<" t="<<at.time<<" foot=("
                 <<at.foot.x<<","<<at.foot.y<<","<<at.foot.z<<") ";
        throw;
    }
    std::cout<<mode<<" "<<frames<<" frames, "<<distance<<" m walked, "<<upper<<" m on F02, "
             <<up<<" m up, "<<down<<" m down, peak "<<peak<<" m/s, eye error "
             <<eyeError<<" m, peak eye vertical speed "<<eyeSpeed<<" m/s, "<<(mode=="welcome"?"end separation ":"return error ")
             <<length(prev.foot-first.foot)<<" m\n";
}
} // namespace
int main(int argc,char** argv){
    try{
        std::string mode=argc==3?argv[2]:"full";
        require((argc==2 || argc==3) && (mode=="shore" || mode=="welcome" || mode=="stand" || mode=="north" || mode=="south" || mode=="full"),
                "usage: inspect trace.csv [south|north|full|stand|welcome|shore]");
        World w; build(w);
        plates(w);
        Survey survey(w);
        stairs(w,survey);
        route(survey,argv[1],mode);
        return 0;
    }catch(const std::exception& e){
        std::cerr<<"FAIL: "<<e.what()<<"\n";
        return 1;
    }
}
