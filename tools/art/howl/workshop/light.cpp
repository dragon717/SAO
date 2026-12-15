// Local-space light transport for the moving cabin. Output channels are
// short-range sky visibility, exterior fill, practicals and fireplace.
// Direct sun/shadows are left to Godot. Moving doors do not cast baked shadows.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <numeric>
#include <thread>
#include <vector>
#include <atomic>
using namespace std;
struct V {
    float x=0,y=0,z=0;
    V operator+(V a)const{return {x+a.x,y+a.y,z+a.z};}
    V operator-(V a)const{return {x-a.x,y-a.y,z-a.z};}
    V operator*(float t)const{return {x*t,y*t,z*t};}
    float dot(V a)const{return x*a.x+y*a.y+z*a.z;}
    V cross(V a)const{return {y*a.z-z*a.y,z*a.x-x*a.z,x*a.y-y*a.x};}
    float length()const{return sqrtf(dot(*this));}
    V unit()const{return *this*(1.f/max(1.e-7f,length()));}
    float get(int i)const{return i==0?x:i==1?y:z;}
};
struct Rect {
    V lo={1e5,1e5,1e5}, hi={-1e5,-1e5,-1e5};
    void add(V p){
        lo={min(p.x,lo.x),min(p.y,lo.y),min(p.z,lo.z)};
        hi={max(p.x,hi.x),max(p.y,hi.y),max(p.z,hi.z)};
    }
    bool hit(V p,V r,float t)const{
        V l=lo-p,h=hi-p;
        float a=l.x*r.x,b=h.x*r.x,c=l.y*r.y,d=h.y*r.y,e=l.z*r.z,f=h.z*r.z;
        float start=max(max(min(a,b),min(c,d)),max(0.f,min(e,f)));
        float end=min(min(max(a,b),max(c,d)),min(t,max(e,f)));
        return end>=start;
    }
};
struct Tri {
    V a,u,v,mid;
    float hit(V p,V d,float best)const{
        V h=d.cross(v);float det=u.dot(h);
        if(fabsf(det)<1e-9f)return best;
        V w=p-a;float x=w.dot(h)/det;
        if(x<0 || x>1)return best;
        V j=w.cross(u);float y=d.dot(j)/det;
        if(y<0 || x+y>1)return best;
        float t=v.dot(j)/det;
        return t>.0003f?min(t,best):best;
    }
};
vector<Tri> tris;
struct Tree { Rect box;int left=-1,right=-1,i=0,j=0,axis=0; };
vector<Tree> nodes;
int build(int s,int e){
    int id=(int)nodes.size();nodes.emplace_back();
    Tree n; Rect centers;
    for(int k=s;k<e;k++){
        auto &f=tris[k]; n.box.add(f.a);n.box.add(f.a+f.u);n.box.add(f.a+f.v);centers.add(f.mid);
    }
    if(e-s<=8){ n.i=s;n.j=e; }
    else{
        V spread=centers.hi-centers.lo;
        int a=spread.y>spread.x?1:0;if(spread.z>spread.get(a))a=2;
        int mid=(s+e)/2;
        nth_element(tris.begin()+s,tris.begin()+mid,tris.begin()+e,[a](const Tri &l,const Tri &r){return l.mid.get(a)<r.mid.get(a);});
        n.axis=a;n.left=build(s,mid);n.right=build(mid,e);
    }
    nodes[id]=n; return id;
}
float trace(V p,V d,float t){
    V r={1.f/(d.x+1e-17f),1.f/(d.y+1e-17f),1.f/(d.z+1e-17f)};
    int s[52],top=0;s[top++]=0;
    while(top){
        auto &n=nodes[s[--top]]; if(!n.box.hit(p,r,t))continue;
        if(n.left<0){for(int j=n.i;j<n.j;j++)t=tris[j].hit(p,d,t);}
        else if(d.get(n.axis)>0){s[top++]=n.right;s[top++]=n.left;}
        else{s[top++]=n.left;s[top++]=n.right;}
    }
    return t;
}
unsigned step_random(unsigned &s){s^=s<<13;s^=s>>17;s^=s<<5;return s;}
float uniform(unsigned &s){return (step_random(s)&0xffffff)/16777216.f;}
struct Source {V p;float size,power,cutoff;};
vector<Source> lamps={
    {{.756,.738,-4.887},.405,2.45,5.6},{{-2.947,2.366,-1.846},.37,.38,3.81},
    {{-3.299,2.51,1.431},.17,.46,3.3},{{1.72,2.49,1.437},.17,.57,3.6},
    {{4.64,1.97,1.72},.15,.71,3.54},{{-4.148,1.61,3.829},.15,.32,2.9},
    {{.55,5.967,-1.055},.179,.64,3.39},{{-2.151,5.967,-1.055},.16,.657,3.4},
    {{-5.133,5.967,-1.055},.156,.64,3.261},{{-4.319,6.13,-2.869},.146,.71,3.27},
    {{2.362,4.632,3.686},.16,1.13,3.51},{{2.362,4.632,.795},.16,1.09,3.57},
    {{-2.626,4.671,4.612},.159,.61,3.41}
};
using Color=array<uint8_t,4>;
uint8_t pack(float f){return uint8_t(min(255.f,max(0.f,255.f*sqrtf(max(f,0.f))))+.49f);}
int samples=14;
Color light(V p,V n,unsigned key){
    if(n.length()<.001f)return {200,140,50,0};
    V u=(fabsf(n.y)>.9?V{1,0,0}:V{0,1,0}).cross(n).unit(),v=n.cross(u);
    p=p+n*.004f;
    float ao=0,sky=0,warm=0,fire=0;
    float turn=uniform(key)*6.2831853f;
    for(int i=0;i<samples;i++){
        float q=(i+uniform(key))/samples, theta=turn+i*2.39996323f;
        V dir=n*sqrtf(q)+(u*cosf(theta)+v*sinf(theta))*sqrtf(1-q);
        float t=trace(p,dir,15.f);
        ao+=min(1.f,sqrtf(t/.68f));
        sky+=t>14.95f?(dir.y*.26f+.74f):min(.134f,t*.027f);
    }
    ao/=samples;sky/=samples;
    for(int i=0;i<(int)lamps.size();i++){
        const auto &l=lamps[i];V diff=l.p-p;
        float d=diff.length();
        if(d>l.cutoff || diff.dot(n)<-l.size)continue;
        V dir=diff.unit();
        float power=l.power*max(0.f,dir.dot(n))*(1-d/l.cutoff)/(.43f+d*d);
        if(power<.002f)continue;
        int count=power>.07f?max(5,samples/2):3;
        int seen=0;
        for(int k=0;k<count;k++){
            V r={uniform(key)-.5f,uniform(key)-.5f,uniform(key)-.5f};
            V aim=diff+r*(l.size*1.4f);
            float stop=max(.01f,aim.length()-l.size*1.36f);
            if(trace(p,aim.unit(),stop)>=stop)seen++;
        }
        (i?warm:fire)+=power*(.056f+.944f*seen/count);
    }
    return {pack(ao),pack(sky),pack(warm),pack(fire*.5f)};
}
int main(int argc,char **argv){
    if(argc!=3)return 1;
    samples=atoi(argv[2]);
    ifstream input(argv[1],ios::binary);
    uint32_t nt=0,jobs=0,points=0;
    auto read=[&](void *p,size_t n){input.read((char*)p,n);if(!input)abort();};
    read(&nt,4);read(&jobs,4);read(&points,4);
    for(unsigned i=0;i<nt;i++){
        V a,b,c;read(&a,12);read(&b,12);read(&c,12);
        if((b-a).cross(c-a).length()>.000001)tris.push_back({a,b-a,c-a,(a+b+c)*(1.f/3)});
    }
    build(0,(int)tris.size());
    struct Job {V p,u,v,n;int x,y,w,h;};
    vector<Job> rects(jobs);read(rects.data(),jobs*sizeof(Job));
    vector<array<V,2>> verts(points);read(verts.data(),points*24);
    const int side=3072;
    vector<Color> texture(side*side),baked(points);
    atomic<int> next=0;
    cout<<tris.size()<<" triangles, "<<jobs<<" charts, "<<points<<" vertex probes"<<endl;
    auto worker=[&](){
        int id;
        while((id=next++)<int(jobs)){
            const auto &r=rects[id];
            int w=r.w-2,h=r.h-2;
            for(int y=0;y<h;y++)
                for(int x=0;x<w;x++){
                    int pix=(y+r.y+1)*side+r.x+x+1;
                    V p=r.p+r.u*((x+.06f)/(w-.88f))+r.v*((y+.06f)/(h-.88f));
                    texture[pix]=light(p,r.n,pix*24169u+87);
                }
            for(int y=-1;y<=h;y++)
                for(int x=-1;x<=w;x++)if(x==-1||x==w||y==-1||y==h)
                    texture[(y+r.y+1)*side+x+r.x+1]=texture[(clamp(y,0,h-1)+r.y+1)*side+clamp(x,0,w-1)+r.x+1];
        }
    };
    // The chart and vertex queues are independent, including their last index.
    atomic<int> index=0;
    auto process=[&](){
        for(;;){
            int j=index.fetch_add(128);
            if(j>=int(points))break;
            for(int k=j;k<min(j+128,int(points));k++)baked[k]=light(verts[k][0],verts[k][1],k*15727u+4583u);
        }
    };
    const int threads=6;
    vector<thread> pool;
    for(int i=0;i<threads;i++)pool.emplace_back(process);
    for(auto &t:pool)t.join();
    pool.clear();
    for(int i=0;i<threads;i++)pool.emplace_back(worker);
    for(auto &t:pool)t.join();
    ofstream dst(string(argv[1])+".out",ios::binary);
    dst.write((char*)texture.data(),texture.size()*4);
    dst.write((char*)baked.data(),baked.size()*4);
    return dst.good()?0:1;
}
