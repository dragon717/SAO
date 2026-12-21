#include "Draw.h"
namespace ain::play {
double noise(unsigned i){
    i^=i>>16;i*=0x7feb352du;i^=i>>15;i*=0x846ca68bu;i^=i>>16;
    return (i&0xffffffu)/16777216.;
}
void Model::line(V a,V b,double rad,double end,double color,int n){
    V v=unit(b-a);
    if(length(v)<.8)return;
    V u=unit(cross(v,std::abs(v.z)<.93?Z:Y)),s=cross(v,u);
    for(int j=0;j<n;j++){
        auto ring=[&](int i){double t=2*pi*i/n;return u*std::cos(t)+s*std::sin(t);};
        V d=ring(j),e=ring(j+1);
        quad(a+d*rad,a+e*rad,b+e*end,b+d*end,color);
        tri(a,a+e*rad,a+d*rad,color);tri(b,b+d*end,b+e*end,color);
    }
}
void Model::ball(V p,V size,double color,int n,int rings,Basis frame){
    auto q=[&](int i,int j){
        double a=i*2*pi/n,b=pi*(j/double(rings)-.5);
        return p+frame.world({size.x*std::cos(a)*std::cos(b),size.y*std::sin(a)*std::cos(b),size.z*std::sin(b)});
    };
    for(int j=0;j<rings;j++)for(int i=0;i<n;i++)
        quad(q(i,j),q(i+1,j),q(i+1,j+1),q(i,j+1),color);
}
void Model::box(Pose c,V h,double color,V cut,double shift,double edge){
    const V vertices[]={{-h.x,-h.y,-h.z},{h.x,-h.y,-h.z},{h.x,h.y,-h.z},{-h.x,h.y,-h.z},
                        {-h.x,-h.y,h.z},{h.x,-h.y,h.z},{h.x,h.y,h.z},{-h.x,h.y,h.z}};
    constexpr int f[6][4]={{3,2,1,0},{4,5,6,7},{0,1,5,4},{1,2,6,5},{2,3,7,6},{3,0,4,7}};
    V cap[12];int points=0;
    for(const auto& face:f){
        V v[8];int count=0;
        for(int j=0;j<4;j++){
            V a=vertices[face[j]],b=vertices[face[(j+1)%4]];
            double da=dot(cut,a)-shift,db=dot(cut,b)-shift;
            if(da<=0)v[count++]=a;
            if((da>0)!=(db>0)){
                V p=a+(b-a)*(da/(da-db));
                v[count++]=p;
                bool different=true;
                for(int i=0;i<points;i++)if(length(cap[i]-p)<1e-7)different=false;
                if(different && points<12)cap[points++]=p;
            }
        }
        for(int j=2;j<count;j++)tri(c.at(v[0]),c.at(v[j-1]),c.at(v[j]),color);
    }
    if(points<3)return;
    V center{};
    for(int i=0;i<points;i++)center=center+cap[i];
    center=center/points;
    V u=unit(cap[0]-center),v=cross(cut,u);
    auto angle=[&](V p){return std::atan2(dot(v,p-center),dot(u,p-center));};
    std::sort(cap,cap+points,[&](V a,V b){return angle(a)<angle(b);});
    for(int i=0;i<points;i++)tri(c.at(center),c.at(cap[i]),c.at(cap[(i+1)%points]),edge>0?edge:color);
}
void Model::band(V c,V x,V y,double r,double width,double color,int n,double from,double to){
    for(int i=0;i<n;i++){
        auto d=[&](double t){return x*std::cos(t)+y*std::sin(t);};
        V a=d(from+(to-from)*i/n),b=d(from+(to-from)*(i+1)/n);
        quad(c+a*r,c+a*(r+width),c+b*(r+width),c+b*r,color);
    }
}
Pigment pigment(int id){
    // Linear base colour, metallic response and emissive scale. The offline
    // renderer consumes this exact table via a constant buffer.
    static constexpr Pigment palette[]={
        {.79,.76,.669,0,0},{.336,.27,.22,0,0},{.716,.588,.401,0,0},{.118,.153,.193,.7,0},
        {.152,.158,.158,0,0},{.21,.367,.089,0,0},{.58,.473,.34,0,0},{.463,.213,.077,0,0},
        {.57,.413,.213,0,0},{.084,.123,.151,.51,0},{.47,.116,.073,0,0},{.91,.51,.144,.79,0},
        {.033,.712,1.,.17,1.32},{1.,.64,.28,0,2.49},{.083,.265,.056,0,0},{.055,.326,.414,.5,0},
        {.071,.091,.112,.61,0},{.54,.057,.043,.13,0},{.853,.586,.202,.69,0},{.452,.663,.886,0,.42},
        {.074,.198,.29,0,0},{.357,.311,.263,0,0},{.402,.478,.57,0,0},{.49,.354,.205,.71,0},
        {.748,.143,.051,0,0},{.08,.127,.161,.21,0},{.206,.357,.081,0,0},{.422,.271,.117,.62,0},
        {.088,.264,.058,0,0},{.176,.51,.142,0,0},{.246,.127,.064,0,0},{.076,.766,1.,0,1.83},
        {.189,.119,.084,0,0},{.039,.026,.022,0,0},{.071,.037,.029,0,0},{.851,.652,.41,0,0},
        {.005,.004,.003,.18,0},{.702,.026,.019,.063,0},{.971,.754,.397,0,.053},{.034,.051,.076,0,0},
        {.664,.394,.245,0,0},{.498,.647,.715,.87,0},{.22,.082,.034,.02,0},{.542,.307,.086,.78,0},
        {1.,.134,.017,0,3.73},{1.,.425,.03,0,5.1},{1.,.83,.44,0,4.79},{.167,.773,.96,.28,.34},
        {.467,.939,1.,.12,2.21},{.037,.425,.835,.27,.49},{.466,.104,.899,.41,1.9},{.225,.832,.046,0,.47},
        {.547,.059,.011,0,.82},{.048,.037,.034,0,0},{.373,.281,.141,0,0},{.051,.212,.031,0,0},
        {.283,.398,.046,0,0},{.938,.46,.021,0,.16},{.822,.834,.714,0,.07},{.221,.48,.058,0,0},
        {.03,.023,.021,0,0},{.687,.736,.783,.85,0},{.322,.397,.47,0,0},{.027,.133,.174,.51,0},
        {1.,.421,.044,0,.29},{.72,.961,1.,0,1.13},{.134,.242,.318,.03,0},{.019,.023,.033,.25,0},
        {.183,.087,.045,0,0},{.734,.413,.174,0,0},{.931,.177,.32,0,.22},{.433,.061,.051,.02,0},
        {.581,.132,.062,0,0},{.017,.063,.094,.16,0},{.311,.783,.781,.34,.51},{1.,.378,.076,0,.91},
        {.31,.857,.999,0,1.61},{.366,.421,.156,0,0},{.683,.586,.165,0,0},{.032,.035,.052,0,0},
        {.884,.751,.48,.07,0},{1.,.015,.039,.11,1.06},
        {.438,.66,.737,.05,.15},{.578,.714,.81,.03,.19},{.215,.346,.404,.11,.04},{.328,.396,.466,0,.17}
    };
    static_assert(int(sizeof(palette)/sizeof(palette[0]))==dye::Condensation+1);
    return palette[std::clamp(id,0,int(dye::Condensation))];
}
} // namespace ain::play
