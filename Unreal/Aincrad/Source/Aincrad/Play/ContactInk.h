#pragma once
#include "Draw.h"

namespace ain::play {
// Read only. No new gameplay colliders are registered. Render a thin ribbon
// for each edge of the CPU collision shapes actually queried by the game.
struct ContactInk {
    Model& g;
    V eye;
    int facets=0;
    static constexpr int limit=72;
    static double colour(ContactStage stage){
        switch(stage){
        case ContactStage::Touch:return shade(dye::Amber,.85);
        case ContactStage::Held:return shade(dye::Poison,.9);
        case ContactStage::Unarmed:case ContactStage::Occupied:case ContactStage::Blocked:return shade(dye::Heat,.81);
        default:return shade(dye::Quartz,.74);
        }
    }
    void edge(V a,V b,double width,double ink){
        V s=unit(cross(b-a,eye-a))*width;
        if(dot(s,s)<1.e-11)return;
        g.quad(a+s,b+s,b-s,a-s,ink);
    }
    void hoop(V centre,V x,V y,double radius,double ink,bool dash){
        for(int k=0;k<32;k+=dash?2:1){
            auto point=[&](int n){
                const double a=n*pi/16.;return centre+(x*std::cos(a)+y*std::sin(a))*radius;
            };
            edge(point(k),point(k+1),.00155,ink);
        }
    }
    void reach(V at,double r,double colourValue){
        if(length(eye-at)>4.)return;
        hoop(at,X,Y,r,colourValue,true);hoop(at,X,Z,r,colourValue,true);hoop(at,Y,Z,r,colourValue,true);
    }
    void fruit(const Apple& a,const ContactReport& report){
        if(a.stowed || length(a.pose.p-eye)>6.)return;
        const double ink=colour(report.obstructed?ContactStage::Blocked:report.stage);
        if(a.hand<0)reach(a.pose.p,Apple::reach,ink);
        for(int j=0;j<6;++j){
            V prev;
            for(int k=0;k<=32;k++){
                const double phi=k*pi/16.;
                const V dir=j<4?radial(j*pi*.25)*std::cos(phi)+Z*std::sin(phi):
                    radial(phi)*std::cos((j-4)*.48)+Z*std::sin((j-4)*.48);
                const V p=a.pose.at(a.onSkin(dir)+dir*.0016);
                if(k)edge(prev,p,.0013,ink);
                prev=p;
            }
        }
        if(report.touching && a.hand<0){
            g.ball(report.point,{.007,.007,.007},ink,8,5);
        }
    }
    void shape(const Session& s){
        const auto& info=s.contactReport;
        fruit(s.kept.fruit,info);
        const double blue=colour(ContactStage::Reach);
        // These bounds also drive onTray(), floorFor() and obstructed().
        if(length(eye-tray)<5.){
            const V x=X*Apple::trayX,y=Y*Apple::trayY,top=tray+Z*.003;
            edge(top-x-y,top+x-y,.0021,blue);edge(top+x-y,top+x+y,.0021,blue);
            edge(top+x+y,top-x+y,.0021,blue);edge(top-x+y,top-x-y,.0021,blue);
            hoop(top,X,Y,.139,blue,false);
        }
        for(auto& block:s.sim.blocks){
            if(length(block.position-eye)>2.6)continue;
            const auto r=block.basis();const auto extent=block.half;
            const V v[]={X*extent.x,Y*extent.y,Z*extent.z};
            for(int j=0;j<3;j++)for(int a:{-1,1})for(int b:{-1,1}){
                V centre=v[(j+1)%3]*a+v[(j+2)%3]*b;
                V p=centre-v[j],q=centre+v[j];
                const double da=dot(p,block.cut)-block.cutOffset,db=dot(q,block.cut)-block.cutOffset;
                if(da>0. && db>0.)continue;
                if(da>0. || db>0.){
                    const V split=p+(q-p)*(da/(da-db));if(da>0.)p=split;else q=split;
                }
                edge(block.position+r.world(p*1.004),block.position+r.world(q*1.004),.0017,blue);
            }
        }
        const auto& box=s.kept.chest;
        if(s.chestReady() && !box.claimed && box.closing<0.){
            if(box.opened<0.)reach(s.chestHandle(),.144,blue);
            else if(box.angle>=1.87){
                reach(s.chestHandle(),.108,blue);
                if(!(box.taken&1))reach(box.stone(),.133,blue);
                if(!(box.taken&2))for(int i=0;i<6;i++)reach(box.pile(i)+Z*(.015*Chest::count(i)),.104,blue);
            }
        }
    }
    void mesh(const World& world,int index=0){
        if(facets>=limit || index<0 || index>=int(world.tree.size()))return;
        auto& cell=world.tree[index];
        const V p=eye+origin;
        if(p.x<cell.lo.x-2.2 || p.y<cell.lo.y-2.2 || p.z<cell.lo.z-2.2 ||
           p.x>cell.hi.x+2.2 || p.y>cell.hi.y+2.2 || p.z>cell.hi.z+2.2)return;
        if(cell.left>=0){mesh(world,cell.left);mesh(world,cell.right);return;}
        for(int j=cell.first;j<cell.first+cell.count && facets<limit;j++){
            const auto& f=world.faces[j];const auto& tri=world.parts[f.part].tris[f.index];
            if(std::min({length(tri.a-p),length(tri.b-p),length(tri.c-p)})>2.2)continue;
            const V a=tri.a-origin,b=tri.b-origin,c=tri.c-origin;
            const V toward=unit(eye-(a+b+c)/3.)*.004;
            const auto tone=shade(dye::Ice,.61);
            auto wire=[&](V u,V v){
                if(length(u-v)<4.4)edge(u+toward,v+toward,.0013,tone);
            };
            wire(a,b);wire(b,c);wire(c,a);++facets;
        }
    }
};
}
