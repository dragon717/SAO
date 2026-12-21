#include "Play/LegacySpell.h"
#include <iostream>
#include <cassert>
using namespace ain;
using namespace ain::play;
size_t verify(Model &g){
 size_t n=0;
 for(const auto& part:g.w.parts)for(const auto& t:part.tris){
  assert(std::isfinite(t.tone)&&t.tone>0&&t.tone<dye::Condensation+1);
  auto color=pigment(int(t.tone));
  assert(std::isfinite(color.r+color.g+color.b+color.metal+color.glow));
  for(auto p:{t.a,t.b,t.c})assert(std::isfinite(length(p))&&length(p)<200.);
  n++;
 }
 return n;
}
int main(){
 Session s;
 Attack held;held.origin={1,2,3};held.charge=1.12;
 auto lens=legacySpell::waterHeld(held);
 assert(length(lens.center-held.origin)<1e-8&&std::abs(lens.radius-.137)<1e-8);
 Bolt shot{Element::Water,{0,0,0},{0,8,0},1,.75,1,.25,9};
 auto water=legacySpell::waterShot(shot);
 assert(length(water.center-V{0,4,1.175})<1e-8&&std::abs(water.radius-.209)<1e-8);
 shot.age=.24;assert(legacySpell::waterShot(shot).radius==0);
 held.target={3,4,0};held.charge=0;
 auto horizon=legacySpell::horizon(held);
 assert(length(horizon.center-V{3,4,6.3})<1e-8&&horizon.radius==0);
 for(int i=0;i<10;i++){
  auto &a=s.attack;
  a={};a.index=i;a.tool=Tool::Spell;a.casting=true;a.origin={.18,.46,1.44};a.target=a.current={2,11,0};a.direction=Y;
  if(i==8){a.drawing=true;a.firstRay=unit(Y-X);a.current=unit(Y+X);}
  size_t most=0;
  for(double t:{.01,.16,.32,.61,1.04,1.24,1.48,1.64,2.55}){
   a.charge=s.elapsed=t;Model g;legacySpell::cast(g,s);most=std::max(most,verify(g));
  }
  assert(most>0);
  std::cout<<"cast "<<i<<" max tris "<<most<<"\n";
 }
 for(auto e:{Element::Fire,Element::Gust,Element::Water,Element::Meteor}){
  Bolt b{e,{0,1,2},{4,12,0},1,.54,.85,.1,1};
  Model g;legacySpell::flight(g,b,1);
#if defined(AINCRAD_WATER_REFRACTION) && AINCRAD_WATER_REFRACTION
  assert((verify(g)>0)==(e!=Element::Water));
#else
  assert(verify(g)>0);
#endif
  b.age=0;Model hidden;legacySpell::flight(hidden,b,1);assert(verify(hidden)==0);
 }
 for(auto pair:{std::pair{Element::Frost,Sound::Ice},std::pair{Element::Fire,Sound::Ignition},std::pair{Element::Gust,Sound::Wind},std::pair{Element::Bloom,Sound::Flower},std::pair{Element::Water,Sound::Splash},std::pair{Element::Meteor,Sound::Rumble},std::pair{Element::Cleave,Sound::Arc},std::pair{Element::Vortex,Sound::Wind},std::pair{Element::Tornado,Sound::Wind}}){
  Event ev{pair.second,{0,10,0},X,0,1,pair.first==Element::Cleave?8:0,pair.first,13};
  for(double t:{.06,.2,.9,1.5,3.2,5.,9.9,10.}){
   Model g;assert(legacySpell::impact(g,ev,t));auto n=verify(g);if(t<.1)assert(n>0);if(t>=10)assert(n==0);
  }
 }
 for(auto ev:{Event{Sound::Rumble,{},{},0,1,4,Element::Meteor},Event{Sound::Rumble,{},{},0,1,104,Element::Meteor},Event{Sound::Wind,{},{},0,1,102,Element::Gust},Event{Sound::Arc,{},{},0,1,0,Element::Cleave},Event{Sound::Splash,{},{},0,1,106,Element::Water},Event{Sound::Ignition,{},{},0,1,105,Element::Fire}}){
  Model sword;assert(!legacySpell::impact(sword,ev,.01));assert(verify(sword)==0);
 }
 legacySpell::Brush brush;
 for(int i=0;i<32;i++){
    Event ice{Sound::Ice,{.75*i,6,0},Z,0,.64,1,Element::Frost};
    brush.touch(ice,.15);
    brush.touch(ice,1.23);
 }
 assert(brush.count==12&&brush.buds[0].born==1.23&&brush.buds[0].last==.15);
 Model patches;brush.draw(patches,s.sim);assert(verify(patches)>0);
 Model g;Event hit{Sound::Hit};assert(!legacySpell::impact(g,hit,.01));std::cout<<"ok\n";
}
