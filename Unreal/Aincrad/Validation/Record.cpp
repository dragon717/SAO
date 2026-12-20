#include "Routes.h"
#include <iostream>
int main(int argc,char** argv) {
    try{
        if(argc<3) return 2;
        ain::World w;
        ain::build(w);
        size_t count=0;
        for(auto& item:w.parts) count+=item.tris.size();
        std::cout<<w.parts.size()<<" objects; "<<count<<" triangles; "<<w.faces.size()<<" static collision faces\n";
        tour::Record shot(w,std::atoi(argv[2]));
        shot.record(argc>3?argv[3]:"south");
        shot.save(argv[1]);
        std::cout<<"Captured "<<shot.frames.size()<<" frames @ "<<shot.fps<<"Hz\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
}
