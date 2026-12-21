#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <vector>
#include <string>
#include <stdexcept>
namespace hair {
constexpr double tau=6.283185307179586;
struct V {
  double x=0,y=0,z=0;
  V operator+(V b)const{return{x+b.x,y+b.y,z+b.z};}
  V operator-(V b)const{return{x-b.x,y-b.y,z-b.z};}
  V operator*(double w)const{return{x*w,y*w,z*w};}
  double dot(V b)const{return x*b.x+y*b.y+z*b.z;}
  V cross(V b)const{return{y*b.z-z*b.y,z*b.x-x*b.z,x*b.y-y*b.x};}
  V unit()const{return *this*(1./std::sqrt(std::max(1.e-20,dot(*this))));}
};
static double sq(double t){return t*t;}
static double step(double a,double b,double v){v=std::clamp((v-a)/(b-a),0.,1.);return v*v*(3-2*v);}
static V lerp(V a,V b,double t){return a+(b-a)*t;}
struct Mesh {
    size_t swept=0;
    using Tri=std::array<int,3>;
    std::vector<V> p;
    std::vector<Tri> faces;
    int add(V v){int id=int(p.size());p.push_back(v);return id;}
    void emit(int a,int b,int c){faces.push_back({a,b,c});}
    void connect(int from,int to,int n){
        for(int i=0;i<n;++i){
            int j=(i+1)%n;
            emit(from+i,from+j,to+i);emit(from+j,to+j,to+i);
        }
    }
    void cap(int pole,int base,int n,bool start){
        for(int i=0;i<n;++i){int j=(i+1)%n;
         if(start)emit(pole,base+j,base+i);else emit(pole,base+i,base+j);
        }
    }
    void flipIfNeeded(size_t first){
        double volume=0.;
        for(size_t k=first;k<faces.size();++k){auto f=faces[k];volume+=p[f[0]].dot(p[f[1]].cross(p[f[2]]));}
        if(volume<0.)for(size_t k=first;k<faces.size();++k)std::swap(faces[k][1],faces[k][2]);
    }
    void save(){
       for(size_t i=0;i<p.size();++i){
            V v=p[i];
            if(i>=swept){
               std::printf("v %.8f %.8f %.8f\n",v.x*.001,v.y*.001,v.z*.001);continue;
            }
            double temple=step(38.,55.,std::abs(v.x))*step(92.,70.,std::abs(v.x))*step(1466,1399,v.z)*step(-27.,-50.,v.y);
            double radial=sq(v.x)+sq(v.y-6.);
            v.y+=11.1*temple;v.z+=10.4*temple;
            if(temple>0.)v.x=std::copysign(std::sqrt(std::max(0.,radial-sq(v.y-6.)))+.26*temple,v.x);
            double q=step(1485,1340,v.z)*step(1.,75.,v.y);
            v.x*=1.-.133*q;
            v.y-=(v.y-48.)*.32*q;
            double tuck=step(1423.,1347.,v.z)*step(31.,72.,v.y);
            v.y-=std::max(0.,v.y-41.)*.70*tuck;
            v.x*=1.-.087*tuck;
            double crownFall=step(1433.,1482.,v.z)*step(1543.,1513.,v.z);
            v.y-=step(51.,94.,v.y)*(2.3+3.5*crownFall)*step(1397.,1435.,v.z);
            v.x*=1.-.054*step(6.,78.,v.y)*step(1363.,1420.,v.z);
            // Let the nape follow the filled occipital arc before narrowing at the neck.
            v.y+=1.7*std::exp(-sq(v.x/42.)-sq((v.z-1391.)/23.))*step(44.,71.,v.y);
            std::printf("v %.8f %.8f %.8f\n",v.x*.001,v.y*.001,v.z*.001);
        }
       for(auto f:faces)std::printf("f %d %d %d\n",f[0]+1,f[1]+1,f[2]+1);
    }
};
static void crown(Mesh&m){
    const int n=136, rings=37;const auto first=m.faces.size();
    int top=m.add({-15,6,1547}),last=0;
    for(int row=1;row<=rings;row++){
        double t=double(row)/rings;int base=int(m.p.size());
        for(int i=0;i<n;i++){
           double a=tau*i/n,al=std::abs(std::atan2(std::sin(a),std::cos(a)));
           double hem=1477.-55.*step(.31,1.12,al)+10.*step(1.15,1.48,al)-52.*step(1.53,2.56,al);
           hem+=4.*std::cos(7*a-.54)+2.*std::sin(11*a);
           double aboveEar=step(.98,1.41,al)*step(2.09,1.72,al);
           hem+=15.*step(2.34,3.05,al);
           hem-=aboveEar*(16.+4.5*std::cos(15*a)+3.4*std::sin(21*a));
           double alt=std::acos(std::clamp((hem-1453.)/100.,-.96,.97))*t;
           double turn=a+.31*sq(1.-t)+.067*std::sin(3.*a+.7)*(1.-t);
           double groove=std::abs(std::sin(6.*a+.75*std::sin(4*a+.2)+.32*t));
           double r=std::sin(alt)*(1.-.015*std::exp(-24*sq(groove))+.008*std::sin(a*5));
           double z=1453+94.*std::cos(alt);
           if(z<1453){
              r=std::max(r,.994-.59*sq((z-1453)/96.));
              r=std::max(r,.56*step(2.14,2.64,al));
              z=1453+100.*std::cos(alt);
           }
           double x=82.4*std::sin(turn)*r-15.*sq(1.-t);
           double y=7.-std::cos(turn)*(89.+6.*step(.4,2.2,al))*r+9.*step(1442,1358,z);
           m.add({x,y,z});
        }
        if(row==1)m.cap(top,base,n,true);else m.connect(last,base,n);
        last=base;
    }
    int low=m.add({0,18,1418});m.cap(low,last,n,false);m.flipIfNeeded(first);
}
// Splayed, folded locks. Width is independent of lift and of the tapered underside.
struct Strand {
    V a,b,c,d;
    double width,lift,lean,swirl;
    V curve(double t)const{
        double q=1.-t;
        return a*(q*q*q)+b*(3.*q*q*t)+c*(3.*q*t*t)+d*(t*t*t);
    }
    V guide(double t)const{
        V v=curve(t);return V{v.x*1.04,(v.y-8.)*.92,std::max(-11.,(v.z-1452.)*.82)}.unit();
    }
    void append(Mesh&m)const{
        const auto first=m.faces.size();
        const int steps=21,segments=12;
        V lastW{};
        int start=m.add(a),prev=0;
        for(int i=1;i<steps;++i){
            double t=double(i)/steps;
            V p=curve(t),axis=(curve(t+.001)-curve(t-.001)).unit();
            V out=guide(t);
            V cross=out.cross(axis).unit();if(i>1&&cross.dot(lastW)<0.)cross=cross*(-1.);
            if(i>1)cross=lerp(cross,(lastW-axis*lastW.dot(axis)).unit(),.52).unit();
            V N=axis.cross(cross).unit();if(N.dot(out)<0.)N=N*(-1.);
            lastW=cross;
            V W=(cross+N*(swirl*(1.45*t-.42))).unit();
            V H=axis.cross(W).unit();if(H.dot(N)<0.)H=H*(-1.);
            double root=step(.0,.29,t),end=std::pow(1.-std::pow(t,1.58),1.15);
            double size=(.21+.94*root)*end;
            double w=width*size;
            double h=lift*std::sqrt(size)*step(1.,.87,t);
            int base=int(m.p.size());
            double uvals[]={-1.,-.85,-.55,-.245,.06,.18,.48,.79,1.,.71,.02,-.67};
            for(int j=0;j<segments;j++){
                double u=uvals[j];
                double v=(u+lean*.20*std::sin(3.14159*t)*(1.-u*u));
                double side=1.-u*u;
                double thickness=j<9?(.26*side+.46*(1.-std::abs(u-.095))+.21*std::exp(-36*sq(u-.06))-.063*std::exp(-70*sq(u+.245))):-.73*side;
                if(j==0||j==8)thickness=0;
                double wrap=-w*w*v*v/180.;
                m.add(p+W*(w*v)+H*(h*thickness+wrap));
            }
            if(i==1)m.cap(start,base,segments,true);else m.connect(prev,base,segments);
            prev=base;
        }
        m.cap(m.add(d),prev,segments,false);m.flipIfNeeded(first);
    }
};
static void fringe(Mesh&m){
    std::vector<Strand> parting={
      {{-24,-39,1527},{-40,-102,1517},{-4,-92,1432},{12,-75,1385},21.,4.1,.48,-.12},
      {{-23,-33,1529},{-23,-100,1513},{14,-93,1438},{18,-74,1398},11.8,3.1,-.3,.18},
      {{-29,-33,1529},{-43,-90,1494},{-26,-93,1441},{4,-74,1406},15,2.7,-.28,-.22},
      {{-27,-44,1526},{-28,-108,1492},{-14,-96,1415},{8,-75,1394},8,1.7,.34,.13},
      {{-26,-31,1533},{-3,-100,1527},{20,-86,1450},{56,-57,1421},21.4,4.2,-.33,.09},
      {{-25,-37,1535},{26,-79,1532},{54,-73,1454},{62,-54,1396},20.,4.6,.18,-.31},
      {{-12,-32,1535},{28,-84,1521},{65,-52,1474},{81,-27,1420},15.4,3.2,-.42,-.11},
      {{-12,-22,1534},{33,-58,1549},{74,-56,1473},{109,-28,1472},14.0,3.8,.24,-.35},
      {{-18,-20,1534},{41,-56,1541},{72,-33,1481},{92,-17,1455},13.,3.0,.48,.33},
      {{-26,-37,1531},{-41,-88,1497},{-53,-71,1457},{-55,-54,1416},18.5,3.2,-.37,.12},
      {{-22,-31,1532},{-62,-73,1513},{-83,-32,1433},{-70,-29,1387},18.4,4.2,.13,.25},
      {{-28,-21,1537},{-45,-84,1504},{-72,-61,1483},{-106,-40,1476},15.5,3.1,.32,-.25},
      {{-36,-19,1530},{-72,-57,1503},{-83,-44,1463},{-97,-33,1431},15.5,3.6,-.44,.31},
      {{-25,-29,1536},{-48,-80,1510},{-78,-65,1470},{-81,-45,1442},11.,2.,.25,.15},
      {{-32,-39,1522},{-52,-81,1496},{-45,-80,1454},{-48,-67,1428},10.,2.4,.42,-.28},
      {{-15,-7,1544},{-18,13,1558},{-7,26,1552},{-4,40,1555},5.4,1.72,-.15,.09},
      {{-23,2,1542},{-18,11,1552},{-2,15,1555},{14,23,1554},4.1,1.3,.42,-.07},
      {{-23,-40,1527},{-28,-100,1516},{13,-99,1444},{15,-76,1391},8.1,1.7,.21,.13},
      {{-25,-34,1532},{-56,-77,1493},{-84,-52,1447},{-74,-38,1403},11.7,2.3,-.24,-.19},
      {{-20,-27,1535},{35,-91,1514},{56,-75,1463},{72,-48,1422},10.8,2.4,.39,-.3}
    };
    for(auto&f:parting)f.append(m);
}
static void temples(Mesh&m){
    for(double s:{-1.,1.}){
       double f=s>0.?1.:0.;
       std::vector<Strand> list={
         {{s*17,-29,1534},{s*38,-91,1521},{s*66,-79,1450},{s*60,-41,1397+4*s},19.,4.,.25,s*.11},
         {{s*29,-37,1525},{s*61,-83,1494},{s*66,-63,1437},{s*66,-31,1400-2*f},17.2,4.1,.49,-s*.19},
         {{s*41,-34,1512},{s*76,-60,1482},{s*76,-33,1428},{s*65,-22,1391+4*f},16.,3.3,-.11,s*.27},
         {{s*40,-15,1524},{s*86,-22,1505},{s*89,-18,1442},{s*74,-17,1399+4*s},18.3,4.1,.39,-s*.18},
         {{s*35,-30,1524},{s*97,-42,1495},{s*100,-7,1456},{s*76,3,1401+s*4},20.2,3.8,.12,-.21*s},
         {{s*18,-19,1535},{s*85,-26,1523},{s*111,8,1452},{s*77,23,1398+s*4},21.,3.8,-.42,s*.34},
         {{s*34,-22,1527},{s*97,-13,1500},{s*94,37,1428},{s*75,43,1380+6*s},19.,4.1,.39,-s*.14},
         {{s*30,2,1527},{s*87,4,1506},{s*97,35,1450},{s*81,63,1397+s*8},17.,3.,-.21,s*.11},
         {{s*53,9,1511},{s*97,18,1465},{s*87,36,1400},{s*57,43,1367+s*3},19.,3.7,.21,s*.09},
         {{s*34,1,1511},{s*81,3,1493},{s*83,26,1425},{s*65,22,1375+5*s},14.,2.6,.34,-.28*s},
         {{s*35,-9,1525},{s*79,-7,1504},{s*81,16,1475},{s*75,35,1442+6*s},13.,2.3,-.28,s*.19},
       };
       for(auto&a:list)a.append(m);
    }
}
// Cross sections along the rear silhouette. Values in millimetres in head space.
struct Section{double z,w,r;};
static double profile(double h,bool lateral){
    constexpr Section rail[]={
        {1334,24,40},{1347,33,44},{1361,45,49},{1375,55,58},
        {1386,64,66},{1402,72,78},{1422,78,88.8},{1444,82,91.8},
        {1464,81,90.9},{1486,77,86},{1508,67,77},{1528,52,60},
        {1540,35,42},{1546,20,24},{1550,0,0}};
    constexpr int n=int(sizeof rail / sizeof *rail);
    int j=0;while(j+2<n&&rail[j+1].z<h)++j;
    auto value=[&](int i){return lateral?rail[i].w:rail[i].r;};
    auto gradient=[&](int i){
        int a=std::max(i-1,0),b=std::min(i+1,n-1);
        return (value(b)-value(a))/(rail[b].z-rail[a].z);
    };
    double dt=rail[j+1].z-rail[j].z,t=std::clamp((h-rail[j].z)/dt,0.,1.);
    return value(j)+(value(j+1)-value(j))*sq(t)*(3-2*t)
             +dt*t*(1-t)*((1-t)*gradient(j)-t*gradient(j+1));
}
static V surface(double a,double z,double rise){
    const double shift=step(1495.,1550.,z);
    return {std::sin(a)*(profile(z,true)+rise)-10.*shift,
            std::cos(a)*(profile(z,false)+rise)+9.+2.*shift,z};
}
static void undercut(Mesh&m){
    const auto first=m.faces.size();
    const int count=112,steps=38;int begin=0;
    for(int j=0;j<=steps;++j){
        double t=double(j)/steps;int row=int(m.p.size());
        for(int i=0;i<count;++i){
            double a=tau*(double(i)/count-.5);
            double brow=step(1.39,2.49,std::abs(a));
            double z0=1387.+23.*sq(std::sin(a*.94))+82.*brow+4.6*std::sin(7.*a+.9);
            double z=z0+t*(1544.-z0);
            m.add(surface(a,z,-1.5-19.*brow));
        }
        if(j==0)m.cap(m.add({0,24,1414}),row,count,true);
        else m.connect(begin,row,count);
        begin=row;
    }
    m.cap(m.add({-10,15,1548}),begin,count,false);m.flipIfNeeded(first);
}
struct Sweep{
    double angle,bend,start,end,width,lift,flick,bias;
    void addLayer(Mesh&m)const{
        constexpr int count=14,steps=24;
        auto first=m.faces.size();
        auto f=[&](double t,double across,bool underside){
            double arc=t*t*(3.-2.*t);
            double s=std::sin(3.141592653589793*t);
            const double flare=step(13.,24.,flick);
            double z=start+(end-start)*t*(1.+flare*.34*(1.-t));
            // Root direction and tip direction differ. The face of a lock is gently folded.
            double a=angle-bend*(1.-arc)+bias*.16*s;
            double taper=std::pow(1.-std::pow(t,1.66),1.16)*step(0.,.23,t);
            bool nape=start<1500;
            if(nape){
                taper=std::pow(1.-std::pow(t,2.24),1.04)*step(0.,.31,t);
                a+=step(.53,1.,t)*step(1.2,.59,std::abs(angle))*(.078*std::sin(6.65*angle+.2)+.053*angle);
            }
            double u=across*taper*width/std::max(49.,profile(z,true));
            a+=u;
            z+=u*bias*17.*s;
            double ridge=1.-std::abs(across-.16);
            double crest=.50*(1.-across*across)+.48*ridge+.12*std::exp(-sq((across-.22)/.13));
            double depth=step(.0,.3,t)*lift*(.68+.32*s)*(underside?-.7:crest);
            double kick=flick*std::pow(t,2.4+.54*flare);
            double base=-2.9*(1.-step(0.,.28,t))-.2+1.4*step(.08,.24,t);
            if(start>1540)base+=step(.12,.66,t)*6.4;
            else if(start>1500)base+=step(.15,.78,t)*3.2;
            else base+=step(.17,.64,t)*3.1;
            if(start==1538.)base+=step(.18,.61,t)*4.4;
            if(start==1523.&&angle>.6)base+=step(.19,.62,t)*4.1;
            if(nape&&angle>.81&&angle<1.05)base-=step(.85,.33,t)*2.8;
            if(start==1477.||start==1493.)base-=step(.91,.43,t)*3.6;
            double out=flare*step(.23,.63,t);
            double thickness=underside?1.:.44*across*across;
            double dz=across*out*taper*width*.38;
            dz+=out*(7.2*step(.65,.99,t)-thickness*taper*16.);
            auto point=surface(a,z+dz,base+depth*taper+kick);
            double narrow=(nape?.04:.60)*step(1450.,1390.,z)*step(1348.,1386.,z);
            point.x*=1.-.060*narrow;
            point.y-=1.45*narrow*step(45.,79.,point.y);
            if(nape)point.y-=step(1396.,1357.,z)*step(20.,62.,point.y)*2.2;
            return point;
        };
        int root=m.add(f(0.,0.,false)),last=0;
        double section[]={-1,-.85,-.61,-.39,-.18,.0,.16,.33,.54,.82,1.,.65,.0,-.65};
        for(int j=1;j<steps;++j){
            int row=int(m.p.size());
            for(int i=0;i<count;++i)m.add(f(double(j)/steps,section[i],i>10));
            if(j==1)m.cap(root,row,count,true);else m.connect(last,row,count);
            last=row;
        }
        m.cap(m.add(f(1.,0.,false)),last,count,false);
        m.flipIfNeeded(first);
    }
};
static void back(Mesh&m){
    m.swept=m.p.size();
    undercut(m);
    // Short, dense lower tier, then longer diagonal sections from a common whorl.
    const Sweep cuts[]={
        {-1.24,.22,1492,1394,18,3.3,2,.12},{-1.12,-.34,1480,1382,20,4,0,.36},
        {-1.02,-.08,1487,1381,14.4,4,1.9,.66},{-.82,-.09,1471,1377,14.,3.8,1.,.38},
        {-.634,-.31,1470,1368,17.5,4.,1.8,.66},{-.48,-.21,1468,1366.5,14.1,4.,2.1,.29},
        {-.26,-.24,1463,1362.,15.7,4.4,3.1,.1},{-.039,-.088,1451,1369.,16.2,3.8,2.1,.22},{.195,.154,1469,1364.7,16.2,4.1,2.4,-.43},
        {.473,.13,1471,1370,14.1,4.,2.6,-.25},{.72,.14,1452,1375,14.9,3.9,2.7,-.28},
        {.86,-.13,1469,1380,16.4,3.8,2.8,.29},{1.14,-.06,1477,1387,16,3.,1.8,-.21},
        {1.35,-.09,1493,1394,14,3.6,2.6,-.26},
        {-1.12,.34,1525,1410,19,4.1,4.,.36},{-1.15,-.41,1522,1401,22,4.3,2.6,.72},
        {-1.26,-.16,1526,1404,18,4.2,28,.52},{-.54,-.32,1531,1393,21.,4.8,5.9,.41},
        {-.18,-.27,1517,1380,22,4.6,5.8,.48},{.162,-.29,1524,1384,22,4.7,5.3,.38},
        {.47,-.34,1514,1405,18,4.3,7.6,.33},{.72,-.29,1523,1386,24,4.6,3.8,.24},
        {1.24,-.19,1521,1413,18,4.1,26,.46},{1.03,-.31,1538,1386,19,4.9,2.7,-.23},{1.29,-.12,1517,1417,24,3.,3.8,.46},
        {-1.36,.18,1543,1444,17,4.7,24,.27},{-1.04,-.36,1545,1431,23,5,12,.68},
        {-.72,-.45,1547,1419,25,4.1,9,.71},{-.47,-.57,1547,1446,23,4.1,15,.61},
        {-.24,-.41,1546,1417,21,4.7,25,.51},{.14,-.21,1547,1452,22,4.8,28,.63},
        {.48,-.19,1545,1422,22,4.4,8,.6},{.77,-.27,1547,1458,23,4,7,.53},
        {1.39,.21,1547,1460,19,4.3,26,.35},
        {-.21,-.37,1547,1484,19,4.9,30,.59},
        {1.125,.23,1547,1485,15,3.8,20,.32},
        {-1.205,.18,1545,1468,14.2,3.9,24.7,.28}
    };
    for(auto& s:cuts)s.addLayer(m);

}

}
int main(){
    hair::Mesh m;hair::crown(m);hair::fringe(m);hair::temples(m);hair::back(m);m.save();
}
