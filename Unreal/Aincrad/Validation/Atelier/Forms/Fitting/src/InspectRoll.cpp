#include "People/Motion.h"
#include <fstream>
#include <iostream>
using namespace ain::people;
int main(){
    MotionLibrary src;
    std::ifstream file("../clips/Roll.bin",std::ios::binary);
    std::vector<char> data((std::istreambuf_iterator<char>(file)),{});
    if(!src.load(data.data(),data.size()))return 2;
    for(int k=0;k<=25;k++){
        double q=k/25.;auto p=src.roll(q,{},0.,1.,false);
        auto py=[&](ain::V v){return atan2(v.y,v.z)*180/ain::pi;};
        std::cout<<int(q*100)<<" hip "<<int(p.hip.z*1000)<<" angles "<<int(py(p.pelvis.z))<<"/"<<int(py(p.chest.z))<<"/"<<int(py(p.skull.z))<<" z ";
        for(auto& x:{p.crown,p.head,p.neck,p.shoulder[1],p.elbow[1],p.wrist[1],p.knee[1],p.ankle[1],p.toe[1],p.ankle[0]})std::cout<<int(x.z*1000)<<" ";
        std::cout<<"\n";
    }
}
