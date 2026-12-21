#include "../Source/Aincrad/Play/Hands.h"
#include <fstream>
#include <iostream>
#include <stdexcept>
using namespace ain;
using namespace ain::hands;
void require(bool ok,const char* s){if(!ok)throw std::runtime_error(s);}
int main(int argc,char** argv){
    require(argc==2,"supply evaluation.bin produced by Training/gesture.py");
    std::ifstream f(argv[1],std::ios::binary);
    std::array<float,68> row{};
    int rows=0;
    double worst=0;
    Landmarks palm{};
    while(f.read((char*)row.data(),sizeof(row))){
        Landmarks points;
        for(int i=0;i<21;i++)points[i]={row[i*3],row[i*3+1],row[i*3+2]};
        Reading a=classify(points);
        require(a.valid,"invalid evaluation sample");
        if(a.shape==Shape::Palm && a.gap>.05)palm=points;
        for(int j=0;j<5;j++)worst=std::max(worst,double(std::abs(a.probabilities[j]-row[63+j])));
        for(auto& p:points)p=V{-p.y,p.z,p.x}*1.14+V{.1,-4281,1.2};
        Reading b=classify(points);
        require(b.shape==a.shape,"pose not invariant to mirroring/rotation/scale");
        ++rows;
    }
    require(rows==557 && worst<.0001,"incorrect exported parameters");
    Tracker hand;
    auto sample=[&](Landmarks p,double t,bool valid=true,bool busy=false){
        return hand.sample(p,t,valid,busy,{1,0,0},{0,0,1});
    };
    for(int i=0;i<10;i++)require(sample(palm,i*.01)==Action::None,"false positive");
    require(hand.armed && hand.stable==Shape::Palm,"open before pinch");
    Landmarks grip=palm;grip[4]=grip[8]+V{.011,0,0};
    int presses=0,releases=0;
    for(int i=10;i<30;i++)presses+=sample(grip,i*.01)==Action::Press;
    require(presses==1 && hand.pinched,"pinch edges");
    require(sample(grip,.30,false)==Action::Cancel,"lost anchor");
    for(int i=31;i<46;i++)require(sample(grip,i*.01)==Action::None,"stale pinch");
    for(int i=46;i<56;i++)sample(palm,i*.01);
    for(int i=56;i<67;i++)sample(grip,i*.01);
    for(int i=67;i<79;i++)releases+=sample(palm,i*.01)==Action::Release;
    require(releases==1,"repeated release");
    for(bool busy:{false,true}){
        hand.reset();
        int calls=0;
        for(int i=0;i<=38;i++){
            auto down=palm;
            for(auto& v:down)v.z-=.007*std::max(i-11,0);
            calls+=sample(down,i*.01,true,busy)==Action::MenuDown;
        }
        require(calls==(busy?0:1),"swipe arbitration");
    }
    require(!classify(Landmarks{}).valid,"invalid hand accepted");
    std::cout<<"Parity "<<rows<<" samples | max probability difference "<<worst
        <<" | mirror, scale, dropout, rearm, neutral, swipe, occupied OK\n";
}
