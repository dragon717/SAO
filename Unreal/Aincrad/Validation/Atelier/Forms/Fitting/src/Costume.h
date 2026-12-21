#pragma once
#include "DressPose.h"
#include "Wear/Armour.h"
namespace rehearsal {
using suit::Mesh;
struct Costume {
    suit::Cloth cloth;
    Harness kit;
    const BodyAsset& asset;
    Mesh coat,guard;
    std::vector<unsigned> keep;
    struct Knit{unsigned index;uint32_t rgb;double ease;};
    std::vector<Knit> knit;
    const suit::Bolts dye;
    StopReport stop;
    double sole[2]{},rise[2]{};
    explicit Costume(const BodyAsset& model,Layer gear=Layer::Cloth):
            kit{gear},asset(model),dye(suit::Bolts::palette(model.rest.female)){
        const auto& r=asset.rest;
        ok(cloth.cut(suit::Tailoring::fitted(r.female)),"invalid garment dimensions");
        std::vector<bool> inside(asset.skinEnd,false);
        for(unsigned i=0;i<asset.skinEnd;i++){
            V p=rgbpos(asset.raw.points[i]);double x=std::abs(p.x);
            if(p.z>r.neck.z-.007&&x<.058)continue;
            if(x>std::abs(r.side[1].wrist.x)+.001&&p.z>r.hip.z+.198)continue;
            auto swatch=dye.pants;
            if(p.z<r.side[1].ankle.z+.13)swatch=dye.shoes;
            if(p.z>r.waist.z-.11)swatch=dye.lining;
            double allowance=.0056+.0043*bell(p.z,r.side[1].knee.z,.143)*square(std::sin(44.*p.z+9.*p.y));
            if(p.z<.145)allowance=.0042;
            if(p.z<r.side[1].knee.z*.89&&p.z>.119)allowance=-.0056;
            knit.push_back({i,swatch.rgb,allowance});
            inside[i]=true;
        }
        auto& in=asset.raw.indices;keep.reserve(in.size());
        for(unsigned i=0;i+2<in.size();i+=3){
            auto v=in[i],w=in[i+1],t=in[i+2];
            if(v<inside.size()&&w<inside.size()&&t<inside.size()&&inside[v]&&inside[w]&&inside[t])continue;
            keep.insert(keep.end(),{v,w,t});
        }
    }
    static float value(uint32_t rgb){
        double y=.2126*double(rgb>>16&255)+.7152*double(rgb>>8&255)+.0722*double(rgb&255);
        return float(.063+.944*y/255.);
    }
    void start(){cloth.reset();}
    void step(Scene& s,double dt,V wind={},double wet=0){
        stop=loadLimits(s,asset.rest,kit);
        auto p=garmentPose(s.rig,asset.rest);
        auto support=suit::Support::forPose(p,asset.rest.female,kit);
        cloth.advance(support,dt,wind,wet);
    }
    static void append(Geometry& g,const Mesh& src){
        uint32_t first=uint32_t(g.points.size());
        g.points.reserve(first+src.vertices.size());
        for(auto& v:src.vertices){
            auto p=v.position,n=v.normal;
            g.points.push_back({float(p.x),float(p.y),float(p.z),value(v.color),float(n.x),float(n.y),float(n.z),v.rough,
                                float(v.u),float(v.v),0,float(v.color)});
        }
        for(auto v:src.indices)g.indices.push_back(first+v);
    }
    void dress(const Scene& scene,Geometry& out,bool detail=true){
        // Opaque clothing replaces interior triangles only in this draw list.
        // The original full body and its independent weights stay immutable.
        auto offset=unsigned(out.points.size());
        auto end=out.indices.begin()+asset.raw.indices.size();
        std::vector<unsigned> remaining;
        remaining.reserve(keep.size()+out.indices.size()-asset.raw.indices.size());
        for(auto i:keep)remaining.push_back(i);
        remaining.insert(remaining.end(),end,out.indices.end());
        out.points.insert(out.points.end(),asset.skinEnd,Geometry::Point{});
        for(unsigned v=0;v<asset.skinEnd;v++)out.points[v+offset]=out.points[v];
        for(auto& part:knit){
            auto& v=out.points[offset+part.index];auto n=unit(normal(v));
            V q=rgbpos(v)+n*part.ease;
            if(asset.raw.points[part.index].z<.12)q.z=std::max(.0013,q.z);
            position(v,q);v.tone=value(part.rgb);v.m=0;v.extra=float(part.rgb);v.pad=.85f;
        }
        auto& idx=asset.raw.indices;
        for(size_t i=0;i+2<idx.size();i+=3){
            unsigned x=idx[i],y=idx[i+1],z=idx[i+2];
            if(x>=asset.skinEnd||y>=asset.skinEnd||z>=asset.skinEnd)continue;
            if(out.points[offset+x].extra>0||out.points[offset+y].extra>0||out.points[offset+z].extra>0)
                remaining.insert(remaining.end(),{offset+x,offset+y,offset+z});
        }
        out.indices.swap(remaining);
        coat.clear();guard.clear();
        for(unsigned i=asset.hairBegin;i<asset.raw.points.size();i++)out.points[i].extra=asset.rest.female?-2.f:-1.f;
        for(unsigned i=0;i<asset.hairBegin;i++)if(out.points[i].tone>.48f){
            auto base=rgbpos(asset.raw.points[i]);
            bool scalp=base.z>asset.rest.head.z+.096&&base.y<.047;
            out.points[i].extra=scalp?(asset.rest.female?float(0x91542c):float(0x151a22)):
                asset.rest.female?float(0xe8c7b0):float(0xd5b39d);
        }
        auto body=garmentPose(scene.rig,asset.rest);
        suit::Tailor tailor(coat,body,cloth,kit,detail);
        tailor.poseSoles=true;
        for(int j:{0,1})tailor.footFrames[j]=axesOf(scene.rig.legs[j].foot.r);
        tailor.clothes();
        for(int j:{0,1}){sole[j]=tailor.soleHeight[j];rise[j]=tailor.solePush[j];}
        suit::Armour plates(guard,body,cloth,kit,detail);plates.make();
        append(out,coat);
        append(out,guard);
    }
};
struct Clad {
    Performer actor;
    Costume suit;
    explicit Clad(bool lady,Layer layer):actor(lady),suit(actor.asset,layer){}
    void reset(){actor.reset();suit.start();}
    void simulate(Scene& s,double dt=1./60.,bool measure=false,V wind={},double wet=0){
        suit.step(s,dt,wind,wet);
        actor.locks.garment=int(suit.kit.layer);
        actor.pose(s,dt,measure);
    }
    Geometry& show(const Scene& s,bool fine=true){
        suit.dress(s,actor.skin.result,fine);return actor.skin.result;
    }
};
}
