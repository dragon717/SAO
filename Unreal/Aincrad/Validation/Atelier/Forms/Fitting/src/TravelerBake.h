#pragma once
#include "People/Traveler.h"

namespace rehearsal {
using PlayerFile=ain::people::Traveler;
inline void fieldActor(const Costume& fitting,const string& file){
    const auto& a=fitting.asset;const auto& r=a.rest;
    Geometry g=a.raw;
    for(unsigned i=0;i<g.points.size();++i){
        auto& v=g.points[i];
        if(i>=a.hairBegin){
            v.extra=r.female?-2.f:-1.f;
            if(r.female && v.y>.050f){
                const double fringe=smooth((v.y-.050)/.012)*smooth((1.485-v.z)/.056)*
                    smooth((v.z-1.377)/.019)*smooth((.061-std::abs(v.x))/.027);
                v.z+=float(.011*fringe);
            }
            continue;
        }
        if(v.tone>.48f){
            bool scalp=v.z>r.head.z+.096 && v.y<.047;
            v.extra=scalp?(r.female?float(0x91542c):float(0x151a22)):(r.female?float(0xe8c7b0):float(0xd5b39d));
        }
    }
    for(const auto& part:fitting.knit){
        auto& v=g.points[part.index];
        V pos=rgbpos(v)+unit(normal(v))*part.ease;
        if(v.z<.12)pos.z=std::max(.0013,pos.z);
        position(v,pos);v.tone=Costume::value(part.rgb);v.m=0;v.extra=float(part.rgb);v.pad=.85f;
    }
    EyeShapes curves={a.closure,a.mouth,a.smile,a.focus};
    EyeDetail eyes(g,r.female,&curves);
    Shop kit(g);
    PlayerFile data;auto& h=data.info;h.role=r.female?1:0;
    auto triple=[](V p){return PlayerFile::Triple{float(p.x),float(p.y),float(p.z)};};
    auto& rest=h.rest;
    rest.hip=triple(r.hip);rest.waist=triple(r.waist);rest.ribs=triple(r.chest);
    rest.nape=triple(r.neck);rest.head=triple(r.head);
    rest.eyes=triple({0.,.057,r.female?1.405:1.449});rest.scale=float(r.scale);
    for(int j:{0,1}){
        auto& s=r.side[j];
        rest.limb[j]={triple(s.arm),triple(s.elbow),triple(s.wrist),triple(s.hip),triple(s.knee),triple(s.ankle)};
    }
    auto joint=[](const Channel& c){
        using J=JointRole;
        int k=6+12*c.side;
        switch(c.role){
            case J::Pelvis:return 0;case J::Abdomen:return 1;case J::Ribs:return 2;case J::Chest:return 3;
            case J::Neck:return 4;case J::Skull:return 5;case J::Arm:return k;case J::JointElbow:return k+1;
            case J::ForeLow:return k+3;case J::ForeHigh:return k+4;case J::Clavicle:return k+5;
            case J::Hand:case J::Digit:return k+6;
            case J::Thigh:return k+8;case J::Knee:return k+9;case J::Shin:return k+10;
            case J::Foot:case J::Toe:return k+11;
        }
        return 0;
    };
    std::vector<unsigned> remap(g.points.size(),~0u);
    using Cell=std::tuple<int,int,int,int,int,int>;
    std::map<Cell,unsigned> grid;
    auto add=[&](unsigned i,unsigned rgb,int finish){
        if(remap[i]!=~0u)return remap[i];
        auto& v=g.points[i];
        const bool detail=v.m>=180 && v.m<200;
        int part=detail?(v.m>=190?3:1):i<a.skinEnd?0:i>=a.hairBegin?2:1;
        if(detail)rgb=unsigned(v.extra);
        // Mouth, lids and corneal windows share positions but have distinct
        // expression deltas. Never weld them into the cheek in a face LOD.
        double cell=detail?.000038:part==0?.0072:part==2?.0032:.000001;
        if(part==1 && !detail && int(v.m)==103)rgb=0x7a3b3c;
        if(part==1 && !detail && int(v.m)==110)rgb=0x4a202c;
        auto q=[&](double x){return int(std::round(x/cell));};
        auto key=Cell{q(v.x),q(v.y),q(v.z),part,int(v.m),part==1&&!detail?-int(i)-1:int(rgb)};
        auto slot=grid.try_emplace(key,unsigned(data.points.size()));
        remap[i]=slot.first->second;
        if(!slot.second)return remap[i];
        PlayerFile::Point point{};
        point.pos=triple(rgbpos(v));point.normal=triple(safe(normal(v),Z));point.rgb=rgb;
        point.part=uint8_t(part);point.rough=uint8_t(finish?.49*255:.76*255);point.metal=finish==2?166:0;
        std::map<int,double> contributions;
        if(part)contributions[5]=1.;
        else{
            auto& binding=a.binding[i];
            for(int k=0;k<4;++k)if(binding.wt[k]>0.)contributions[joint(a.channels.at(binding.id[k]))]+=binding.wt[k];
        }
        if(part==3){point.reserved=v.m>=192?1:0;point.rough=point.reserved?15:62;}
        if(part==1)point.rough=140;
        vector<std::pair<double,int>> sorted;
        for(auto pair:contributions)sorted.emplace_back(pair.second,pair.first);
        std::sort(sorted.rbegin(),sorted.rend());
        int total=0,n=0;
        for(auto pair:sorted){
            int w=std::min(255-total,int(std::round(255*pair.first)));
            if(w<=0)continue;
            point.weight[n]=uint8_t(w);point.joint[n++]=uint8_t(pair.second);total+=w;
        }
        ok(n>0,"empty binding");point.weight[0]+=255-total;
        data.points.push_back(point);return remap[i];
    };
    for(auto& batch:kit.batches){
        auto& idx=batch.second;
        for(size_t j=0;j<idx.size();j+=3){
            unsigned t[3]{};bool skip=false;
            for(int k=0;k<3;++k){
                unsigned i=idx[j+k];
                const auto& v=g.points[i];
                // Dynamic palm contact uses the hand rig and the same sleeve
                // opening as the full-size model, never two sets of fingers.
                if(i<a.skinEnd && std::abs(v.x)>std::abs(r.side[v.x>0].wrist.x)-.013 && v.z>r.hip.z+.19){skip=true;break;}
                t[k]=add(i,batch.first.first,batch.first.second);
            }
            if(skip || t[0]==t[1] || t[1]==t[2] || t[0]==t[2])continue;
            data.triangles.insert(data.triangles.end(),t,t+3);
        }
    }
    unsigned code=0;
    for(const auto* track:{&curves[0],&curves[1],&curves[2],&curves[3]}){
        std::set<unsigned> emitted;
        for(auto& delta:*track){
            unsigned i=remap[delta.id];
            if(i!=~0u && emitted.insert(i).second)data.shapes.push_back({i,code,triple(delta.d)});
        }
        ++code;
    }
    std::ifstream bank(r.female?"../clips/Asuna-61.acm":"../clips/Kirito-61.acm",std::ios::binary);
    data.bytes.assign(std::istreambuf_iterator<char>(bank),{});
    h.count=uint32_t(data.points.size());h.indices=uint32_t(data.triangles.size());
    h.deltas=uint32_t(data.shapes.size());h.bytes=uint32_t(data.bytes.size());
    std::ofstream sink(file,std::ios::binary);
    sink.write(reinterpret_cast<const char*>(&h),sizeof(h));
    auto send=[&](const auto& values){sink.write(reinterpret_cast<const char*>(values.data()),values.size()*sizeof(values[0]));};
    send(data.points);send(data.triangles);send(data.shapes);send(data.bytes);sink.close();
    std::ifstream result(file,std::ios::binary);
    vector<uint8_t> packedData(std::istreambuf_iterator<char>(result),{});
    PlayerFile loaded;
    ok(loaded.load(packedData.data(),packedData.size()),"read field actor");
    std::cout<<file<<" "<<packedData.size()<<" bytes / "<<h.count<<" points / "<<h.indices/3<<" triangles / "<<h.deltas<<" morph deltas / 61 takes\n";
}
}
