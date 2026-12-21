#include "Solved.h"
#include "CookBank.h"
#include <chrono>
using namespace rehearsal;
namespace codec=mo::cook;
static void bake(BodyAsset& mesh,Shelf& shelf){
    string name=mesh.rest.female?"Asuna":"Kirito";
    vector<mo::wire::Bone> fields;
    for(int j=0;j<ReadyTrack::channels;j++){
        mo::wire::Bone bone;
        codec::tag(bone.tag,ReadyTrack::label(j));
        fields.push_back(bone);
    }
    vector<codec::Take> list;
    uint64_t raw=0,total=0,cues=0;
    for(unsigned id=1;id<=score.size();++id){
        auto count=score[id-1].frames;
        codec::Take item;item.id=id;item.name=score[id-1].title;
        ReadyTrack::States before{};
        for(int n=0;n<count;++n){
            auto f=animate(mesh,shelf,id,n/double(count-1));auto state=ReadyTrack::switches(f);
            auto pose=ReadyTrack::encode(f);
            item.data.insert(item.data.end(),pose.begin(),pose.end());
            for(uint16_t k=0;k<state.size();k++)if(!n||before[k]!=state[k])
                item.cues.push_back({uint32_t(n),1,k,float(state[k])});
            before=state;
        }
        raw+=item.data.size()*sizeof(mo::Transform);total+=count;cues+=item.cues.size();
        list.push_back(std::move(item));
    }
    auto data=codec::assemble(fields,list);
    codec::store("../clips/"+name+"-61.acm",data);
    Playback ready(mesh.rest);
    std::ofstream csv("../analysis/"+name+"-codec.csv");
    csv<<"id,title,frames,fields_per_frame_B,events,position_mm,angle_deg,grasp_mm,tip_mm\n";
    double worst=0,rot=0,grip=0,tip=0;
    for(unsigned i=1;i<=list.size();i++){
        auto clip=ready.file.view().find(i);
        double err=0,angleMax=0,weapon=0,finger=0;
        for(unsigned n=0;n<clip.clip.frames;++n){
            double u=n/double(clip.clip.frames-1);
            Scene a=animate(mesh,shelf,i,u),b=ready.read(i,u);
            auto pa=ReadyTrack::encode(a),pb=ReadyTrack::encode(b);
            ok(ReadyTrack::switches(a)==ReadyTrack::switches(b),"contact timing");
            for(unsigned j=0;j<pa.size();j++){
                auto h=unpack(pa[j]),g=unpack(pb[j]);
                err=std::max(err,length(h.p-g.p)*1000.);
                angleMax=std::max(angleMax,turnAngle(h.r,g.r)/deg);
            }
            for(int j:{0,1}){
                auto& h=a.rig.arms[j].hand;auto& g=b.rig.arms[j].hand;
                finger=std::max(finger,length(h.grasp-g.grasp)*1000.);
                weapon=std::max(weapon,length((h.grasp+h.axis)-(g.grasp+g.axis))*1000.);
            }
        }
        csv<<i<<','<<clip.clip.tag<<','<<clip.clip.frames<<','<<clip.clip.stride<<','<<clip.clip.eventCount<<','<<err<<','<<angleMax<<','<<finger<<','<<weapon<<'\n';
        worst=std::max(worst,err);rot=std::max(rot,angleMax);grip=std::max(grip,finger);tip=std::max(tip,weapon);
    }
    std::vector<double> us;double probe=0;
    for(int j=-50;j<=18000;j++){
        int index=1+(j+61)%61;double t=std::fmod((j+64)*.7514823,1.);
        auto a=std::chrono::steady_clock::now();
        auto frame=ready.read(index,t);
        probe+=frame.rig.arms[j&1].hand.grasp.z;
        double time=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-a).count();
        if(j>=0)us.push_back(time);
    }
    std::sort(us.begin(),us.end());
    std::cout<<name<<" takes="<<list.size()<<" frames="<<total<<" events="<<cues<<" expanded="<<raw
             <<" ACM2="<<data.src.size()<<" max_field_mm="<<worst<<" max_angle_deg="<<rot<<" max_hand_mm="<<grip
             <<" unit_shaft_error_mm="<<tip<<" p50_us="<<us[9000]<<" p95_us="<<us[17100]<<std::endl;
    ok(worst<.65&&rot<.025&&grip<.2&&tip<.38&&std::isfinite(probe),"loss budget");
}
int main()try{
    Shelf shelf;ok(shelf.load("../clips/Source.acm"),"Source");
    BodyAsset k("Kirito"),a("Asuna");bake(k,shelf);bake(a,shelf);
}catch(std::exception&e){std::cerr<<"Cannot cook: "<<e.what()<<"\n";return 1;}
