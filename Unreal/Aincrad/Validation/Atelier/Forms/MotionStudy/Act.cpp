#include "Studio.h"
#include "Atelier/Fencing.h"
using namespace ain::play;
using namespace ain::people;
MotionLibrary clips;
Cast cast;
constexpr double P=3.14159265358979;
V blend(V a,V b,double t){return a*(1-t)+b*t;}
Basis alignBone(V a,V b){
 a=unit(a);b=unit(b);V n=cross(a,b);double c=dot(a,b);
 if(c<-.9999){V r=unit(cross(a,std::abs(a.x)<.9?X:Y));auto rot=[&](V x){return r*(2*dot(x,r))-x;};return {rot(X),rot(Y),rot(Z)};}
 auto f=[&](V x){return x+cross(n,x)+cross(n,cross(n,x))/(1+c);};return {f(X),f(Y),f(Z)};
}
struct Joint{
 V a,b,d,e;Basis rot;
 Joint()=default;
 Joint(V x,V y,V p,V q):a(x),b(p),d((y-x)/dot(y-x,y-x)),e(q-p),rot(alignBone(y-x,q-p)){}
 V map(V x)const{double u=dot(x-a,d);return b+e*u+rot.world(x-a-(d/dot(d,d))*u);}
};
struct Pt{V p,n;};
Pt mixPt(Pt a,Pt b,double t){return {blend(a.p,b.p,t),blend(a.n,b.n,t)};}
void stick(Geometry&g,V a,V b,double r,double tip,float tone){
 V z=unit(b-a),x=unit(cross(z,std::abs(z.z)<.95?Z:X)),y=cross(z,x);unsigned s=g.points.size();
 for(int i=0;i<12;i++){V n=x*std::cos(i*P/6)+y*std::sin(i*P/6);for(int j:{0,1}){V v=(j?b:a)+n*(j?tip:r);g.points.push_back({float(v.x),float(v.y),float(v.z),tone,float(n.x),float(n.y),float(n.z),0});}
 auto u=s+2*i,v=s+2*((i+1)%12);g.indices.insert(g.indices.end(),{u,v,u+1,v,v+1,u+1});}
}
void ball(Geometry&g,V p,double r,float tone){
 for(int i=0;i<12;i++){double x=i*P/12,y=x+P/12;stick(g,p+Z*(r*cos(x)),p+Z*(r*cos(y)),r*sin(x),r*sin(y),tone);}
}
const char* labels[]={"待机呼吸","交谈","警戒预备","步行","搬运","慢跑","冲刺","挥剑","格挡","前滚","受击回稳","俯身拾取","挥剑","流金回旋","穿星","天幕坠光","赤月震地","绯弧","月潮","霜华","雷闪","流火","霜凝","风压","繁花","炎爆","奇点","龙卷","时溯","雷闪","凝水","双臂上举","抱臂","深蹲起身","单膝跪地","低头回正","伸手空抓","抓握牵引","肩侧拔剑","背后收剑","低姿突刺","反向回收","举盾防御","徒手出拳","拿取苹果","双手交接","咬苹果","背包取物","丢弃武器","隔空召回","转身","急停","左翻滚","右翻滚","后翻滚","左手拔剑","左手格挡","左手突刺","左手收剑","转头观察","暴雨施法"};
int total=sizeof(labels)/sizeof(*labels);
BodyPose pose(int id,double u,int sex){
 double t=smooth(u/.52)-smooth((u-.68)/.32),w=sin(P*u),side=(id%2?1.:-1.);
 if(id>=12&&id<21)return ain::atelier::fence(cast,sex,id-12,u,{},0);
 if(id==9||id>=52&&id<=54)return clips.roll(u,{},id==9?0:id==52?-P/2:id==53?P/2:P,1,false);
 if(id<12)return clips.sample(Motion(id),u);
 auto p=clips.sample(Motion::Ready,u);
 if(id==50)return clips.sample(Motion::Walk,u,{},smooth(u)*P);
 if(id==51)p=clips.sample(Motion::Run,std::min(1.,u*1.4));
 if(id==40||id==41||id==57)p=ain::atelier::fence(cast,sex,2,id==41?1.-u:u,{},0);
 if(id==33||id==34||id==51){
   double h=(id==33?.48:id==34?.43:.19)*t;
   V shift=Z*(-h)-Y*(.095*t);p.hip=p.hip+shift;p.ribs=p.ribs+shift;p.neck=p.neck+shift;p.waist=p.waist+shift;p.head=p.head+shift;
   for(int j:{0,1}){p.thigh[j]=p.thigh[j]+shift;p.shoulder[j]=p.shoulder[j]+shift;p.wrist[j]=p.wrist[j]+shift;p.elbow[j]=p.elbow[j]+shift;
    if(id==34&&j==0){p.ankle[j].y-=.39*t;p.knee[j]=blend(p.knee[j],p.thigh[j]+V{0,.03,-.418},t);}
    else {V a=p.thigh[j],b=p.ankle[j],q=unit(b-a);p.knee[j]=(a+b)*.5+unit(Y-q*dot(q,Y))*sqrt(std::max(0.,.435*.435-dot(b-a,b-a)*.25));}
   }
 }
 if(id==35)p.skull=axes(0,-t*.82);
 if(id==59)p.skull=axes(sin(2*P*u)*1.12);
 for(int j:{0,1}){
  double k=j?1.:-1.;V a=p.shoulder[j],v=p.wrist[j]-a;bool use=true;
  if(id==31)v={k*.12,.04,.525};
  else if(id==32)v={-k*.297,.197,-.13+.06*k};
  else if(id==36&&j)v={.013,.542,-.09};
  else if(id==37&&!j)v={.012,.48-.39*smooth((u-.37)/.28),-.112};
  else if((id==38||id==39||id==55||id==58)&&j==(id<55?1:0))v={k*.09,-.106,.227};
  else if((id==42||id==56)&&!j)v={.10,.354,.037};
  else if(id==43&&j)v={-.091,.54,.04};
  else if((id==44||id==46||id==47)&&j)v=id==46?V{-.14,.22,.15}:id==47?V{.092,-.1,-.35}:V{0,.39,-.29};
  else if(id==45)v={-k*.14,.28,-.156};
  else if((id==48||id==49)&&j)v={.06,.427,-.278};
  else if((id>=21&&id<=30)||id==60){
    double draw=smooth(u/.42),release=smooth((u-.43)/.2);
    if(j){v={.16+.13*cos(id*1.31),.105,.23+.19*sin(id*2.3)};
     if(id==25||id==60)v={.1,.14,.49};
     if(id==29)v={.42-.82*release,.32,.18-.42*release};
     else v=blend(v,{.19*cos(id),.51,.16*sin(id*1.75)},release);
    }else v={-.20+.11*sin(id),.19+.12*draw,.19*cos(id)-.09};
  }else use=false;
  if(!use)continue;
  V b=blend(p.wrist[j],a+v,t),axis=unit(b-a);double l=std::clamp(length(b-a),.10,.562),d=(l*l+.305*.305-.261*.261)/(2*l);
  V pole={k*.67,-.45,-.92};pole=unit(pole-axis*dot(pole,axis));
  p.elbow[j]=a+axis*d+pole*sqrt(std::max(0.,.305*.305-d*d));p.wrist[j]=a+axis*l;
 }
 if(id>=55&&id<=58&&id==57){
  for(auto pair:{p.shoulder,p.elbow,p.wrist,p.thigh,p.knee,p.ankle,p.toe}){std::swap(pair[0],pair[1]);for(int j:{0,1})pair[j].x*=-1;}
 }
 return p;
}
Geometry deform(const Geometry&base,int sex,BodyPose p,int id,double u){
 Geometry g=base;double h=sex?0:.044,root=sex?.869:.899,neck=1.288+h,arm=1.255+h;
 double S=sex?1.:1.03;
 V hip=p.hip,neckP=p.neck;
 V skull=neckP+p.skull.z*(.062*S);
 Joint spine({0,.0,root},{0,0,neck},hip,neckP);
 std::array<std::array<Joint,4>,2> J;
for(int j:{0,1}){
  double k=j?1.:-1.; V a={k*(sex?.097:.132),-.021,arm},b={k*(sex?.322:.39),-.031,arm},c={k*(sex?.526:.628),-.031,arm};
  V l={k*.074,-.015,root},m={k*.074,-.018,.46*S},r={k*.074,-.046,.03*S};
  J[j]={Joint(a,b,p.shoulder[j],p.elbow[j]),Joint(b,c,p.elbow[j],p.wrist[j]),Joint(l,m,p.thigh[j],p.knee[j]),Joint(m,r,p.knee[j],p.ankle[j])};
 }
 double low=10;
 for(auto& a:g.points){
   V v{-a.x,-a.y,a.z},n{-a.nx,-a.ny,a.nz};double x=std::abs(v.x),z=v.z;
   auto& q=J[int(v.x>0)];
   auto joint=[&](int i){return Pt{q[i].map(v),q[i].rot.world(n)};};
   Pt top{skull+p.skull.world(v-V{0,-.015,1.346+h}),p.skull.world(n)};
   Pt r=top;
   if(int(a.m)==111){
    r={spine.map(v),spine.rot.world(n)};
    if(z<root+.09)r=mixPt(mixPt(joint(3),joint(2),smooth((z-.406*S)/.106)),r,smooth((z-root+.119)/.192));
    if(z>arm-.135&&x>.066)r=mixPt(r,mixPt(joint(0),joint(1),smooth((x-(sex?.27:.336))/.106)),smooth((x-.06)/.105)*smooth((z-arm+.134)/.089));
    r=mixPt(r,top,smooth((z-neck+.028)/.059));
   }else if(a.m>=200&&sex&&z<neck){
    Pt trunk{spine.map(v),spine.rot.world(n)};
    r=mixPt(trunk,top,smooth((z-neck+.35)/.35));
   }
   a.x=r.p.x;a.y=r.p.y;a.z=r.p.z;a.nx=r.n.x;a.ny=r.n.y;a.nz=r.n.z;low=std::min(low,r.p.z);
 }
 auto hand=[&](int j){return p.wrist[j]+unit(p.wrist[j]-p.elbow[j])*.063;};
 V b=hand(1);
 if((id>=12&&id<=30)||id==60||id==7||id==8||(id>=38&&id<=41)||id==48||id==49||(id>=55&&id<=58)){
   int s=id>=55&&id<=58?0:1;b=hand(s);
   V dir=unit(p.wrist[s]-p.elbow[s]+Z*.27);
   bool staff=(id>=21&&id<=30)||id==60;
   if(staff)dir=unit(Z+dir*.45);
   if(id==48||id==49)b=blend(b,{.39,.47,.12},id==48?smooth((u-.42)/.36):1.-smooth((u-.22)/.44));
   stick(g,b-dir*(staff?.6:.15),b+dir*.82,staff?.017:.023,staff?.019:.002,.88);
   if(staff)ball(g,b+dir*.83,.055,.95);
   else stick(g,b+dir*.12-X*.104,b+dir*.12+X*.104,.015,.015,.51);
 }
 if(id==42||id==56)stick(g,hand(0),hand(0)+Y*.04,.25,.23,.62);
 if(id>=44&&id<=47)ball(g,id==45?blend(b,hand(0),smooth((u-.34)/.32)):b,.068,.55);
 for(auto&a:g.points)a.z+=-low+(id==15?.34*pow(sin(P*u),6):0);
 return g;
}
int main(int argc,char**argv)try{
 std::ifstream file(argv[1],std::ios::binary);std::vector<char> raw((std::istreambuf_iterator<char>(file)),{});ok(clips.load(raw.data(),raw.size()),"motion");
 Geometry models[]={open_asset("Kirito"),open_asset("Asuna")};
 int w=586,h=580;
 Renderer render(w,h,1,1024);
 Image frame(1280,720),tile(w,h);
 int count=argc>2?atoi(argv[2]):42;
 for(int i=0;i<total;i++){
  Image panel(1280,720);std::fill(panel.pixels.begin(),panel.pixels.end(),26);
  panel.type("桐人",40,58,26,.9,1,false,true);panel.type("亚丝娜",1141,58,26,.9,1,false,true);
  panel.type(std::to_string(i+1)+"  /  "+std::to_string(total)+"     "+labels[i],640,58,28,.99,1,true,true);
  std::cerr<<i+1<<" "<<labels[i]<<"\n";
  for(int k=0;k<count;k++){
    double u=double(k)/(count-1);frame.pixels=panel.pixels;
    for(int s:{0,1}){
     auto p=pose(i,u,s);auto g=deform(models[s],s,p,i,u);
     Camera c;c.center={0,0,1.01};c.span=(i>=12&&i<=30)||i==60?3.21:2.45;c.eye=c.center+V{2.9,4.,.65};c.floor=1;c.radius=.064;c.shadowSpan=2.6;c.backdrop=.24;
     render.paint(g,c,tile);frame.insert(tile,38+s*618,88);
    }
    for(int j=690;j<693;j++)std::fill_n(frame.pixels.begin()+j*1280+38,int(1204*u),181);
    if(argc>3){if(k==count/2)frame.png("frames/qa"+std::to_string(i)+".png");}
    else fwrite(frame.pixels.data(),1,frame.pixels.size(),stdout);
  }
 }
 return 0;
}catch(std::exception&e){std::cerr<<e.what()<<'\n';return 2;}
