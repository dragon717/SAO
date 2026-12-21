#include "DressPose.h"
#include <chrono>
#include <fstream>
using namespace rehearsal;
int main(int argc,char**argv)try{
    Shelf source;ok(source.load("../clips/Source.acm"),"motion input");
    BodyAsset male("Kirito"),female("Asuna");
    std::cout<<"id,actor,layer,pins,stitch,omega_s,omega_e,omega_k,lift_mm,mean_step_us,max_strain,hem_offset_mm,seam_mm,pin_mm,proxy_mm,floor_mm,applied,attempts,saved\n";
    for(int k=1;k<argc;k++)for(const auto* m:{&male,&female})for(int gear=0;gear<3;gear++){
        int id=std::atoi(argv[k]);auto& r=m->rest;Harness h{Layer(gear)};
        suit::Cloth cloth;ok(cloth.cut(suit::Tailoring::fitted(r.female)),"bad pattern");
        int n=score.at(id-1).frames;
        double us=0.,warp=0,hem=0,seam=0,pin=0,depth=0,floor=10,elev=0,el=0,knee=0,lift=0;
        for(int j=0;j<n;j++){
            Scene s=animate(*m,source,id,double(j)/(n-1));auto a=loadLimits(s,r,h);
            auto p=garmentPose(s.rig,r);auto cage=suit::Support::forPose(p,r.female,h);
            auto start=std::chrono::steady_clock::now();
            cloth.advance(cage,1./60.);
            us+=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()*1.e6;
            cloth.measure(cage);
            warp=std::max(warp,cloth.peakStretch);hem=std::max(hem,cloth.hemOffset);
            seam=std::max(seam,cloth.seamGap);pin=std::max(pin,cloth.anchorError);
            depth=std::max(depth,cloth.bodyDepth);floor=std::min(floor,cloth.lowest);
            for(int o:{0,1}){
                auto& f=s.rig;
                elev=std::max(elev,elevation(f,o));el=std::max(el,f.arms[o].chain.flexion());
                knee=std::max(knee,f.legs[o].chain.flexion());
            }
            lift=std::max(lift,a.lift);
        }
        std::cout<<id<<','<<(r.female?'A':'K')<<','<<gear<<','<<cloth.pattern.anchors<<','<<cloth.pattern.seams<<std::setprecision(5);
        for(double v:{elev/deg,el/deg,knee/deg,lift*1000,us/n,warp,hem*1000,seam*1000,pin*1000,depth*1000,floor*1000})std::cout<<','<<v;
        std::cout<<','<<cloth.optimizer.accepted<<','<<cloth.optimizer.trials<<','<<cloth.optimizer.energySaved<<std::endl;
    }
}catch(std::exception&e){std::cerr<<"Cloth error "<<e.what()<<"\n";return 2;}
