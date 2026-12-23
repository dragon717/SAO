#include "Bind.h"
int main(int argc,char** argv){
    using namespace study;
    ensure(argc==2,"pass sources directory");
    for(int k=0;k<8;k++){
        Paired a;a.blendSources(argv[1],k);a.refine();
        auto pairs=binding::pairs(a);

        auto old=a.body.skeleton;
        bindNeutral(a);
        auto& b=a.body;
        double error=0,span=0;
        for(size_t i=1;i<old.size();i++){
            int p=old[i].parent;
            error=std::max(error,std::abs(length(old[i].position-old[p].position)-length(b.skeleton[i].position-b.skeleton[p].position)));
        }
        ensure(error<1e-10,"bone lengths");
        double low=0,high=0,sumError=0,bindError=0,flat=0;
        for(auto& v:b.points){
            low=std::min(low,v.position.x);high=std::max(high,v.position.x);
        }
        span=high-low;
        for(auto* part:{&a.head,&b}){
            for(auto& v:part->points){
                ensure(v.weights.size()>=1&&v.weights.size()<=4,"influence count");
                double sum=0;
                for(auto w:v.weights){
                    ensure(w.weight>=0&&std::isfinite(w.weight),"negative weight");
                    sum+=w.weight;
                    auto& n=part->skeleton.at(w.joint);
                    auto local=binding::inverseBind(n).apply(v.position);
                    auto restored=binding::orientation(n).apply(local)+n.position;
                    auto e=length(restored-v.position);
                    ensure(e<1.e-10,"inverse bind");
                    bindError=std::max(bindError,e);
                }
                sumError=std::max(sumError,std::abs(1.-sum));
            }
        }
        ensure(sumError<=.00001,"normalization");
        for(auto [i,j]:pairs){
            auto& x=b.points[i];auto& y=a.head.points[j];
            ensure(length(x.position-y.position)==0&&length(x.normal-y.normal)==0&&length(x.normal)>.999,"seam");
            ensure(x.weights.size()==y.weights.size(),"seam weight count");
            for(size_t t=0;t<x.weights.size();++t){
                auto& m=b.skeleton[x.weights[t].joint];auto& n=a.head.skeleton[y.weights[t].joint];
                ensure(m.name==n.name&&m.orientation==n.orientation&&length(m.position-n.position)==0,"shared bind");
                ensure(x.weights[t].weight==y.weights[t].weight,"shared weight");
            }
        }
        for(string side:{"_r","_l"}){
            auto at=[&](string n){return b.pivot(n+side);};
            auto shoulder=at("upperarm");
            ensure(shoulder.x*at("foot").x>0&&shoulder.x*at("ball").x>0,"foot crossover");
            for(string n:{"lowerarm","hand","middle_01"}){
                V d=at(n)-shoulder;
                flat=std::max(flat,std::hypot(d.y,d.z));
                ensure(d.x*shoulder.x>0,"arm direction");
            }
            auto across=at("index_01")-at("pinky_01");
            ensure(across.y>0&&std::abs(across.z)<1e-9,"palm plane");
            double last=1;
            for(string f:{"index","middle","ring","pinky"}){
                double y=at(f+"_03").y;
                ensure(last-y>.012,"finger separation");
                last=y;
            }
        }
        ensure(flat<1.e-9,"arm axis");
        std::cout<<neutral::cast[k].code<<" seam="<<pairs.size()<<" span_m="<<span
                 <<" bone_error_m="<<error<<" arm_error_m="<<flat
                 <<" weight_error="<<sumError<<" inverse_error_m="<<bindError<<"\n";
    }
}
