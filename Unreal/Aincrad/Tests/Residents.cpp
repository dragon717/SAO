#include "People/Resident.h"
#include <cassert>
#include <fstream>
#include <iostream>
using namespace ain;
using namespace ain::people;
int main(){
    Cast cast;
    auto read=[&](const char* name,auto& asset){
        std::ifstream file(std::string("Art/People/")+name+".bin",std::ios::binary);
        std::vector<char> data((std::istreambuf_iterator<char>(file)),{});
        return file && asset.load(data.data(),data.size());
    };
    assert(cast.load(read));
    unsigned frames=0;Person person;
    for(int detail:{0,1})for(int variant:{0,1,2}){
        size_t high=0;
        for(int i=0;i<int(Motion::Count);++i){
            bool sword=variant==0 && (i==2||i==7||i==9);
            for(int k=0;k<13;k++){
                cast.evaluate(person,Motion(i),k/12.,{},0.,variant,k*1.187,detail,sword?Tool::Sword:Tool::Palm);
                assert(valid(person.pose.skull)&&valid(person.pose.chest)&&valid(person.pose.pelvis));
                size_t triangles=0;
                for(auto& part:person.parts){
                    assert(!part.vertices.empty() && !part.indices.empty() && part.indices.size()%3==0);
                    for(auto id:part.indices)assert(id<part.vertices.size());
                    for(auto& v:part.vertices){
                        assert(length(v.position)<4. && std::abs(length(v.normal)-1.)<.025);
                        assert(std::isfinite(v.u+v.v+v.rough+v.metal));
                    }
                    triangles+=part.indices.size()/3;
                }
                high=std::max(high,triangles);
                if(sword)assert(person.prop.held() && length(person.prop.center-person.pose.wrist[1])<.158);
                ++frames;
            }
        }
        std::cout<<"variant="<<variant<<" high="<<detail<<" max_tris="<<high<<"\n";
    }
    std::cout<<frames<<" verified complete human poses\n";
}
