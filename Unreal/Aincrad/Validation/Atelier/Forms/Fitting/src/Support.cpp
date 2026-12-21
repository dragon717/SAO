#include "Trial.h"
using namespace rehearsal;
int main(int argc,char**argv){
    Shelf shelf;
    shelf.load("../clips/Source.acm");
    for(auto name:{"Kirito","Asuna"}){
        BodyAsset asset(name);Skin skin(asset);int id=argc>1?atoi(argv[1]):10;
        int n=score[id-1].frames;
        for(int j=0;j<n;j++){
            auto s=animate(asset,shelf,id,double(j)/(n-1));auto& f=s.rig;
            skin.update(f);
            V skull=f.skull;
            double h=10,p=10,hair=10,base=10,hand=10,upper=10,el=10,feet=10,seat=10;
            for(unsigned i=0;i<asset.raw.points.size();i++){
                V raw=rgbpos(asset.raw.points[i]);double z=skin.result.points[i].z;
                if(i<asset.skinEnd){p=std::min(p,z);
                    if(std::abs(raw.x)>.31&&raw.z>1.09)el=std::min(el,z);
                    if(std::abs(raw.x)<.206&&raw.z>1.12)upper=std::min(upper,z);
                    if(raw.z<.14)feet=std::min(feet,z);
                    if(raw.z>.75&&raw.z<1.12)seat=std::min(seat,z);
                    if(skin.info[i].hand>=0)hand=std::min(hand,z);
                }
                else if(i<asset.hairBegin)h=std::min(h,z);
                else if(!asset.rest.female||raw.z>1.385)hair=std::min(hair,z);
                base=std::min(base,z);
            }
            std::cout<<name<<" "<<j;
            for(double v:{s.phase,f.pelvis.x,f.pelvis.y,f.pelvis.z,h,hair,p,hand,upper,el,feet,seat,skull.z})
                std::cout<<" "<<std::lround(1000.*v);
            for(int i:{0,1}){auto& a=f.arms[i];auto& e=a.hand;std::cout<<' '<<std::lround(-100*e.down.z)<<' '<<std::lround(angle(a.chain.b-a.chain.m,e.frameF)/deg)<<' '<<std::lround(e.wrist.z*1000);}
            std::cout<<'\n';
        }
    }
}
