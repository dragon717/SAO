#pragma once
#include "Sequence.h"
#include "Spells.h"
#include "Turnover.h"
#include "Follow.h"
namespace rehearsal {
inline Scene animate(const BodyAsset& mesh,Shelf& shelf,int id,double u){
    if(rollTake(id))return turnover(mesh,id,u);
    if(id==39||id==40||id==56||id==59)return shoulder(mesh,id,u);
    if(id==49||id==50)return magnet(mesh,id,u);
    if(id==12||id==45||id==48)return collect(mesh,id,u);
    if(id==46||id==47)return apple(mesh,id,u);
    if(id==43)return guardShield(mesh,u);
    if(id==37||id==38)return emptyHands(mesh,id,u);
    if(id==11||id==51||id==52||id==44)return footwork(mesh,id,u);
    if(id==9||id==14||id==17)return humanReference(mesh,shelf,id,u);
    if(id==16)return jumpCut(mesh,shelf,u);
    if((id>=22&&id<=31)||id==61)return sorcery(mesh,id,u);
    if(id==3||id==8||id==13||id==15||(id>=18&&id<=21)||id==41||id==42||id==57||id==58)return bladeWork(mesh,id,u);
    Intent c;
    if(id<=2)idle(c,u,id);
    else if(id>=4&&id<=7)gait(c,u,id);
    else if((id>=32&&id<=36)||id==60)exercise(c,u,id);
    else throw std::runtime_error("unassigned action");
    const double duration=score[id-1].frames/60.;
    face(c,u*duration,id);
    if(id==35&&!mesh.rest.female){c.feet[0].center.y+=.020*c.kneel;c.travel.z-=.009*c.kneel;}
    Scene s;s.id=id;s.time=u*duration;s.phase=u;s.rig=solveBody(mesh,c);
    s.track=Y*c.travel.y;
    if(id==5)addBox(s);
    else if(c.arms[1].fingers.rod())s.use(Thing::Sword,0,1);
    return s;
}
inline void objects(const Scene& s,Geometry& g){
    Shapes shapes{g};
    for(auto& o:s.props){
        auto start=g.points.size();
        switch(o.kind){
            case Thing::Sword:shapes.sword(o.t,.0113,false,o.param>.5);break;
            case Thing::LongBlade:shapes.sword(o.t,.0123,true);break;
            case Thing::Staff:shapes.staff(o.t,.0118,o.param);break;
            case Thing::Bracket:bracket(shapes,o.t,o.param);break;
            case Thing::Box:cargo(shapes,s,o);break;
            default:accessory(shapes,o);break;
        }
        for(size_t n=start;n<g.points.size();n++){
            auto& v=g.points[n];unsigned rgb=0;float tone=v.tone;
            switch(o.kind){
                case Thing::Apple:rgb=tone<.29f?0x633e22:tone<.535f?0xbd2232:tone>.718f?0xf5da92:0x558744;v.pad=.404f;break;
                case Thing::Plinth:rgb=tone<.495f?0x585564:tone<.69f?0x91816a:0xdec69a;v.pad=.711f;break;
                case Thing::Pouch:case Thing::Box:rgb=tone>.66f?0xc39960:tone>.51f?0x9c6040:tone<.318f?0x372729:0x70422d;v.pad=.674f;break;
                case Thing::Staff:rgb=tone>.93f?0x85daf5:tone>.60f?0xe1bd77:0x784633;v.pad=.289f;break;
                case Thing::Shield:rgb=tone<.45f?0x365777:tone>.68f?0xe3ba78:0x9baebf;v.pad=.318f;break;
                case Thing::Crystal:case Thing::Target:rgb=tone>.827f?0x67e6e4:0x4ca7c1;v.pad=.241f;break;
                case Thing::Bracket:rgb=tone>.61f?0xcca35e:0x503c30;v.pad=.475f;break;
                case Thing::Sword:case Thing::LongBlade:rgb=tone>.91f?0xeaf9ff:tone>.781f?0xb2ced6:tone>.68f?0xdec18a:tone>.554f?0x677f99:tone>.478f?0x805b45:0x372e35;v.pad=tone>.545f?.279f:.646f;break;
                default:break;
            }
            v.extra=float(rgb);
        }
    }
}
inline void separateHandle(const Scene& s,Skin& skin){
    if(s.id!=48)return;
    auto& bag=s.props[1];
    auto& t=bag.t;
    auto center=t.at(-.117,-.087,.091)+Q::about(t.x,1.597*bag.param)(t.v(0,.143,.056));
    for(auto i:skin.model.hand[0]){
        auto& v=skin.positions[i];
        V offset=v-center;
        if(dot(offset,offset)<.01225*.01225){
            v=center+safe(offset,-t.x)*.01225;
            position(skin.result.points[i],v);
        }
    }
}
struct Performer{
    BodyAsset asset;
    Skin skin;
    Locks locks;
    FollowThrough soft;
    explicit Performer(bool female):asset(female?"Asuna":"Kirito"),skin(asset),locks(asset){}
    void reset(){locks.reset();soft={};}
    void pose(const Scene& s,double dt,bool measure){
        skin.update(s.rig);
        separateHandle(s,skin);
        soft.step(s.rig,asset,dt,skin.result);
        locks.update(s.rig,skin.result,dt,measure);
        objects(s,skin.result);
    }
};
inline Camera framing(const Scene& s,double yaw,double span){
    Camera c;c.center=s.track+Z*(.84+std::max(0.,span-1.94)*.235);
    c.eye=c.center+heading(yaw*deg)*4.+Z*.585;
    c.span=span;c.shadowSpan=std::max(3.36,span*1.38);
    c.radius=.076;c.light=-.65;c.floor=1;c.backdrop=.211;
    return c;
}
}
