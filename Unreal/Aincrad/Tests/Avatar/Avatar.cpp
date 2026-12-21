#include "Play/Avatar.h"
#include <iostream>
using namespace ain;
using namespace ain::play;
#include "Load.h"
int main(){if(!setup() || avatar::load(nullptr,0) || avatar::source().points.size()!=9642)return 4;
    for(int m=1;m<=11;m++){
        double high=0,low=10.,jump=0,previous=0;size_t count=0;
        for(int side:{left,right})for(auto tool:{Tool::Sword,Tool::Spell,Tool::Palm})for(int i=0;i<=60;i++){
            Model g;double t=i/60.;
            avatar::draw(g,{.1,.5,.3},.37,m,t,2.4,tool,side,19.374+t,t,2*t);
            auto& mesh=g.w.parts.back().tris;count=std::max(count,mesh.size());
            double z=9;
            for(auto& f:mesh)for(auto v:{f.a,f.b,f.c}){
                if(!std::isfinite(dot(v,v))||v.z<.299999)return 2;
                z=std::min(z,v.z-.3);high=std::max(high,v.z-.3);
            }
            if(i)jump=std::max(jump,std::abs(previous-mesh[0].a.z));
            previous=mesh[0].a.z;low=std::min(low,z);
        }
        std::cout<<m<<" tris "<<count<<" max z "<<high<<" min z "<<low<<" step "<<jump<<"\n";
        if(count>16000)return 3;
    }
}
