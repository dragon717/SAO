// Offline elevation sample from the game generator. The live map projects
// the player, items, routes and people in metres on top of this layer.
#include "Spatial/Geography.h"
#include <cstdint>
#include <cstdio>
#include <vector>
int main(int argc,char** argv){
    if(argc!=2)return 2;
    constexpr int size=640;
    std::vector<uint8_t> result(size*size);
    for(int v=0;v<size;v++)for(int u=0;u<size;u++){
        const double x=((u+.5)/size-.5)*10000.,y=(.5-(v+.5)/size)*10000.;
        if(std::hypot(x,y)>5000.)continue;
        auto wet=ain::land::lakeShape(x,y)<1.;
        auto z=ain::land::field(x,y);
        result[v*size+u]=wet?255:uint8_t(std::clamp(int(1.+z*3.),1,254));
    }
    auto* file=std::fopen(argv[1],"wb");if(!file)return 1;
    auto n=std::fwrite(result.data(),1,result.size(),file);
    return std::fclose(file)!=0 || n!=result.size();
}
