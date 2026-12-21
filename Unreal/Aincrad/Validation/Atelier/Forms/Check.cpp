#include "Studio.h"
#include <filesystem>
int main()try{
    namespace fs=std::filesystem;
    size_t count=0;
    for(auto& e:fs::directory_iterator("../glb")){
        if(e.path().extension()!=".glb")continue;
        auto asset=e.path().stem().string();
        auto g=open_asset(asset);
        if(g.points.empty()||g.indices.empty())return 1;
        count++;
    }
    return count==9?0:5;
}catch(std::exception&e){std::cerr<<e.what()<<"\n";return 4;}
