#include "Trial.h"
using namespace rehearsal;
int main(int argc,char**argv)try{
    Shelf shelf;ok(shelf.load("../clips/Source.acm"),"bank");
    Performer male(false),female(true);
    for(int arg=1;arg<argc;arg++)for(auto model:{&male,&female}){
        int id=atoi(argv[arg]);auto& m=model->asset;
        string tag=std::to_string(id)+(m.rest.female?"A":"K");
        std::ofstream out("../analysis/grip"+tag+".csv");
        out<<"frame,side,miss,alpha,axial,roll,deviate,slant,bend,elbowstep,handstep,blade,DQelbow,DQhand,reach,wrX,wrY,wrZ,cosa,err,bad\n";
        Scene prev;
        for(int n=0;n<score[id-1].frames;n++){
            auto scene=animate(m,shelf,id,n/double(score[id-1].frames-1));auto& f=scene.rig;
            for(int j:{0,1}){
                auto& arm=f.arms[j];auto& a=arm.hand;auto& old=prev.rig.arms[j];
                auto& t=scene.props[0].t;V offset=a.grasp-t.p;auto& r=m.rest.side[j];
                V fore=unit(arm.chain.b-arm.chain.m);
                out<<n<<','<<j<<','<<1000*length(reject(offset,t.z))<<','<<angle(a.axis,t.z)/deg<<','<<dot(offset,t.z)*1000<<','<<arm.twist/deg<<','<<arm.ulnar/deg<<','<<a.fingers.slant/deg<<','<<arm.chain.flexion()/deg<<','<<1000*length(arm.chain.m-old.chain.m)<<','<<1000*length(arm.chain.b-old.chain.b)<<','<<angle(prev.props[0].t.z,t.z)/deg<<','<<turnAngle(old.upper,arm.upper)/deg<<','<<turnAngle(old.hand.attitude,a.attitude)/deg<<','<<length(arm.chain.b-arm.chain.a)/r.reach()<<','<<arm.chain.b.x<<','<<arm.chain.b.y<<','<<arm.chain.b.z<<','<<dot(fore,t.z)<<','<<dot(unit(arm.chain.b-arm.chain.a),t.z)<<','<<dot(a.down,arm.hand.down)<<'\n';
            }
            prev=scene;
        }
    }
}catch(std::exception&e){std::cerr<<e.what()<<"\n";return 1;}
