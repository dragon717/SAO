#include "GroundPull.h"
#include <fstream>
#include <random>
#include <iostream>
#include <stdexcept>
using namespace ain;
using namespace ain::hands;
namespace {
struct Counts { int trials=0,consumed=0,aimed=0,locked=0,moved=0; };
Landmarks alignHand(Landmarks p,bool down,double scale){
    const V wrist=p[0],f=unit(p[8]-p[5]);
    const V r=unit(cross(f,std::abs(f.z)<.9?V{0,0,1}:V{1,0,0}));
    const V up=cross(r,f);
    for(V& v:p){
        const V a=(v-wrist)*scale;
        v=down?V{dot(a,r),.8*dot(a,f)+.6*dot(a,up),-.6*dot(a,f)+.8*dot(a,up)}:a;
    }
    return p;
}
Landmarks reference(bool open){
        Landmarks p{{{}, {-.032,.024,0},{-.044,.049,-.014},{-.039,.074,-.03},{-.020,.096,-.039},
            {-.023,.081,0},{-.023,.116,0},{-.023,.140,0},{-.023,.158,0},
            {0,.09,0},{0,.119,-.021},{0,.109,-.043},{-.010,.094,-.043},
            {.022,.08,0},{.022,.112,-.01},{.022,.125,-.028},{.022,.128,-.047},
            {.04,.07,0},{.04,.093,-.014},{.04,.105,-.03},{.04,.108,-.045}}};
    if(open){
        p[4]={-.060,.091,-.026};
        p[10]={0,.128,0};p[11]={0,.15,0};p[12]={0,.17,0};
    }
    return p;
}
void exercise(Counts& count,const Landmarks& p,double noise=0,unsigned seed=0){
    std::mt19937 rng(seed);
    std::uniform_real_distribution<double> shift(-noise,noise);
    GroundPull pull;
    double t=0;
    auto frame=[&](Landmarks hand,double pullBack){
        for(auto& v:hand)v=v+V{shift(rng),.52-pullBack+shift(rng),1.25+shift(rng)};
        t+=1./60;
        return pull.sample(hand,t,1,{0,0,1.65},{},true,true,
            [](V origin,V ray,V& point){point=origin-ray*(origin.z/ray.z);return ray.z<0;},
            [](V){return true;});
    };
    for(int i=0;i<10;++i)frame(reference(true),0);
    bool consumed=false,aimed=false,locked=false,moved=false;
    for(int i=0;i<60;++i){
        consumed|=frame(p,std::clamp((i-23)*.005,0.,.15));
        aimed|=pull.aiming; locked|=pull.locked; moved|=pull.speed>0;
    }
    ++count.trials;count.consumed+=consumed;count.aimed+=aimed;count.locked+=locked;count.moved+=moved;
}
}
int main(int argc,char** argv){
    if(argc!=2)throw std::runtime_error("expected evaluation.bin");
    std::ifstream file(argv[1],std::ios::binary);
    Counts control;
    exercise(control,alignHand(reference(false),true,1));
    if(!control.moved)throw std::runtime_error("positive control failed");
    // Vary loop aperture, spare finger flexion, size, handedness and
    // independent per-coordinate tracking jitter at every frame.
    for(double jitter:{.001,.002}){
        Counts positive;
        for(double scale:{.80,1.,1.20})for(int mirror:{-1,1})
        for(double curl:{0.,.012,.020})for(double gap:{-.003,0.,.004})
        for(unsigned seed=1;seed<=10;++seed){
            auto hand=reference(false);
            hand[4].x-=gap;
            for(int i:{14,15,16,18,19,20}){
                hand[i].y-=curl*((i-1)%4)/3.;
                hand[i].z-=curl*.35;
            }
            for(auto& v:hand)v.x*=mirror;
            exercise(positive,alignHand(hand,true,scale),jitter,seed);
        }
        std::cout<<"jitter "<<jitter<<" moved "<<positive.moved<<"/"<<positive.trials<<"\n";
        if(jitter==.001 && positive.moved!=positive.trials)throw std::runtime_error("positive regression");
    }
    std::array<float,68> row{};
    Counts tests[4][5]{};
    int rows=0;
    while(file.read(reinterpret_cast<char*>(row.data()),sizeof(row))){
        Landmarks p;
        for(int i=0;i<21;++i)p[i]={row[i*3],row[i*3+1],row[i*3+2]};
        // Exported probabilities are predictions, not ground truth.
        int label=int(std::max_element(row.begin()+63,row.end())-(row.begin()+63));
        exercise(tests[0][label],alignHand(p,false,1));
        exercise(tests[1][label],alignHand(p,true,1));
        exercise(tests[2][label],alignHand(p,true,.85));
        exercise(tests[3][label],alignHand(p,true,1.15));
        ++rows;
    }
    if(rows!=557 || file.gcount())throw std::runtime_error("wrong dataset");
    int errors=0;
    std::cout<<"variant class trials consumed aimed locked moved\n";
    for(int i=0;i<4;++i)for(int j=0;j<5;++j){
        const auto& c=tests[i][j];errors+=c.consumed+c.aimed+c.locked+c.moved;
        std::cout<<i<<" "<<j<<" "<<c.trials<<" "<<c.consumed<<" "<<c.aimed<<" "<<c.locked<<" "<<c.moved<<"\n";
    }
    return errors?1:0;
}
