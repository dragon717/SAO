#include "Play.h"
namespace ain::play {
namespace {
V clampBox(V p,V half){
    return {std::clamp(p.x,-half.x,half.x),std::clamp(p.y,-half.y,half.y),std::clamp(p.z,-half.z,half.z)};
}
V supportSize(const Block& b){
    auto r=b.basis();
    auto positive=[](V v){return V{std::abs(v.x),std::abs(v.y),std::abs(v.z)};};
    return positive(r.x)*b.half.x+positive(r.y)*b.half.y+positive(r.z)*b.half.z;
}
double signedArea(const Log& log){
    double n=0;
    for(int j=0;j<log.n;j++)n+=cross(log.contour[j],log.contour[(j+1)%log.n]).z;
    return n*.5;
}
Log clip(const Log& log,V at,V n,double direction){
    Log result=log;result.n=0;
    auto add=[&](V p){if(result.n<32 && (result.n==0 || length(p-result.contour[result.n-1])>1e-6))
        result.contour[result.n++]=p;};
    for(int j=0;j<log.n;j++){
        V u=log.contour[j],v=log.contour[(j+1)%log.n];
        double a=direction*dot(u-at,n),b=direction*dot(v-at,n);
        if(a>=0)add(u);
        if((a<0 && b>0) || (a>0 && b<0))add(u+(v-u)*(a/(a-b)));
    }
    if(result.n>2 && length(result.contour[0]-result.contour[result.n-1])<1e-6)--result.n;
    if(result.n<3)return result;
    V mid{};
    for(int j=0;j<result.n;j++)mid=mid+result.contour[j];
    mid=mid/result.n;
    result.p=result.p+turn(mid,result.angle);
    for(int j=0;j<result.n;j++)result.contour[j]=result.contour[j]-mid;
    return result;
}
bool wedge(V r0,V r1,V axis,V v,double slack){
    double a=dot(v,axis);
    if(std::abs(a)>slack || length(v)>36.+slack)return false;
    V projected=unit(v-axis*a);
    double margin=slack/std::max(1.,length(v));
    return dot(r0+r1,projected)>0 && dot(cross(r0,projected),axis)>-margin &&
           dot(cross(projected,r1),axis)>-margin;
}
}
bool Session::chop(V p,V edge,int index){
    if(index<0 || index>=int(sim.logs.size()) || sim.logs.size()>=26 || length(flat(edge))<.001)return false;
    Log l=sim.logs[index];
    if(l.falling || l.tilt>.37 || std::abs(p.z-l.p.z)>.36)return false;
    V a=turn(flat(p-l.p),-l.angle);
    V n=unit(turn(cross(edge,Z),-l.angle));
    Log u=clip(l,a,n,-1),v=clip(l,a,n,1);
    if(u.n<3 || v.n<3 || signedArea(u)<.0018 || signedArea(v)<.0018)return false;
    V side=turn(n,l.angle);
    int pass=0;
    for(auto* out:{&u,&v}){
        double sign=pass++?1.:-1.;
        out->p=out->p+side*(sign*.007);
        if(signedArea(*out)>.053 && length(flat(out->p-firewood))<.173){
            out->settled=true;out->falling=false;
        }else{
            out->falling=true;out->settled=false;
            out->v=side*(sign*(.49+.57/(1.+23*signedArea(*out))))+Z*.76;
            out->omega=sign*(2.77+index*.13);
        }
    }
    sim.logs[index]=u;sim.logs.push_back(v);
    emit(Sound::Split,p,1,index,Element::Physical,edge);
    return true;
}
void Session::split(V start,V r0,V r1){
    V axis=unit(cross(r0,r1));
    if(length(axis)<.99 || dot(r0,r1)>.99988 || dot(r0,r1)<-.93){
        emit(Sound::Cancel,start,.36);return;
    }
    V middle=unit(r0+r1);
    Hit at=trace(start,middle,36);
    const V point=at.kind==Species::None?start+middle*6.8:at.at;
    emit(Sound::Arc,point,1,useSpatialCombat||equipped==Tool::Spell?8:0,Element::Cleave,unit(r1-r0));
    const int before=int(sim.blocks.size());
    int made=0;
    for(int i=0;i<before;i++){
        auto& b=sim.blocks[i];
        if(length(b.cut)>.1)continue;
        V margin=b.basis().local(axis);
        double range=std::abs(margin.x)*b.half.x+std::abs(margin.y)*b.half.y+std::abs(margin.z)*b.half.z;
        V disp=b.position-start;
        double d=dot(disp,axis);
        if(std::abs(d)>range-.035 || !wedge(r0,r1,axis,disp,range))continue;
        // Keep both half spaces, including their fresh cut faces.
        b.cut=margin;b.cutOffset=-d;
        b.free=true;b.resting=false;b.velocity=middle*1.17-axis*2.53+Z*1.08;
        b.spin={.51,.73,-.44};
        Block second=b;
        second.cut=-b.cut;second.cutOffset=d;
        second.velocity=middle*.92+axis*2.74+Z*1.41;second.spin=-b.spin;
        sim.blocks.push_back(second);
        ++made;
    }
    if(made)emit(Sound::Stone,at.at,.81,made,Element::Cleave);
    int n=int(sim.logs.size());
    for(int i=0;i<n;i++){
        V p=sim.logs[i].p;
        if(wedge(r0,r1,axis,p-start,.241))
            chop(p-axis*dot(p-start,axis),cross(Z,axis),i);
    }
    if(wedge(r0,r1,axis,sim.boar.p+Z*.62-start,.90)){
        aggroBoar();
        const double beforeHp=sim.boar.hp;
        wound(66.,sim.boar.p,1.19,false,middle*2.);
        if(sim.boar.hp<beforeHp)swordContact(sim.boar.p+Z*.72,unit(r1-r0),.97);
    }
    if(made)hitPause(at.at,.049);
    // Cutting an animal or an overhead arch does not stamp the ground.
    if(at.kind==Species::Grass || (at.kind==Species::Ruin && at.at.z<.12))
        paint(Element::Cleave,at.at,.56);
}
void Session::paint(Element e,V p,double r){
    int i0=std::max(-Sim::extent,int(std::floor((p.x-r)/Sim::patch)));
    int i1=std::min(Sim::extent,int(std::ceil((p.x+r)/Sim::patch)));
    int j0=std::max(-Sim::extent,int(std::floor((p.y-4.-r)/Sim::patch)));
    int j1=std::min(Sim::extent,int(std::ceil((p.y-4.+r)/Sim::patch)));
    bool steam=false;
    for(int j=j0;j<=j1;j++)for(int i=i0;i<=i1;i++){
        V q{i*Sim::patch,4.+j*Sim::patch,0};
        if(length(flat(q-p))>r)continue;
        auto& cell=sim.ground[sim.cell(q)];
        auto& s=cell.type;auto& until=cell.until;
        const bool pond=inPond(q);
        if(e==Element::Frost){
            s=Surface::Frost;until=float(sim.now+24);
        }else if(e==Element::Water){
            if(s==Surface::Flame)steam=true;
            if(s!=Surface::Frost){s=pond?Surface::Pond:Surface::Wet;until=float(sim.now+26);}
        }else if(e==Element::Fire || e==Element::Meteor){
            if(pond || s==Surface::Wet || s==Surface::Frost){
                s=pond?Surface::Pond:Surface::Wet;until=float(sim.now+6);steam=true;
            }else {s=Surface::Flame;until=float(sim.now+4.9+1.7*std::cos(i*17.93+j*14.51));}
        }else if(e==Element::Bloom && !pond){
            s=Surface::Bloom;until=0;
        }else if(e==Element::Cleave && !pond){s=Surface::Char;until=0;}
    }
    if(steam)emit(Sound::Steam,p,.66,-1,e);
}
void Session::area(Element e,V p,double r,double power,V dir,int trigger){
    const bool star=e==Element::Meteor && trigger>=0 && trigger<3;
    const double groundRadius=star?1.9+power:
        (e==Element::Meteor && trigger==3?3.4+4.*power:r);
    // Heat can scorch elevated masonry, never create a floating floor fire.
    if(e!=Element::Meteor || p.z<1.05 || !star)paint(e,p,groundRadius);
    double damage=0;
    bool freeze=false;
    switch(e){
        case Element::Fire:damage=14.+18*power;emit(Sound::Ignition,p,.72,trigger,e,dir);break;
        case Element::Meteor:damage=star?22.+10.*power:36.+30*power;emit(Sound::Rumble,p,std::max(.05,power),trigger,e,dir);break;
        case Element::Gust:damage=14.+power*18;emit(Sound::Wind,p,.69,trigger,e,dir);break;
        case Element::Frost:damage=2.;freeze=true;emit(Sound::Ice,p,.64,trigger,e,dir);break;
        case Element::Water:emit(Sound::Splash,p,.6,trigger,e,dir);break;
        case Element::Bloom:emit(Sound::Flower,p,.4,trigger,e);break;
        case Element::Vortex:emit(Sound::Wind,p,.76,trigger,e);break;
        case Element::Physical:emit(Sound::Edge,p,.69,trigger,e,dir);break;
        default:break;
    }
    if(damage>0 && trigger<100){
        double radius=star?2.85:e==Element::Frost?2.3:3.3+2.7*power;
        wound(damage,p,radius,freeze,e==Element::Gust?unit(flat(dir))*4.:V{});
    }
    if(e==Element::Meteor || e==Element::Fire || e==Element::Gust)
        startleBoar(p,e==Element::Meteor?12.:e==Element::Gust?6.5:7.7);
    if(length(sim.boar.p-p)<r+1.){
        if(e==Element::Water){sim.boar.wet=9;sim.boar.burn=0;}
        if(e==Element::Fire && sim.boar.wet<.01)sim.boar.burn=1.8;
    }
    for(int i=0;i<int(sim.blocks.size());i++){
        Block& b=sim.blocks[i];
        Basis basis=b.basis();
        V offset=p-b.position;
        double dist=length(offset-basis.world(clampBox(basis.local(offset),b.half)));
        if(dist>r)continue;
        double s=std::max(0.,1.-dist/std::max(.01,r));
        if(e==Element::Water){b.burn=0;b.wet=14.;continue;}
        if(e==Element::Frost){b.burn=0;b.ice=6.+4*b.wet/14.;continue;}
        if(e==Element::Bloom || e==Element::Time || e==Element::Cleave)continue;
        if(e==Element::Fire || e==Element::Meteor){
            b.scorched=true;b.ice=0;
            if(b.material==Material::Oak && b.wet<.01)b.burn=3.96;
        }
        // Applied energy is local. An intact stone has a much higher impulse
        // threshold than a clay jar or a joint already weakened by a hit.
        double force=e==Element::Meteor?1.67+power*.52:
                     e==Element::Vortex?1.83:e==Element::Gust?.63+.76*power:
                     e==Element::Physical?.32+.93*power:.26+.39*power;
        double resistance=b.material==Material::Base?1.44:b.mass;
        if(b.ice>0)resistance*=.72;
        b.integrity-=force*s/std::max(.11,resistance);
        if(b.integrity<=0 || b.free){
            V push=unit(b.position-p+Z*.228);
            if(e==Element::Meteor && length(flat(push))<.53){
                // A centred vertical impact ejects material radially from
                // the lower joint. Resolve the weakest seam per course.
                V seam=radial(i*2.399963+1.814);
                push=unit(flat(dir)*.74+seam*1.53+push*.36+Z*.21);
            }
            if(e==Element::Gust || e==Element::Physical)push=unit(dir+Z*.41);
            b.velocity=clampLength(b.velocity+push*(s*(1.6+5.1*power)/std::max(.42,b.mass)),15.);
            b.spin=V{std::cos(i*8.52),std::sin(11.29*i),std::cos(5.*i)}*(1.+s*2.);
            if(!b.free)emit(b.material==Material::Oak?Sound::Timber:Sound::Stone,b.position,.58,i,e);
            b.free=true;b.resting=false;
        }
    }
}
void Session::stepBody(double dt){
    for(int i=0;i<int(sim.blocks.size());i++){
        auto& b=sim.blocks[i];
        b.wet=std::max(0.,b.wet-dt);b.ice=std::max(0.,b.ice-dt);
        if(b.burn>0){
            b.burn-=dt;b.integrity-=dt*.623;
            if(b.integrity<0 && !b.free){b.free=true;emit(Sound::Timber,b.position,.61,i);}
        }
        if(!b.free){
            auto missing=[&](int k){return k>=0 && sim.blocks[k].free &&
                (length(sim.blocks[k].position-sim.blocks[k].base)>.21 || length(sim.blocks[k].cut)>.1);};
            if(missing(b.from)||missing(b.to)){
                b.free=true;b.spin={.18+.33*std::sin(i*6.1),.119*i,.261};
                b.velocity={.62*std::sin(i*2.4),.69*std::cos(i*3.76),-.38};
            }
        }
        if(!b.free && b.column>=4 && b.column<=6 && b.tier>=7){
            // The two shoulders of a stone arch depend on the same keystone.
            for(const auto& top:sim.blocks)if(top.column==b.column && top.tier==11 &&
                (top.free||top.integrity<=0)){b.free=true;b.resting=false;break;}
        }
        if(b.free && b.resting){
            V half=supportSize(b);
            if(b.position.z>half.z+.025){
                bool bearing=false;
                for(const auto& below:sim.blocks){
                    if(&below==&b || below.position.z>=b.position.z || (below.free&&!below.resting))continue;
                    V size=supportSize(below),offset=b.position-below.position;
                    if(std::abs(offset.z-half.z-size.z)<.058 && std::abs(offset.x)<half.x+size.x-.024 &&
                       std::abs(offset.y)<half.y+size.y-.024){bearing=true;break;}
                }
                if(!bearing)b.resting=false;
            }
        }
        if(!b.free || b.resting)continue;
        b.velocity.z-=9.81*dt;
        b.velocity=b.velocity*std::exp(-dt*.136);
        b.position=b.position+b.velocity*dt;b.angle=b.angle+b.spin*dt;
        V ext=supportSize(b);
        if(b.position.z<ext.z){
            if(b.velocity.z<-1.52)emit(b.material==Material::Oak?Sound::Timber:Sound::Stone,b.position,
                std::min(.91,-b.velocity.z*.082),i);
            b.position.z=ext.z;
            b.velocity.z=std::abs(b.velocity.z)*.18;
            b.velocity.x*=.74;b.velocity.y*=.74;b.spin=b.spin*.59;
            if(length(b.velocity)<.16&&length(b.spin)<.11){b.resting=true;b.velocity=b.spin={};}
        }
        if(sim.boar.active()&&length(b.position-(sim.boar.p+Z*.58))<.82 && length(b.velocity)>3.4){
            wound(6.7*b.mass,b.position,1.23,false,flat(b.velocity)*.13);b.velocity=b.velocity*.37;
        }
    }
    // Sequential contacts keep neighbouring rubble from occupying the same
    // volume. Freshly cut halves are free to separate along their cut normal.
    for(size_t i=0;i<sim.blocks.size();++i){
        auto& a=sim.blocks[i];
        if(!a.free || a.resting || length(a.cut)>.1)continue;
        V ha=supportSize(a);
        for(size_t j=0;j<sim.blocks.size();++j){
            if(i==j)continue;
            auto& b=sim.blocks[j];
            if(length(b.cut)>.1 || (b.free && j<i && !b.resting))continue;
            V d=a.position-b.position;
            if(dot(d,d)>6.)continue;
            V h=ha+supportSize(b);
            V delta{h.x-std::abs(d.x),h.y-std::abs(d.y),h.z-std::abs(d.z)};
            if(delta.x<.001||delta.y<.001||delta.z<.001)continue;
            double penetration=std::min({delta.x,delta.y,delta.z});
            V axis=delta.z==penetration?Z:(delta.x==penetration?X:Y);
            if(dot(axis,d)<0)axis=-axis;
            double push=dot(axis,a.velocity-b.velocity);
            if(!b.free && b.from>=0 && push<-5.1){
                b.integrity-=(-push-4.6)*.11*a.mass;
                if(b.integrity<=0)b.free=true;
            }
            double mix=b.free && !b.resting?.5:1.;
            a.position=a.position+axis*(penetration*mix);
            b.position=b.position-axis*(penetration*(1.-mix));
            if(push<0){
                a.velocity=a.velocity-axis*(1.11*push*mix);
                b.velocity=b.velocity+axis*(1.11*push*(1.-mix));
            }
            if(axis.z>.8 && b.resting){a.spin=a.spin*.84;a.velocity=a.velocity*.85;}
            if(axis.z>.8 && b.resting && length(a.velocity)<.12 && length(a.spin)<.15){
                a.resting=true;a.velocity=a.spin={};
            }
        }
    }
    for(auto& l:sim.logs){
        if(!l.falling || l.settled)continue;
        l.v.z-=9.81*dt;l.p=l.p+l.v*dt;
        l.angle+=l.omega*dt;
        l.tilt=std::min(pi*.5,l.tilt+std::abs(l.omega)*dt);
        double r=0;
        for(int j=0;j<l.n;j++)r=std::max(r,std::abs(l.contour[j].x));
        double bottom=std::max(.033,r*std::sin(l.tilt)+.253*std::cos(l.tilt));
        const bool atop=length(flat(l.p-firewood))<.343 && l.p.z>firewood.z+bottom-.083;
        if(atop)bottom+=firewood.z;
        if(l.p.z<bottom){
            if(l.v.z<-1.)emit(Sound::Timber,l.p,.57);
            l.p.z=bottom;l.v.z=std::abs(l.v.z)*.192;
            // A sliding cut must keep its outward impulse across the flat
            // wood top. Apply rolling drag per second, not once per frame.
            const double drag=atop?std::exp(-1.08*dt):std::exp(-19.*dt);
            l.v.x*=drag;l.v.y*=drag;l.omega*=atop?std::exp(-1.6*dt):std::exp(-37.4*dt);
            if(length(l.v)<.142){l.settled=true;l.v={};l.omega=0;}
        }
    }
}
} // namespace ain::play
