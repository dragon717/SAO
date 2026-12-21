#pragma once
#include "People/Resident.h"
namespace ain::atelier {
inline void mane(people::Mesh& out,const people::BodyPose& p,int sex,double now,double sway,double lift,bool fine){
 using namespace people;
 const double mm=p.scale*.001;
 auto local=[&](V v){return p.skull.local(v-p.eyes)/mm;};
    auto patch=[&](Mesh& m,uint32_t rgb,int nu,int nv,auto surface,bool wrap=true){
        uint32_t first=uint32_t(m.vertices.size()),stride=nu+1;
        for(int j=0;j<=nv;j++)for(int i=0;i<=nu;i++){
            double u=double(i)/nu,v=double(j)/nv;
            V point=surface(u,v);
            uint32_t k=m.add({p.eyes+p.skull.world(point)*mm,{},u,v,rgb});
            if(i&&j)m.quad(k-stride-1,k-stride,k,k-1);
        }
        for(int j=0;j<=nv;j++)for(int i=0;i<=nu;i++){
            auto k=first+j*stride+i;
            auto at=[&](int offset){return m.vertices[k+offset].position;};
            auto a=at(i<nu?1:wrap?1-nu:0)-at(i?-1:wrap?nu-1:0);
            auto b=at(j<nv?int(stride):0)-at(j?-int(stride):0);
            m.vertices[k].normal=unit(cross(a,b));
        }
    };
 const bool f=sex==1;
 auto dome=[](double a,double t){return V{78*sin(a)*sin(t),-87+108*cos(a)*sin(t),-2+111*cos(t)};};
 patch(out,0xadadad,fine?64:32,fine?22:12,[&](double u,double v){
 double a=u*2*pi;V c=dome(a,.005+v*(1.08+1.33*smooth((.93-cos(a))/1.66))); return c+(V{0,-87,-20}-c)*(.27*smooth((v-.78)/.22));});
 struct Key{V c;double w;};
 auto lock=[&](std::initializer_list<Key> keys,V n,double depth=0.39,int tone=182){
 const int spans=int(keys.size())-1;
 auto curve=[&](double t){
 double h=std::clamp(t,0.,1.)*spans; int i=std::min(spans-1,int(h)); h-=i;
 auto at=[&](int j){return keys.begin()[std::clamp(i+j,0,spans)];};
 auto a=at(-1),b=at(0),c=at(1),d=at(2);
 double r=1-h;
 return Key{b.c*(r*r*(1+2*h))+c.c*(h*h*(1+2*r))+(c.c-a.c)*(.5*r*r*h)+(b.c-d.c)*(.5*h*h*r),std::max(.09,b.w*r*r*(1+2*h)+c.w*h*h*(1+2*r)+.5*h*r*((c.w-a.w)*r+(b.w-d.w)*h))};};
 patch(out,tone*0x010101,fine?(spans<4?16:24):8,spans*(fine?5:3),[&](double u,double t){
 Key k=curve(t);V tangent=unit(curve(t+.001).c-curve(t-.001).c);
 V radial=unit(V{k.c.x,(k.c.y+87)*.77,k.c.z*.77}); double weight=smooth((k.c.z-22)/56); V side=unit(cross(tangent,n*(1-weight)+radial*weight)),normal=cross(side,tangent);
 double x=cos(2*pi*u),y=-sin(2*pi*u);
 double profile=y*(1-.36*x*x+.14*x);
 if(y>0)profile-=.31*y*exp(-62*(x+.49)*(x+.49))+.12*y*exp(-92*(x-.68)*(x-.68));
 // Short tips follow the same signed lag as the tail. Roots stay seated.
 const double freeTip=smooth((t-.48)/.52)*(1-smooth((k.c.z-5)/70));
 V lag{4*sway,-3*lift,2*lift};
 return k.c+(side*x+normal*(profile*depth))*k.w+lag*(f?0.:freeTip);});
 };
 // Crown fans, with a swept spiral at the common root.
 for(int i=0;i<23;i++){
 double a=(i-11)*2*pi/23,randA=sin(3.7*i),randB=cos(2.24*i);
 double end=1.05+1.47*smooth((.9-cos(a))/1.67);
 auto q=[&](double t,double offset,double push){
 V v=dome(a+offset,t);
 return v+V{sin(a)*sin(t),cos(a)*sin(t),cos(t)}*push;};
 V axis{sin(a),cos(a),.04};
 V tip=q(end+.16*randB,-.04+.14*randA,f?5:1); if(f&&fabs(a)>1.4)tip=V{tip.x*.88,tip.y-25,tip.z+28};
 if(!f&&fabs(a)>1.15)tip=tip+V{sin(a)*(6+randB*8),-13+8*randA,-1+14*randB};
 lock({{{-9,-104,104},5},{q(.41,.35,-1),11+randA*4},{q(.8,.16,3),18+randB*4},{q(end*.76,.1*randA,f?8:4),16+6*randA},{tip,.12}},axis,.35,179+i%4*2);
 if(!f&&fabs(a)>1.05){
 V e=q(end*(.75+.12*randA),-.19+.19*randB,12+8*randB);
 lock({{q(.29,.43,-2),5},{q(.89,.17,4),17+randA*7},{q(end*(.59+.085*randA),.09*randB,9),11+randB*5},{e+V{7*randA,-16,-8},.1}},axis,.42,186);}
 }
 if(!f)for(double s:{-1.,1.}){
 lock({{{-7,-107,107},3},{{32*s,-98,104},13},{{65*s,-97,78},16},{{82*s,-100,56},9},{{98*s,-116,50+6*s},0}},{s,0,.3},.34,187);
 lock({{{23*s,-97,98},3},{{61*s,-77,77},12},{{81*s,-67,49},8},{{95*s,-79,32},0}},{s,.4,.3},.4,180);
 lock({{{51*s,-141,61},4},{{68*s,-157,24},18},{{66*s,-164,-9},15},{{74*s,-172,-41},0}},{s,-1,0},.45,183);
 lock({{{31*s,-176,35},4},{{39*s,-192,4},16},{{28*s,-192,-39},12},{{10*s,-171,-69},0}},{0,-1,0},.47,185);
 }
 if(f){
 lock({{{-15,-84,105},5},{{-1,-36,100},15},{{20,-4,78},12},{{18,15,48},7},{{12,22,22},0}},{0,1,.3},.32,190);
 lock({{{-17,-67,101},4},{{-46,-29,85},16},{{-57,-9,60},10},{{-54,6,32},0}},{-.5,1,0},.44,185);
 }else{
 lock({{{-9,-106,106},3},{{-16,-56,104},13},{{-14,-2,86},12},{{-8,23,54},9},{{1,30,15},0}},{0,1,.3},.35,189);
 lock({{{-12,-58,99},4},{{-35,-3,79},9},{{-37,14,49},6},{{-45,12,32},0}},{0,1,.3},.38,183);
 }
 V front{0,1,.12};
 if(f){
 lock({{{-19,-59,100},6},{{1,-19,91},20},{{15,11,63},20},{{23,19,37},13},{{37,11,7},0}},front);
 lock({{{-11,-55,101},6},{{-4,0,79},11},{{1,20,47},10},{{14,18,14},0}},front,.42,187);
 lock({{{-17,-35,94},4},{{-11,12,61},5},{{-7,19,27},0}},front);
 lock({{{-16,-55,99},5},{{-35,-15,84},15},{{-44,7,53},16},{{-47,7,16},0}},front);
 lock({{{-18,-52,99},4},{{-28,5,66},10},{{-32,16,30},0}},front);
 }else{
 lock({{{-25,-69,102},6},{{-22,-12,90},22},{{-15,17,59},19},{{-4,26,26},11},{{12,20,-15},0}},front,.46,186);
 lock({{{-27,-44,99},4},{{-22,16,64},10},{{-18,26,36},7},{{-14,20,8},0}},front);
 lock({{{-10,-48,103},6},{{5,0,81},17},{{4,20,48},13},{{9,19,-4},0}},front);
 lock({{{7,-62,105},3},{{39,-13,82},17},{{47,6,47},14},{{51,6,19},7},{{53,1,-4},0}},front);
 lock({{{4,-23,92},4},{{14,19,51},7},{{15,22,23},0}},front,.45,188);
 lock({{{-21,-60,103},8},{{-41,-8,79},19},{{-48,8,42},13},{{-51,8,6},0}},front);
 lock({{{-32,-16,87},4},{{-43,12,51},7},{{-42,13,24},0}},front);
 }
 for(double s:{-1.,1.}){
 V side{.76*s,.72,.23};
 lock({{{s*20,-64,99},6},{{s*48,-23,78},21},{{s*58,-5,42},17},{{s*56,0,10},10},{{s*(f?39:49),2,f?-26.:-16.},0}},side);
 lock({{{s*32,-56,96},5},{{s*62,-24,68},15},{{s*67,-11,29},11},{{s*61,-5,-7},0}},side,.38,188);
 if(!f){
 lock({{{s*43,-69,86},9},{{s*69,-40,53},22},{{s*74,-30,9},17},{{s*67,-23,-41+s*7},0}},side);
 lock({{{s*50,-70,82},6},{{s*77,-52,40},16},{{s*82,-49,7},12},{{s*83,-69,-22},0}},side);
 lock({{{s*58,-40,71},4},{{s*76,-25,28},11},{{s*80,-28,-4},0}},side);
 continue;}
 lock({{{s*31,-77,90},5},{{s*69,-78,63},15},{{s*74,-132,40},12},{{s*37,-185,23},5},{{s*7,-196,13},0}},{s,-.6,.4},.36,185);
 V end=local(p.neck+p.chest.world({s*99+sway*33,115+lift*12,-123+15*s})*mm);
 lock({{{s*33,-78,94},7},{{s*66,-39,63},19},{{s*74,-26,7},15},{{s*74,-25,-69},13},{end*.68+V{s*24,-4,4},14},{end,0}},side,.49);
 lock({{{s*61,-42,62},4},{{s*68,-14,15},8},{{s*69,-15,-58},7},{end*.77+V{7*s,7,0},6},{end+V{-9*s,5,-21},0}},side);
 for(int j=0;j<10;j++){
 double a=1.29+j*.184;
 auto weave=[&](double t,double h,double radius){
 double b=a+t*.184;
 return V{s*(80+radius)*sin(b),-87+(110+radius)*cos(b),29-21*(b-1.29)/1.84+h};};
 lock({{weave(-.7,11,-5),3},{weave(.06,6,3),7},{weave(.79,-2,5),6},{weave(1.46,-8,-4),1}},V{s*sin(a),cos(a),0},.68,187);
 lock({{weave(-.7,-12,-5),3},{weave(.05,-7,3),7},{weave(.67,-2,3),6},{weave(1.46,6,-5),1}},V{s*sin(a),cos(a),0},.65,180);}
 }
 if(!f)return;
 for(int i=-7;i<=7;i++){
 double k=i/7.,r=sin(i*1.31+.4),b=cos(i*.92),d=sqrt(1-k*k);
 auto body=[&](V v){return local(p.waist+p.chest.world(v)*mm);};
 V end=body({132*k+15*r+14*sin(k*4)+125*sway+lift*22*sin(now*4+i),-151-57*d+19*b-135*lift,26+83*k*k+40*r+13*sin(i*4.5)+64*lift});
 V mid=local(p.neck+p.chest.world({k*106+13*b+sway*29,-147-43*d-39*lift,-85})*mm);
 V low=mid*.42+end*.58+V{11*r+16,-11*r,0};
 V root{k*73,-100-88*d,18};
 V top{k*83,-120-80*d,-51};
 V axis{k*.6,-1,.05};
 lock({{root,12},{top,23+4*b},{mid,22+6*r},{low,18+6*b},{end,0}},axis,.56,179+i%4);
 lock({{top,4},{mid+V{10,-10,0},8+4*b},{low+V{12,-10,0},7},{end+V{17*b,-14,24*r},0}},axis,.38,187);
 }
 lock({{{0,-185,19},6},{{0,-210,1},16},{{-5,-218,-39},19},{{4,-242,-89},12},{{-7,-256,-154},0}},{0,-1,0},.52);
}
}
