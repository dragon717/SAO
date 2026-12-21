#pragma once
#include "Draw.h"
#include "StormDynamics.h"
#include "StormBreak.h"
#include "StormContact.h"

// All positions below are local metres; the weather record remains the four
// fields written by Save.cpp. No process-global clock or mutable particle pool.
namespace ain::play::storm {
constexpr double duration=57.9;
constexpr double landings[]={32.62,35.38,37.92,40.04,44.83,47.02,49.39};
constexpr double leaders[]={16.46,20.21,24.94,29.35,30.92};
constexpr int count=int(sizeof(landings)/sizeof(double));
constexpr double tau=2*pi;
struct Frame {
    double cloud=0,rain=0,gust=0,flash=0,clear=0;
    V eye{},wind{};
};
inline double fract(double x){return x-std::floor(x);}
inline double localRain(const Weather& w,V p){
    double d=length(flat(p-w.eye));
    return w.rain()*smooth((15.6-d)/5.2);
}
inline double envelope(double t,double peak,double halfLife){
    double d=t-peak;
    if(d<-.19||d>halfLife*5)return 0;
    return d<0?smooth(1+d/.19):std::exp(-d/halfLife);
}
inline V windAt(const Weather& w,V p){
    if(!w.active)return {};
    const double t=w.t;
    V rel=flat(p-w.eye);
    double d=length(rel),mix=smooth((t-26)/8.);
    V towards=rel/std::max(2.,d);
    double gain=smooth((t-3)/20.)*smooth((56.-t)/6.)*smooth((25.-d)/11.);
    double sweep=std::sin(t*1.7+.17*p.y)+.47*std::cos(3.7*t-.41*p.x);
    // Early convergence, later downdraft spreading out across the valley.
    V flow=V{-2.3+.32*sweep,.88+std::sin(t*.43),0}
          +towards*(-1.7+4.9*mix)+cross(Z,towards)*(2.1+.63*sweep);
    double band=frontAt(rel,t);
    return flow*gain+V{-3.1,-1.96,0}*(band*gain);
}
inline Frame sample(const Weather& w,V viewer){
    Frame out;
    out.eye=w.eye;
    if(!w.active)return out;
    out.cloud=w.shade();
    out.rain=localRain(w,viewer);
    out.wind=windAt(w,viewer);
    out.gust=sat(length(out.wind)/5.7);
    out.clear=smooth((w.t-49.8)/5.2);
    // Local cloud illumination only. Never drive eye exposure or camera pose.
    for(double t:leaders)out.flash=std::max(out.flash,.22*envelope(w.t,t,.22));
    for(double t:landings)out.flash=std::max(out.flash,.44*envelope(w.t,t,.135));
    return out;
}
inline V rainAxis(const Weather& w){
    // Upwards along the incoming drop trajectory, one metre per unit Z.
    return fallVector(w.t);
}
inline void start(Session& s,V source,V aim){
    V projected=unit(flat(aim));
    if(length(projected)<.1)projected=heading(s.player.yaw);
    V eye=flat(source)+projected*(6.7+1.7*sat(1.-aim.z));
    s.sim.weather={true,0,eye,0,projected};
    s.shelter.ready=false;
    s.emit(Sound::Rain,source,.57,9,Element::Water,eye-source);
}
inline V centre(int cell){
    return {(cell%Sim::width-Sim::extent)*Sim::patch,4+(cell/Sim::width-Sim::extent)*Sim::patch,0};
}
// The walk mesh is world space. Restrict collection to this storm and
// ignore the next floor of the tower. Geometry is not serialized twice.
inline void collect(StormShelter& cache,const World& world,int index,V centreWorld){
    const Cell& cell=world.tree[index];
    auto outside=[&](V low,V high){
        return high.x<centreWorld.x-31||low.x>centreWorld.x+31||
               high.y<centreWorld.y-31||low.y>centreWorld.y+31||
               high.z<centreWorld.z+.16||low.z>centreWorld.z+42.;
    };
    if(outside(cell.lo,cell.hi))return;
    if(cell.left>=0){
        collect(cache,world,cell.left,centreWorld);collect(cache,world,cell.right,centreWorld);return;
    }
    for(int k=cell.first;k<cell.first+cell.count;k++){
        const auto& ref=world.faces[k];const auto& tri=world.parts[ref.part].tris[ref.index];
        V a=tri.a,b=tri.b,c=tri.c;
        if(outside({std::min({a.x,b.x,c.x}),std::min({a.y,b.y,c.y}),std::min({a.z,b.z,c.z})},
                   {std::max({a.x,b.x,c.x}),std::max({a.y,b.y,c.y}),std::max({a.z,b.z,c.z})}))continue;
        cache.faces.push_back({a-origin,b-origin,c-origin,0});
    }
}
inline void prepare(Session& s,const World& world){
    auto& store=s.shelter;
    if(store.ready&&length(store.eye-s.sim.weather.eye)<.001)return;
    store.eye=s.sim.weather.eye;store.faces.clear();
    if(!world.tree.empty())collect(store,world,0,store.eye+origin);
    store.ready=true;
}
// Project oriented colliders into rain coordinates. The broad phase rejects
// most columns in two comparisons. The narrow phase clips the tilted ray to
// all six faces and the optional cut plane, including a moving roof fragment.
struct Roof {
    V center,half,cut,projected,extent,localAxis;
    Basis frame;
    double offset;
    int id;
};
struct Contact { double h=0; int id=-1; };
struct Cover {
    V axis;
    std::vector<Roof> surfaces;
    struct Triangle { V a,b,c;double area; };
    V corner{};
    std::vector<Triangle> triangles;
    std::vector<std::vector<unsigned>> bins;
    int bin(double x)const{return std::clamp(int(std::floor(x*.5)),0,31);}
    explicit Cover(const Sim& sim,V rise=Z,const StormShelter* shelter=nullptr):axis(rise){
        surfaces.reserve(sim.blocks.size()+1);
        for(int i=0;i<int(sim.blocks.size());++i){
            const auto& b=sim.blocks[i];
            add(b.position,b.half,b.basis(),b.cut,b.cutOffset,i);
        }
        add(tray-Z*.034,{.3,.216,.034},{},{},0,-2);
        if(!shelter||!shelter->ready||shelter->faces.empty())return;
        corner=shelter->eye-V{32,32,0};
        bins.resize(32*32);triangles.reserve(shelter->faces.size());
        auto project=[&](V p){return p-flat(axis)*p.z;};
        for(const auto& tri:shelter->faces){
            V a=project(tri.a),b=project(tri.b),c=project(tri.c);
            double det=cross(b-a,c-a).z;
            if(std::abs(det)<1.e-9)continue;
            unsigned ref=unsigned(triangles.size());
            triangles.push_back({a,b-a,c-a,1./det});
            int i0=bin(std::min({a.x,b.x,c.x})-corner.x),i1=bin(std::max({a.x,b.x,c.x})-corner.x);
            int j0=bin(std::min({a.y,b.y,c.y})-corner.y),j1=bin(std::max({a.y,b.y,c.y})-corner.y);
            for(int j=j0;j<=j1;j++)for(int i=i0;i<=i1;i++)bins[j*32+i].push_back(ref);
        }
    }
    void add(V p,V h,Basis frame,V cut,double offset,int index){
        V ext{};
        auto project=[&](V a){a=a-axis*a.z;ext.x+=std::abs(a.x);ext.y+=std::abs(a.y);};
        project(frame.x*h.x);project(frame.y*h.y);project(frame.z*h.z);
        surfaces.push_back({p,h,cut,p-axis*p.z,ext,frame.local(axis),frame,offset,index});
    }
    Contact top(V root)const{
        Contact hit;
        root.z=0;
        for(const auto& r:surfaces){
            if(std::abs(root.x-r.projected.x)>r.extent.x+.00001||
               std::abs(root.y-r.projected.y)>r.extent.y+.00001)continue;
            V o=r.frame.local(root-r.center),d=r.localAxis;
            double low=0,high=1.e5;
            auto clip=[&](double a,double b,double extent){
                if(std::abs(b)<1.e-9)return std::abs(a)<=extent+.00001;
                double x=(-extent-a)/b,y=(extent-a)/b;
                low=std::max(low,std::min(x,y));high=std::min(high,std::max(x,y));
                return low<=high;
            };
            if(!clip(o.x,d.x,r.half.x)||!clip(o.y,d.y,r.half.y)||!clip(o.z,d.z,r.half.z))continue;
            if(dot(r.cut,r.cut)>.000001){
                double side=dot(r.cut,d),dist=r.offset-dot(o,r.cut);
                if(std::abs(side)<1.e-9){if(dist<0)continue;}
                else if(side>0)high=std::min(high,dist/side);
                else low=std::max(low,dist/side);
            }
            if(high>=low&&high>hit.h)hit={high,r.id};
        }
        if(!bins.empty()){
            int slot=bin(root.x-corner.x)+32*bin(root.y-corner.y);
            for(unsigned index:bins[slot]){
                const auto& tri=triangles[index];
                V offset=root-tri.a;
                double x=cross(offset,tri.c).z*tri.area,y=cross(tri.b,offset).z*tri.area;
                if(x<-.00001||y<-.00001||x+y>1.00001)continue;
                double h=tri.a.z+x*tri.b.z+y*tri.c.z;
                if(h>hit.h&&h<=42.)hit={h,-3};
            }
        }
        return hit;
    }
    Contact above(V p)const{return top(p-axis*p.z);}
};
inline bool conductive(const Sim& sim,int k){
    if(k<0||k>=Sim::width*Sim::width)return false;
    auto type=sim.ground[k].type;
    return type==Surface::Pond||type==Surface::Wet;
}
// A bounded breadth-first fill, including only connected water. Dry ground,
// frozen patches and row boundaries are insulators. No rectangular wraparound.
struct Spread {
    struct Node {int k,parent,depth;};
    std::array<Node,145> path{};
    int n=0;
    explicit Spread(const Sim& sim,V p){
        int k=sim.cell(p);
        if(!conductive(sim,k)||p.z>.26)return;
        std::array<bool,Sim::width*Sim::width> seen{};
        path[n++]={k,-1,0};seen[k]=true;
        for(int i=0;i<n;i++){
            Node a=path[i];
            if(a.depth>=8)continue;
            for(int step:{1,-1,Sim::width,-Sim::width}){
                int q=a.k+step;
                if(!conductive(sim,q)||seen[q]||std::abs(q%Sim::width-a.k%Sim::width)>1)continue;
                seen[q]=true;
                path[n++]={q,i,a.depth+1};
            }
        }
    }
    int distance(int k)const{
        for(int j=0;j<n;j++)if(path[j].k==k)return path[j].depth;
        return -1;
    }
};
inline void soak(Session& s){
    auto& sim=s.sim;const auto& w=sim.weather;
    if(w.rain()<.025)return;
    Cover rain(sim,rainAxis(w),&s.shelter),vertical(sim,Z,&s.shelter);
    for(int i=0;i<int(sim.ground.size());i++){
        auto& tile=sim.ground[i];
        if(tile.type==Surface::Pond||tile.type==Surface::Frost)continue;
        V p=centre(i);
        double wet=localRain(w,p);
        if(wet<.08+.27*noise(i*131+383))continue;
        if(rain.top(p).h>.018||vertical.top(p).h>.018)continue;
        // Do not erase persistent planted or charred ground.
        if(tile.type==Surface::Bloom||tile.type==Surface::Char)continue;
        tile.type=Surface::Wet;
        tile.until=std::max(tile.until,float(sim.now+8.+wet*(6.+noise(i*83+17)*6.)));
    }
    for(int i=0;i<int(sim.blocks.size());i++){
        auto& b=sim.blocks[i];
        if(localRain(w,b.position)<.14)continue;
        if(rain.above(b.position).id==i){
            b.wet=std::max(b.wet,9.);b.burn=0;
            if(b.free&&!b.resting)b.velocity=b.velocity+windAt(w,b.position)*(.038/std::max(.35,b.mass));
        }
    }
    auto& animal=sim.boar;
    V back=animal.p+Z*1.11;
    if(localRain(w,back)>.21&&rain.above(back).h<=back.z&&vertical.above(back).h<=back.z){
        animal.wet=std::max(animal.wet,5.);animal.burn=0;
    }
}
inline V choose(const Session& s,int index){
    const auto& sim=s.sim;const auto& w=sim.weather;
    // Candidate selection is in cast space, never at fixed map coordinates.
    V base=w.eye;
    V ahead=unit(flat(base-s.feet()));
    if(length(ahead)<.1)ahead=heading(s.player.yaw);
    V right=cross(ahead,Z);
    constexpr double lateral[]={.1,-4.7,4.5,-6.2,3.4,-2.1,1.2};
    constexpr double depth[]={4.8,.1,-1.7,2.8,3.2,-3.2,-.1};
    V result=base+right*lateral[index]+ahead*depth[index];
    const V target=result;
    double best=0;
    if(index==0||index==2||index==4){
        for(const auto& b:sim.blocks){
            if(b.free||b.material==Material::Base)continue;
            V d=flat(b.position-base);
            if(length(d)>10.5||length(flat(b.position-s.feet()))<2.2)continue;
            bool wood=b.material==Material::Oak;
            double score=4.1-.39*length(flat(b.position-target))+.35*b.position.z
                        +(wood==(index==2)?2.4:0)+(b.wet>0?.5:0);
            if(score>best){best=score;result=flat(b.position);}
        }
    }else if(index==1||index==3){
        // Search the nearest real stream or connected pool.
        int k=sim.cell(result);
        if(k>=0){
            double nearest=5.6;
            for(int y=-8;y<=8;y++)for(int x=-8;x<=8;x++){
                int id=k+x+y*Sim::width;
                if(id<0||id>=int(sim.ground.size())||sim.ground[id].type!=Surface::Pond)continue;
                V p=centre(id);
                double d=length(p-target);
                if(d<nearest){nearest=d;result=p;}
            }
        }
    }else if(sim.boar.active()&&length(flat(sim.boar.p-base))<10.5){
        result=flat(sim.boar.p)+right*(index==5?2.3:-.8);
    }
    if(length(flat(result-s.feet()))<2.2)result=flat(s.feet())+ahead*3.2;
    return result;
}
inline void strike(Session& s,int index){
    auto& sim=s.sim;
    V surface=choose(s,index);
    const Hit h=s.trace(surface+Z*48,-Z,48.2);
    V p=h.kind==Species::None?surface:h.at;
    auto roof=Cover(sim,Z,&s.shelter).top(surface);
    if(roof.id<=-2&&roof.h>p.z){
        s.emit(Sound::Thunder,surface+Z*roof.h,.76,index,Element::Water,-Z);return;
    }
    s.emit(Sound::Thunder,p,.86,index,Element::Water,-Z);
    s.startleBoar(p,11.2);
    // Only the first exposed solid takes a direct hit. Neighbouring masonry
    // collapses through the existing bearing and collision solver.
    if((h.kind==Species::Ruin||h.kind==Species::Wood)&&h.id>=0&&h.id<int(sim.blocks.size())){
        auto& b=sim.blocks[h.id];
        b.scorched=true;b.ice=0;b.burn=0;
        b.integrity-=(b.wet>0?1.65:1.34)/std::max(.35,b.mass);
        if(b.integrity<=0||b.free){
            if(h.kind==Species::Wood&&breakCrate(s,h.id,p))return;
            b.free=true;b.resting=false;
            V kick=unit(flat(p-s.feet())+radial(index*2.4)*2.);
            b.velocity=clampLength(b.velocity+(kick*3.6+Z*2.4)/std::max(.5,b.mass),10.);
            b.spin=cross(kick,Z)*3.2+Z*.93;
            s.emit(h.kind==Species::Wood?Sound::Timber:Sound::Stone,p,.78,h.id,Element::Water);
        }
        return;
    }
    if(h.kind==Species::Boar){
        s.wound(sim.boar.wet>0?36.:21.,p,1.05,false,Z*.73);return;
    }
    if(h.kind!=Species::Grass&&h.kind!=Species::Water&&h.kind!=Species::None)return;
    Spread net(sim,p);
    int hops=net.distance(sim.cell(sim.boar.p));
    if(hops>=0&&sim.boar.wet>0){
        s.wound(33.-hops*2.6,sim.boar.p,.1,false,unit(flat(sim.boar.p-p))*.74);
    }else if(length(flat(sim.boar.p-p))<1.05)s.wound(15.,p,.65);
    // Only grounded, wetted contacts on a connected path receive a pulse.
    for(auto& b:sim.blocks){
        if(b.wet<=0||b.position.z>b.half.z+.12)continue;
        int distance=net.distance(sim.cell(b.position));
        if(distance<0)continue;
        b.integrity-=(.28-.024*distance)/std::max(.35,b.mass);
        if(b.integrity<=0){b.free=true;b.resting=false;b.velocity=b.velocity+Z*.51;}
    }
}
inline void advance(Session& s,double dt){
    auto& w=s.sim.weather;
    if(!w.active)return;
    double old=w.t;
    w.t=std::min(duration,w.t+dt);
    if(int(w.t*4)!=int(old*4))soak(s);
    while(w.bolt>=0&&w.bolt<count&&w.t>=landings[w.bolt]){
        strike(s,w.bolt);++w.bolt;
    }
    if(w.t>=duration)w.active=false;
}

inline void sliver(Model& g,V eye,V a,V b,double w0,double w1,double ink){
    V side=unit(cross(b-a,eye-a));
    if(dot(side,side)<.1)return;
    g.quad(a-side*w0,a+side*w0,b+side*w1,b-side*w1,ink);
}
inline V kink(V a,V b,int i,int n,unsigned seed,double scale){
    if(i==0)return a;
    if(i==n)return b;
    double q=double(i)/n;
    V axis=unit(b-a),u=unit(cross(axis,std::abs(axis.z)<.9?Z:Y)),v=cross(axis,u);
    V offset{};
    // Continuous, seeded displacement at four scales. Fixed topology across
    // frames avoids an entirely new bolt for each eye or each render tick.
    for(int k=0;k<4;k++){
        double phase=q*(4<<k);
        unsigned j=unsigned(phase),id=seed+173*k+j*7;
        double f=fract(phase);
        auto jitter=[&](unsigned x){return u*(noise(x)-.5)+v*(noise(x+3)-.5);};
        offset=offset+(jitter(id)*(1-f)+jitter(id+7)*f)*(scale/(1<<k));
    }
    return a+(b-a)*q+offset*std::min(1.,std::min(q,1-q)*7.);
}
inline void filament(Model& g,V eye,V a,V b,unsigned seed,double power,int depth,double reach=1){
    using namespace dye;
    int n=depth==0?56:depth==1?17:8;
    double span=length(b-a),scale=span*(depth==0?.18:.31);
    double width=power*(depth==0?.077:depth==1?.035:.014);
    if(width<.0005)return;
    V p=a;
    for(int i=1;i<=n;i++){
        V q=kink(a,b,i,n,seed,scale);
        double f=i/double(n);
        if(f-1./n>=reach)break;
        if(f>reach)q=p+(q-p)*sat((reach-f)*n+1.);
        double r=width*(.72+.35*noise(seed+51*i))*(depth?1-.76*f:1.);
        if(depth==0){
            V side=unit(cross(q-p,eye-p));
            for(double sign:{-1.,1.}){
                V d=side*(sign*r);
                g.quad(p+d*.6,q+d*.6,q+d*1.42,p+d*1.42,shade(Dew,.67*power));
            }
        }
        sliver(g,eye,p,q,r*.74,r*.69,shade(depth==0?Foam:Glacier,.3+.56*power));
        if(depth==0&&i%6==2&&i<44&&q.z>7.5){
            double az=noise(seed+i*19)*tau;
            V tip=q+radial(az)*(1.6+3.7*noise(seed+i+81))-Z*(1.3+4.9*noise(seed+i+71));
            filament(g,eye,q,tip,seed+811*i,power,1,sat((reach-f)*4));
        }else if(depth==1&&i==7&&q.z>5.8){
            V tip=q+radial(seed*2.4)*1.46-Z*1.06;
            filament(g,eye,q,tip,seed+811,power,2,sat((reach-f)*3));
        }
        p=q;
    }
}
inline void discharge(Model& g,const Session& s,const Event& event,double age){
    using namespace dye;
    V p=event.pos,eye=s.head();
    unsigned seed=unsigned(event.id)*223+317;
    double power=returnStroke(age);
    // Keep the last metres vertical so the path meets the traced surface.
    V start=p+Z*34+radial(seed)*4.7,stem=p+Z*std::max(1.8,7.4-p.z);
    if(age<.8){
        filament(g,eye,start,stem,seed,power,0);
        // Let the lower channel branch above the contact, while reserving
        // the final attachment for the unobstructed vertical physics ray.
        const Cover roof(s.sim,Z,&s.shelter);
        V last=stem;
        double height=stem.z-p.z;
        for(int j=1;j<=22;j++){
            double f=j/22.;
            V edge=kink(stem,p,j,22,seed+9,height*.115);
            if(f>.83||roof.top(edge).h>edge.z-.12)edge=p+Z*(height*(1-f));
            double width=(.033+.017*noise(seed+j))*power;
            sliver(g,eye,last,edge,width,width*.95,shade(Foam,.85*power));
            if((j==4||j==9)&&height>3.7){
                V tip=edge+radial(seed*1.4+j)*(.27*height)-Z*(.26*height);
                if(roof.top(tip).h<tip.z-.3)filament(g,eye,edge,tip,seed+103*j,power*.9,1);
            }
            last=edge;
        }
        if(event.id==0||event.id==2||event.id==4)
            filament(g,eye,start+X*4.3,stem,9731+seed,power*.63,0);
    }
    if(age>.93)return;
    double life=sat(1-age/.93);
    V at=p+Z*.036;
    for(int i=0;i<39;i++){
        double u=noise(seed+i*13);
        V velocity=radial(i*2.4)*(1.7+4.4*u)+Z*(1.4+4.8*noise(i+seed*7));
        V c=at+velocity*age-Z*(5.3*age*age);
        if(c.z<.04)continue;
        sliver(g,eye,c,c+unit(velocity-Z*10.6*age)*(.16*life),.018*life,.001,
               shade(i%4?Glacier:Flare,.35+.46*life));
    }
    if(p.z>.26)return;
    double wave=1-std::exp(-age*4);
    g.band(at,X,Y,.12+2.64*wave,.051*life,shade(Glacier,.45*life),44);
    Spread net(s.sim,p);
    for(int i=1;i<net.n;++i){
        auto path=net.path[i];
        double arrival=.04*path.depth;
        double fade=sat(1-(age-arrival)/.39);
        if(age<arrival||fade<=0||noise(seed+i*131)>.55)continue;
        V a=centre(net.path[path.parent].k)+Z*.069,b=centre(path.k)+Z*.069;
        V mid=(a+b)*.5+radial(i*2.4)*.108+Z*(.06*noise(i+seed));
        sliver(g,eye,a,mid,.024*fade,.015*fade,shade(Glacier,.41+.38*fade));
        sliver(g,eye,mid,b,.015*fade,.006*fade,shade(Foam,.36+.37*fade));
    }
}
inline void gathering(Model& g,const Session& s){
    using namespace dye;
    const auto& w=s.sim.weather;
    V eye=s.head();
    double t=w.t;
    for(int i=0;i<5;i++){
        double age=t-leaders[i];
        if(age<-.18||age>.81)continue;
        double strength=.67*sat(1-age/.81);
        V a=cloudCentre(s)+Z*(23.+i*.76)+radial(i*2.4)*4;
        V b=a+radial(i*2.4+2.4)*(10.+i)-Z*2.9;
        filament(g,eye,a,b,37+i*167,strength,0,sat((age+.18)/.25));
    }
    double lift=smooth((t-.16)/4.)*smooth((33.5-t)/2.7);
    if(lift<.002)return;
    for(int i=0;i<239;i++){
        double phase=fract(noise(877*i+11)+t*(.104+.097*noise(i+711)));
        double radius=(.41+13.4*noise(171*i+336))*(1-.41*phase);
        double a=i*2.39996+phase*1.88+t*.21;
        V p=w.eye+radial(a)*radius+Z*(.28+phase*phase*19.);
        double size=(.009+.025*noise(i*37+4))*lift*std::sin(phase*pi);
        if(length(p-eye)<.63)continue;
        sliver(g,eye,p-Z*size,p+Z*size*1.4,size*.62,size*.15,shade(i%5?Foam:Glacier,.68));
    }
    // A coherent column climbs from the actual release socket into the cloud.
    if(t>=6.2)return;
    for(auto it=s.events.rbegin();it!=s.events.rend();++it){
        if(it->cue!=Sound::Rain||it->element!=Element::Water)continue;
        for(int i=0;i<87;i++){
            double q=(t-noise(i*37+9)*2.18)/3.94;
            if(q<0||q>=1)continue;
            V root=it->pos+it->dir*smooth(q)+Z*(q*25.);
            V p=root+radial(i*2.4+q*8)*(.023+q*(.61+1.97*noise(i+14)));
            double width=(.003+.027*q)*(1-q*q);
            sliver(g,eye,p,p+Z*(.05+.61*q),width,width*.11,shade(i%5?Glacier:Foam,.63));
        }
        break;
    }
}
inline void debris(Model& g,const Session& s){
    using namespace dye;
    const auto& w=s.sim.weather;
    double t=w.t,lift=smooth((t-6.)/16.)*smooth((55.-t)/4.);
    if(lift<.01)return;
    // Front skirts pick up spray from the actual bank, not the camera.
    for(int i=0;i<263;i++){
        V q=w.eye+V{(noise(i*449+7)-.5)*24,(noise(i*113+17)-.5)*21,0};
        double crest=frontAt(q-w.eye,t);
        double strength=localRain(w,q)*crest;
        if(strength<.11||!s.sim.water(q))continue;
        double u=fract(t*2.1+noise(i+78));
        V d=unit(windAt(w,q));
        V a=q+d*(u*.7)+Z*(.029+u*u*.14);
        sliver(g,s.head(),a,a+d*(.25+.71*strength)+Z*.024,.022*strength*(1-u),.002,shade(Foam,.37));
    }
    for(int i=0;i<310;i++){
        double speed=.16+.09*noise(i+39),phase=fract(t*speed+noise(163*i+10));
        V base=w.eye+radial(i*2.4)*(1.5+13.5*noise(i+61));
        V d=windAt(w,base)*.81;
        V p=base+d*((phase-.5)*3.1)+Z*(.21+std::sin(phase*pi)*(1.2+4.9*noise(537*i+11)));
        double band=frontAt(flat(base-w.eye),t);
        double weight=lift*std::sin(pi*phase)*(.75+.76*band);
        p=p+Z*(std::sin(phase*10+i)*.24*band);
        weight*=smooth((length(p-s.head())-.82)/1.15);
        if(weight<.05)continue;
        V h=radial(t*(3.1+noise(i+11)*5)+i)*(.078*weight);
        V a=(Z*std::sin(t*7.3+i)+unit(cross(h,Z))*std::cos(i+t*8))*(.028*weight);
        V spine=p+unit(cross(a,h))*(.012*weight);
        for(int sign:{-1,1}){
            V edge=p+a*sign;
            V tip=p+h+Z*(.019*weight);
            g.tri(p-h,edge-h*.23,spine,shade(i%7?Leaf:Fern,.37+.21*noise(i+7)));
            g.quad(spine,edge-h*.23,edge*.85+p*.15+h*.26,tip,shade(sign>0?Fern:Leaf,.57));
        }
    }
}
inline void rainfall(Model& g,const Session& s){
    using namespace dye;
    const auto& w=s.sim.weather;
    double rain=w.rain(),t=w.t;
    if(rain<.008)return;
    V eye=s.head(),axis=rainAxis(w);
    Cover cover(s.sim,axis,&s.shelter);
    // World-space anchors, not a visor-attached particle sheet. A second,
    // shorter fall height fills the foreground with thinner streaks.
    g.begin("StormRain");
    for(int i=0;i<3510;i++){
        const bool local=i<1110;
        double radius=local?6.4:16.1;
        double h=local?6.1:15.4;
        V anchor=w.eye;
        // Recycle only particles passing the outer edge of the near volume.
        if(local){
            V delta=flat(eye-anchor);
            anchor.x+=2*radius*std::round(delta.x/(2*radius)-noise(31*i+107)+.5);
            anchor.y+=2*radius*std::round(delta.y/(2*radius)-noise(i*73+87)+.5);
        }
        V root=anchor+V{(noise(31*i+107)-.5)*2*radius,(noise(i*73+87)-.5)*2*radius,0};
        double density=localRain(w,root);
        if(density<.006||noise(i*53+5)>std::sqrt(density))continue;
        double speed=10.8+5.6*noise(17*i+331);
        double height=h*(1-fract(noise(113*i+8)+t*speed/h));
        auto impact=cover.top(root);
        double tail=(local?.13:.31)+noise(i*127+11)*(local?.32:.69);
        double low=std::max(height,impact.h+.015),high=height+tail;
        if(high<=low)continue;
        V a=root+axis*low,b=root+axis*high;
        double dist=length(a-eye);
        if(dist<.73||dist>25)continue;
        double width=(.0014+std::min(17.,dist)*.00113)*(.75+.46*noise(i+31));
        if(local)width*=smooth((radius-std::max(std::abs(root.x-eye.x),std::abs(root.y-eye.y)))/1.13);
        double gain=.34+.4*noise(i+37);
        if(width<.00008||high-low<.001)continue;
        sliver(g,eye,a,b,width,width*.62,shade(Silver,gain));
    }
    g.begin("StormSurface");
    for(int i=0;i<420;i++){
        V root=w.eye+V{(noise(i*173+12)-.5)*25.,(noise(i*901+7)-.5)*25.,0};
        if(localRain(w,root)<noise(i+7)*.84)continue;
        auto c=cover.top(root);
        V p=root+axis*c.h+Z*.042;
        if(length(p-eye)>16.)continue;
        double q=fract(t*(2.5+noise(i*7+19))+noise(i*27+5));
        if(c.id!=-1||q<.44){
            V shift=radial(2.4*i)*(.123*q);
            sliver(g,eye,p+shift,p+shift+Z*(.19*q*(1-q)),.009*(1-q),.001,shade(Foam,.52));
        }
        if(c.id==-1&&i%2==0){
            bool pond=inPond(p);
            g.band(p,X,Y,.022+q*(pond?.33:.135),.011*(1-q),shade(pond?Glacier:Silver,.53),12);
        }
    }
}
inline void wetPatch(Model& g,const Session& s,V p,int j,double until){
    using namespace dye;
    if(until<=s.sim.now||length(flat(s.head()-p))>22.)return;
    // Adjacent cells evaluate an identical corner potential. Clip each of
    // four triangles to two isolines: saturated soil and a shallower mirror.
    struct Sample {V point;double fill;};
    auto samplePoint=[&](V q,double drying){
        double r=.44+.21*std::sin(1.31*q.x+.74*q.y)+.16*std::cos(1.52*q.y-.64*q.x)
                  +.11*std::sin(3.67*q.x-2.26*q.y)+.073*std::cos(6.32*q.y+4.42*q.x);
        return Sample{q,r*drying};
    };
    int x=j%Sim::width,y=j/Sim::width;
    auto corner=[&](int dx,int dy){
        double wet=1;
        for(int v:{0,dy})for(int u:{0,dx}){
            if(x+u<0||x+u>=Sim::width||y+v<0||y+v>=Sim::width){wet=0;continue;}
            const auto& tile=s.sim.ground[j+v*Sim::width+u];
            if(tile.type==Surface::Pond)continue;
            wet=std::min(wet,tile.type==Surface::Wet?smooth((tile.until-s.sim.now)/7.8):0.);
        }
        return samplePoint(flat(p)+V{double(dx),double(dy),0}*(.5*Sim::patch),wet);
    };
    Sample corners[]={corner(-1,-1),corner(1,-1),corner(1,1),corner(-1,1)};
    auto mid=samplePoint(flat(p),smooth((until-s.sim.now)/7.8));
    auto drawLayer=[&](Sample a,Sample b,double threshold,double z,double tone){
        Sample input[]={mid,a,b};V polygon[4];int n=0;
        for(int k=0;k<3;k++){
            auto q=input[k],r=input[(k+1)%3];
            if(q.fill>threshold)polygon[n++]=q.point+Z*z;
            if((q.fill>threshold)!=(r.fill>threshold))
                polygon[n++]=q.point+(r.point-q.point)*((threshold-q.fill)/(r.fill-q.fill))+Z*z;
        }
        for(int k=2;k<n;k++)g.tri(polygon[0],polygon[k-1],polygon[k],tone);
    };
    for(int k=0;k<4;k++){
        auto a=corners[k],b=corners[(k+1)%4];
        drawLayer(a,b,.194,.012,shade(WetFilm,.19+.12*mid.fill));
        drawLayer(a,b,.488,.016,shade(WetFilm,.47+.24*mid.fill));
    }
}
inline void draw(Model& g,const Session& s){
    const auto& w=s.sim.weather;
    if(!w.active)return;
    g.begin("Storm");
    gathering(g,s);debris(g,s);rainfall(g,s);
    // Preserve the secondary, lower-energy stone impacts on the ground.
    int contacts=0;
    for(auto it=s.events.rbegin();it!=s.events.rend()&&contacts<4;++it){
        double age=s.elapsed-it->time;
        if(age>1.85)break;
        if(age<0||it->cue!=Sound::Stone||it->element!=Element::Physical||
           it->id<0||it->id>=int(s.sim.blocks.size())||it->level<.49||it->pos.z>1.22||w.t<32.6)continue;
        const auto& b=s.sim.blocks[it->id];
        if(!b.free||b.material!=Material::Stone)continue;
        ++contacts;
        for(int j=0;j<34;j++){
            double speed=.43+2.8*noise(j*107+it->serial);
            double life=.36+.74*noise(j*41+it->serial);
            V d=radial(j*2.4+it->id),root=flat(it->pos);
            double u=std::min(age,life);
            V pos=root+d*(.11+speed*(1-std::exp(-u)))+Z*(.04+u*(life-u)*2.85);
            double size=.044*(1-smooth((age-1.04)/.81))*(.46+.8*noise(it->serial+j*71));
            V side=cross(d,Z)*size;
            g.tri(pos-side,pos+side,pos+d*size+Z*size,shade(dye::Stone,.74));
            g.tri(pos-side,pos+side,pos-d*size,shade(dye::Rough,.59));
        }
    }
    for(auto it=s.events.rbegin();it!=s.events.rend();++it){
        if(it->cue!=Sound::Thunder||it->element!=Element::Water||it->id<0||it->id>=count)continue;
        double age=w.t-landings[it->id];
        if(age<0)continue;
        if(age>4.5)break;
        if(age<.93)discharge(g,s,*it,age);
        if(it->pos.z<.26&&s.sim.water(it->pos))splashCrown(g,s,it->pos,age,173*it->id+37);
        else if(it->pos.z>.37&&it!=s.events.rbegin()){
            auto hit=it-1;
            if(hit->element==Element::Water&&(hit->cue==Sound::Stone||hit->cue==Sound::Timber))
                spall(g,it->pos,age,179*it->id+19,hit->cue==Sound::Timber);
        }
    }
}
} // namespace ain::play::storm
