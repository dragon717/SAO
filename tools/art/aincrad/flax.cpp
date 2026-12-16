// Finite weight cloth on the actual 47 mm timber guard rail in market.py.
// Lengths in metres. Position constraints are grouped as warp, weft, bias and bend.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <vector>
#include <cassert>
using namespace std;
struct Point {
    double x,y,z;
    Point operator+(Point v) const{return {x+v.x,y+v.y,z+v.z};}
    Point operator-(Point v) const{return {x-v.x,y-v.y,z-v.z};}
    Point operator*(double t) const{return {x*t,y*t,z*t};}
    double length() const{return sqrt(x*x+y*y+z*z);}
};
struct Seam{int a,b;double rest,stiffness;};
constexpr int nx=112,ny=206,m=(nx+1)*(ny+1);
constexpr double step=.006;
static array<Point,m> at,before;
static array<double,m> free_mass;
static vector<Seam> springs;
int index_at(int i,int j){return j*(nx+1)+i;}
double sat(double u){return min(1.,max(.0,u));}
void setup(){
    for(int j=0;j<=ny;j++)for(int i=0;i<=nx;i++){
        int k=index_at(i,j);
        double u=(i-nx*.5)*step,v=j*step;
        double wave=sin(39.73*u+.421+.7*sin(24*u))+.48*sin(68.7*u-1.67)+.32*cos(92.1*u+.33*v);
        double turn=sin(11.41*u+1.32*v)+.54*cos(18.17*u-4.1*v);
        // An off-centre grip leaves the left half bunched at the corner of the tray.
        double tuck=exp(-pow((u+.159)/.049,2));
        double release=exp(-pow((u-.192)/.061,2));
        double gather=sat((v-.374)/.357);
        gather=gather*gather*(3.-2.*gather);
        double x=.559+u+gather*(-.079*u+.011*turn+.02*(v-.374)-.024*tuck+.013*release);
        double bias=.42-.139*u+.021*sin(7.71*u+.49)+.029*release-.03*tuck;
        double d=v-bias;
        double s=2.192+bias;
        double run=2.853-s;
        double climbed=sqrt(run*run+.12*.12);
        double y,z;
        if(d<=.0){y=s+d;z=.00176;}
        else if(d<climbed){
            double a=d/climbed;
            y=s+a*run;
            z=.00176+.121*a+(.015*wave+.017*turn+.021*tuck)*sin(a*M_PI);
        }else if (d<climbed+.071){
            y=2.853+(d-climbed);
            z=.121+.009*(wave+.41*turn)+.031*tuck;
        }else{
            double down=d-climbed-.071;
            y=2.929+.019*wave+.046*tuck+.021*release+down*(.184+.179*sin(u*21.74+2.*down));
            z=.118-down+.009*turn;
            x+=.096*down*sin(7.1*u)+.027*down*cos(31.*u+2.*down);
        }
        at[k]=before[k]={x,y,z};
        // The fruit pins only the patch under the basket. Grip the back selvage lightly.
        bool pin=(abs(u)<.183 && v>=.116 && v<=.368) || j<2;
        free_mass[k]=pin?.0:(i==0 || j==ny || i==nx?.83:1.);
        auto spring=[&](int di,int dj,double stiffness){
            if(i<di||j<dj||i-di>nx||j-dj>ny)return;
            int b=index_at(i-di,j-dj);
            if(free_mass[k]+free_mass[b]<.001)return;
            double rest=step*sqrt(di*di+dj*dj);
            springs.push_back({k,b,rest,stiffness});
        };
        spring(1,0,.951);spring(0,1,.992);
        spring(1,1,.35);spring(-1,1,.35);
        spring(2,0,.151);spring(0,2,.181);
        spring(3,0,.047);spring(0,3,.066);
        for(int reach:{7,16,37,66,111})spring(0,reach,-.726);
        for(int reach:{9,28})spring(reach,0,-.459);
    }
}
void blocks(){
    for(int i=0;i<m;i++){
        if(free_mass[i]==0.)continue;
        auto &p=at[i];
        constexpr double left=2.8536,right=2.9063,lip=.10781;
        if(p.y<left && p.z<.0019)p.z=.0019;
        if(p.y<right && p.y>=left && p.z<lip){
            // Project to the rounded contact shell. A sharp projection locked
            // the weave to both rail corners when a node was a fraction short.
            constexpr double r=.0063;
            const double u=p.y-(p.y<.5*(left+right)?left+r:right-r);
            const double v=p.z-lip+r;
            if(v>0. && (p.y<left+r || p.y>right-r)){
                double dist=hypot(u,v);
                if(dist<r && dist>1.e-9){
                    p.y+=u*(r/dist-1.);
                    p.z+=v*(r/dist-1.);
                }
            } else if(lip-p.z<min(p.y-left,right-p.y))p.z=lip;
            else p.y=(p.y-left<right-p.y?left:right);
        }
        if(p.y<left && p.z<.003 && p.y>2.852)p.y=2.852;
        if(p.z<.0 && p.y<right)p.y=right;
    }
}
void integrate(int n,double wind){
    for(int f=0;f<n;f++){
        for(int i=0;i<m;i++){
            if(!free_mass[i])continue;
            Point curr=at[i];
            double friction=curr.z<.109 && curr.y>=2.848 && curr.y<2.919?.58:.913;
            auto speed=(curr-before[i])*friction;
            double exposure=sat((curr.y-2.813)*8.1);
            double air=wind*exposure*(.71+.36*sin(curr.x*9.31+curr.z*6.3)+.19*cos(7.2*curr.z+4.2*curr.x));
            Point force{.22*air,air,-9.81+.247*air};
            at[i]=curr+speed+force*(.00267*.00267);
            before[i]=curr;
        }
        blocks();
        for(int iteration=0;iteration<9;iteration++){
            bool reverse=(iteration+f)%2;
            for(int j=0;j<(int)springs.size();j++){
                const auto &strut=springs[reverse?springs.size()-1-j:j];
                int a=strut.a,b=strut.b;
                auto edge=at[a]-at[b];double l=max(1.e-8,edge.length());
                if(strut.stiffness<0. && l<=strut.rest*1.003)continue;
                double pull=(1.-strut.rest/l)*abs(strut.stiffness)/(free_mass[a]+free_mass[b]);
                at[a]=at[a]-edge*(pull*free_mass[a]);
                at[b]=at[b]+edge*(pull*free_mass[b]);
            }
            blocks();
        }
    }
}
void settle() {
    // Remove the temporary stretching produced by a corner impact. In the last
    // pass only taut warp/weft constraints act, so the cloth does not become a rigid sheet.
    for(int step=0;step<480;step++){
        for(int k=0;k<(int)springs.size();k++){
            const auto &s=springs[step%2?k:springs.size()-1-k];
            if(s.stiffness<.85)continue;
            auto d=at[s.a]-at[s.b];double len=d.length();
            if(len<=s.rest*1.0055)continue;
            double pull=(1.-1.0055*s.rest/len)*.942/(free_mass[s.a]+free_mass[s.b]);
            at[s.a]=at[s.a]-d*(pull*free_mass[s.a]);
            at[s.b]=at[s.b]+d*(pull*free_mass[s.b]);
        }
        blocks();
    }
    before=at;
}
int main(int argc,char **argv){
    if(argc!=2)return 2;
    setup();
    FILE *f=fopen(argv[1],"wb");
    if(!f)return 3;
    int header[3]={ny+1,nx+1,2};fwrite(header,4,3,f);
    for(int k=0;k<2;k++){
        integrate(k==0?236:159,k==0?.341:4.46);
        settle();
        int buried=0;double tight=0.;
        for(auto p:at){
            if(!isfinite(p.z))return 5;
            if(p.z<.1045 && p.y>2.85656 && p.y<2.90345)buried++;
            if(p.z<.0 && p.y<2.90345)buried++;
            float x[3]={(float)p.x,(float)p.y,(float)p.z};fwrite(x,4,3,f);
        }
        for(auto s:springs)if(s.stiffness>.8)tight=max(tight,(at[s.a]-at[s.b]).length()/s.rest);
        printf("Hemp %d: %d nodes, %d links, %d penetrations, max relative extension %.4f\n",k,m,(int)springs.size(),buried,tight);
        if(buried)return 4;
    }
    fclose(f);
}
