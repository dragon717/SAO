#include "Solved.h"
using namespace rehearsal;
int main()try{
    for(auto name:{"Kirito","Asuna"}){
        BodyAsset body(name);Playback bank(body.rest);
        for(int n=0;n<score[22].frames;n++){
            auto s=bank.read(23,double(n)/(score[22].frames-1));const auto& t=s.props[0].t;
            auto pos=t.at(0,0,-.577);auto& a=s.rig.arms[1];V gap=a.chain.a-(V{.327,.296,.0065}+t.z*.577-a.hand.grasp+a.hand.wrist);
            if(n>=75&&n<=120)std::cout<<name<<" "<<n<<" "<<pos.x<<" "<<pos.y<<" "<<pos.z<<" "<<a.chain.flexion()/deg<<" "<<length(gap)<<" "<<body.rest.side[1].reach()<<'\n';
        }
    }
}catch(std::exception&e){std::cerr<<e.what()<<"\n";return 1;}
