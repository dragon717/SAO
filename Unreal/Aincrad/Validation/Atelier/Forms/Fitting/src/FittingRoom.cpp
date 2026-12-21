#include "Costume.h"
#include "Solved.h"
#include <map>
#include <tuple>
#include <set>
#include <filesystem>

using namespace rehearsal;
namespace {
struct Mask {
    uint32_t width=0,height=0;vector<uint8_t> rg;
    bool load(int k){
        std::ifstream f("geom/mask-"+std::to_string(k/100-1)+"-"+std::to_string(k%100)+".rg",std::ios::binary);
        if(!f)return false;
        f.read((char*)&width,4);f.read((char*)&height,4);
        ok(width&&height&&width<=1024&&height<=1024,"material region");
        rg.resize(2*width*height);f.read((char*)rg.data(),rg.size());ok(bool(f),"mask bytes");return true;
    }
    uint8_t value(double u,double v,int n)const {
        if(!width)return 255;
        return rg.at(((unsigned((u-std::floor(u))*width)%width)+
          (unsigned((v-std::floor(v))*height)%height)*width)*2+n);
    }
};
using Vertex=ain::studio::Geometry::Point;
using Material=std::pair<unsigned,int>;
struct Shop {
    const Geometry& model;
    std::map<int,Mask> atlas;
    std::map<Material,vector<unsigned>> batches;
    static V axis(V p){return {-p.x,p.z,p.y};}
    static double linear(unsigned b){double x=(b&255)/255.;return x<.04045?x/12.92:std::pow((x+.055)/1.055,2.4);}
    static unsigned byte(double v){return unsigned(std::round(clamp(v)*255));}
    Material dye(const Vertex& v,double a)const{
        unsigned rgb=0;int finish=0;
        if(v.extra<-.5f){
            V hair=v.extra<-1.5?V{.70,.42,.235}:V{.128,.155,.202};
            double s=.391+.95*v.tone;
            rgb=(byte(hair.x*s)<<16)+(byte(hair.y*s)<<8)+byte(hair.z*s);finish=1;
        }else if(v.m>107.5&&v.m<109.5){
            double c=.114+.46*std::sqrt(a);rgb=(byte(c*.88)<<16)+(byte(c*.87)<<8)+byte(c*.93);finish=1;
        }else if(v.extra>.5f){
            rgb=unsigned(v.extra);
            if(v.pad>.0001f&&v.pad<.535f)finish=v.pad<=.44f?2:1;
            if(v.pad>.0001f){
                // Retain distinct metals and welts, drop only per-vertex micro-noise.
                rgb=(rgb&0xf0f0f0u)|0x080808u;
            }
        }else rgb=byte(v.tone)*0x010101;
        if(v.m>107.5&&v.m<109.5)rgb=(rgb&0xf0f0f0u)|0x080808u;
        return {rgb,finish};
    }
    explicit Shop(const Geometry& g):model(g){
        for(size_t t=0;t<g.indices.size();t+=3){
            unsigned ia=g.indices[t],ib=g.indices[t+1],ic=g.indices[t+2];
            auto& a=g.points[ia];auto& b=g.points[ib];auto& c=g.points[ic];
            int k=int(a.m+.5f);auto it=atlas.try_emplace(k);
            if(it.second&&k>0)it.first->second.load(k);
            auto& m=it.first->second;
            double u=(a.u+b.u+c.u)/3.,v=(a.v+b.v+c.v)/3.;
            if(m.value(u,v,0)<92)continue;
            auto N=cross(rgbpos(b)-rgbpos(a),rgbpos(c)-rgbpos(a));
            if(dot(N,N)<1.e-19)continue;
            if(dot(N,normal(a)+normal(b)+normal(c))<0)std::swap(ib,ic);
            auto& dest=batches[dye(a,m.value(u,v,1)/255.)];dest.insert(dest.end(),{ia,ib,ic});
        }
    }
    void write(const string& path){
        std::ofstream dst(path);
        dst<<std::fixed<<std::setprecision(6);
        dst<<"#usda 1.0\n(\n    defaultPrim = \"Traveler\"\n    metersPerUnit = 1\n    upAxis = \"Y\"\n)\n"
             "def Xform \"Traveler\" {\n";
        auto vector3=[&](V v){dst<<"("<<v.x<<","<<v.y<<","<<v.z<<")";};
        size_t tris=0;int n=0;
        for(auto& batch:batches){
            unsigned col=batch.first.first;int finish=batch.first.second;
            string id=std::to_string(n++);
            dst<<"def Material \"cloth"<<id<<"\" {\n token outputs:surface.connect = </Traveler/cloth"<<id<<"/Shader.outputs:surface>\n"
                 " def Shader \"Shader\" {\n uniform token info:id = \"UsdPreviewSurface\"\n color3f inputs:diffuseColor = ";
            vector3({linear(col>>16),linear(col>>8),linear(col)});
            dst<<"\n float inputs:roughness = "<<(finish==2?.34:finish==1?.5:.77)
               <<"\n float inputs:metallic = "<<(finish==2?.65:.012)<<"\n token outputs:surface\n }\n}\n";
            auto& indices=batch.second;
            vector<unsigned> verts,remap(model.points.size(),~0u);
            for(unsigned v:indices)if(remap[v]==~0u){remap[v]=unsigned(verts.size());verts.push_back(v);}
            dst<<"def Mesh \"seam"<<id<<"\" (\n prepend apiSchemas = [\"MaterialBindingAPI\"]\n) {\n"
                 " rel material:binding = </Traveler/cloth"<<id<<">\n uniform token subdivisionScheme = \"none\"\n"
                 " uniform bool doubleSided = true\n point3f[] points = [";
            bool first=true;
            for(unsigned k:verts){if(!first)dst<<",";first=false;vector3(axis(rgbpos(model.points[k])));}
            dst<<"]\n normal3f[] normals = [";first=true;
            for(unsigned k:verts){if(!first)dst<<",";first=false;vector3(axis(safe(normal(model.points[k]),Z)));}
            dst<<"] (\n interpolation = \"vertex\"\n )\n int[] faceVertexCounts = [";
            for(size_t i=0;i<indices.size();i+=3)dst<<(i?",3":"3");
            dst<<"]\n int[] faceVertexIndices = [";first=true;
            for(unsigned k:indices){if(!first)dst<<",";first=false;dst<<remap[k];}
            dst<<"]\n}\n";
            tris+=indices.size()/3;
        }
        dst<<"}\n";ok(bool(dst),"failed to write");
        std::cout<<path<<" triangles "<<tris<<" materials "<<n<<"\n";
    }
};
}
#include "FieldPortrait.h"
#include "EyeDetail.h"
#include "TravelerBake.h"
int main(int argc,char**argv)try{
    ok(argc==2||argc==3,"FittingRoom outputDirectory [field]");
    std::filesystem::create_directories(argv[1]);
    if(argc==3 && string(argv[2])=="field"){
        for(int i=0;i<2;++i){
            Clad actor(i==1,Layer::Cloth);
            fieldActor(actor.suit,string(argv[1])+"/Traveler"+std::to_string(i)+".bin");
        }
        return 0;
    }
    ok(argc==3,"missing field asset directory");
    studioPhoto::Portrait studio(argv[2]);
    for(int role:{0,1}){
        ain::people::Traveler hero;
        ok(studio.read(role?"Traveler1":"Traveler0",hero),"field model");
        for(int layer:{0,1,2}){
            ain::people::Person person;
            person.wardrobe.enabled=true;person.wardrobe.kit.layer=Layer(layer);
            for(int f=0;f<=17;f++)
                ok(studio.cast.player(person,hero,1,f/203.,{},0.,f/60.,true),"preview pose");
            ain::play::Model gear;
            const auto& p=person.pose;
            for(int hand:{0,1}){
                ain::play::Weapon blade;blade.select(ain::play::Tool::Sword,hand,p.eyes,ain::play::Y);blade.holster();
                blade.form=ain::play::playerBlade(role,hand==0);
                ain::people::SwordHarness(p,layer).draw(gear,blade);
            }
            Geometry dressed;
            studioPhoto::Portrait::draw(dressed,person,role,gear);
            Shop kit(dressed);kit.write(string(argv[1])+"/Look"+std::to_string(3*role+layer)+".usda");
        }
    }
}catch(std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
