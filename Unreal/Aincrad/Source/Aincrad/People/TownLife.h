#pragma once
#include "People/Resident.h"
#include "People/TownDress.h"
namespace ain::people::town {
constexpr std::array<Local,8> castOrder{Local::Scout,Local::Potter,Local::Herbalist,Local::Orchard,
                                      Local::Warden,Local::Smith,Local::Bard,Local::Courier};
inline V mark(const Session& s,int index){
    // The witness is the saved actor. Its salvage route and inventory live in
    // Session. Market stalls keep their world marks. The courier is on dry
    // ground to the right of spawn, outside the straight approach to the boar.
    constexpr V market[]={{72.94,-4789,0},{68.7,-4788.4,0},{72.94,-4771.5,0},
                          {68.7,-4770.9,0},{72.1,-4754,0},{68.7,-4753.4,0}};
    if(index==7)return {2.4,2.8,0};
    if(index>0 && index<=6)return market[index-1]-origin;
    auto point=s.kept.witness;
    if(s.sim.water(point))point.x=std::max(point.x,-2.43);
    return point;
}
struct Life {
    using Finish=tailoring::Finish;
    using Form=renhands::Pose;
    const Cast& cast;
    Person& actor;
    const FaceBase& face;
    Local id;
    double time;
    bool fine;
    BodyPose b;
    double s;
    V root,rightward,front,up;
    tailoring::Cutter tool;
    const Finish dark{0x372326,.56f},wood{0x88482b,.61f},pale{0xe8cba0},gold{0xd2a05d,.32f,.73f},
                 bronze{0x885333,.41f,.61f},black{0x1e242e,.42f,.58f},silver{0xbecad5,.34f,.75f};
    double mood=.3,pulse=.0,observation=0.;
    Form forms[2]{Form::Sword,Form::Sword};
    float bend[2]{.26f,.26f};
    V eyepiece{},telescope{},stock{},headOfHammer{},strum{};
    Basis aim{},bench{};
    static constexpr double dieHeight=.133;
    bool working=false;
    Life(const Cast& c,Person& a,const FaceBase& source,Local role,const BodyPose& pose,double stamp,bool near,
         V ground={},double shopYaw=0.):
        cast(c),actor(a),face(source),id(role),time(stamp),fine(near),b(pose),s(b.scale),
        root(b.neck),rightward(b.chest.x),front(b.chest.y),up(b.chest.z),
        tool{actor.parts[Fabric],b,0,near,s}{
        bench=axes(shopYaw);
        stock=ground+bench.world({.054,.432,.828});
    }
    V offset(double x,double y,double z)const{return root+(rightward*x+front*y+up*z)*s;}
    V palm(int j)const{
        const auto& h=actor.fingers[j];
        return h.joints[0]*.16+(h.joints[5]+h.joints[17])*.42;
    }
    V pinch(int j)const{
        auto& h=actor.fingers[j];
        return (h.joints[4]+h.joints[8])*.5;
    }
    void reach(int j,V goal,V fingers,V palmNormal,Form form,float curl){
        // The prop can follow the solved wrist. Never extend the two bones
        // to force a wrist to a target outside the elbow's reachable annulus.
        auto a=b.shoulder[j],aa=b.elbow[j],end=b.wrist[j];
        const double upper=length(aa-a),fore=length(end-aa);
        auto dir=unit(goal-a);
        const double length0=std::clamp(length(goal-a),std::abs(upper-fore)+.025,upper+fore-.004);
        double along=(upper*upper-fore*fore+length0*length0)/(2*length0);
        V pole=rightward*(j?.6:-.6)-up-front*.35;
        auto transverse=unit(pole-dir*dot(pole,dir));
        if(length(transverse)<.7)transverse=unit(cross(dir,front));
        b.elbow[j]=a+dir*along+transverse*std::sqrt(std::max(0.,upper*upper-along*along));
        b.wrist[j]=a+dir*length0;
        auto strain=unit(b.wrist[j]-b.elbow[j]);
        const V requested=unit(fingers);
        double limit=std::acos(std::clamp(dot(requested,strain),-1.,1.));
        b.fingers[j]=limit>1.09?wear::rotate(strain,cross(strain,requested),1.09):requested;
        V normal=unit(palmNormal-b.fingers[j]*dot(palmNormal,b.fingers[j]));
        if(length(normal)<.5)normal=unit(cross(rightward,b.fingers[j]));
        if(length(normal)<.5)normal=unit(cross(front,b.fingers[j]));
        b.palm[j]=normal;forms[j]=form;bend[j]=curl;
    }
    void balance(){
        double swing=0.,lean=0.,tilt=0.,sideways=0.,head=0.,lift=0.;
        switch(id){
        case Local::Potter:swing=.153;tilt=.026;lean=.037*pulse;head=-.088;break;
        case Local::Courier:swing=-.084-.324*pulse;lean=.158*pulse;tilt=-.057;sideways=.012*pulse;break;
        case Local::Herbalist:swing=.301;tilt=-.042;head=-.355;lift=.107;break;
        case Local::Scout:
            observation=smooth((pulse-.089)/.29);
            swing=.112+.229*observation;
            head=-.113+observation*(.514+.187*std::sin(time*.67));
            lift=-.06+observation*(.14+.036*std::sin(time*.95));break;
        case Local::Smith:swing=.309*pulse-.099;lean=.203-.175*pulse;tilt=.064*pulse;lift=-.48+.092*pulse;head=.166;break;
        case Local::Orchard:swing=-.18;tilt=.081;sideways=-.025;lean=.039+.061*pulse;break;
        case Local::Warden:swing=-.11;lift=.029;break;
        case Local::Bard:swing=-.201;tilt=.077;head=-.211;lift=-.354+.071*std::sin(.74*time);break;
        }
        auto adjust=[&](V v){
            return wear::rotate(wear::rotate(wear::rotate(v,up,swing),rightward,-lean),front,tilt);
        };
        const V pivot=b.waist;
        const V shift=rightward*(sideways*s);
        auto position=[&](V q){return pivot+shift+adjust(q-pivot);};
        for(V* q:{&b.head,&b.eyes,&b.crown,&b.neck,&b.ribs})*q=position(*q);
        b.waist=b.waist+shift;b.hip=b.hip+shift*.62;
        for(int j:{0,1}){
            b.shoulder[j]=position(b.shoulder[j]);b.elbow[j]=position(b.elbow[j]);b.wrist[j]=position(b.wrist[j]);
        }
        b.chest={adjust(rightward),adjust(front),adjust(up)};
        if(id==Local::Smith||id==Local::Herbalist||id==Local::Bard||id==Local::Scout){
            const auto previous=b.skull;
            auto dir=[&](V v){return wear::rotate(wear::rotate(v,up,-head),previous.x,lift);};
            b.skull={dir(previous.x),dir(previous.y),dir(previous.z)};
            b.eyes=b.head+b.skull.world({0.,.061,.077})*s;
            b.crown=b.eyes+b.skull.world({0,-.06,.125})*faceScale(b);
        }
        root=b.neck;rightward=b.chest.x;front=b.chest.y;up=b.chest.z;
    }
    void act(Motion move){
        const double tau=2.*pi;
        const double speed=id==Local::Smith?.68:id==Local::Bard?.61:id==Local::Scout?.113:.201;
        pulse=.5-.5*std::cos(tau*speed*time+int(id)*.72);
        working=move==Motion::Carry||move==Motion::Walk;
        mood=.22+.21*pulse;
        if(working)return;
        balance();
        const auto center=offset(.0,.34+.073*pulse,-.258+.047*pulse);
        switch(id){
        case Local::Potter:
            for(int j:{0,1}){
                const double sign=j?1.:-1.;
                reach(j,center+rightward*((j?.075:.099)*sign)-front*.069+up*(j?-.011:.048),
                      unit(front-rightward*(sign*.51)),(j?up:up*.25)-rightward*(sign*.71),Form::Sword,j?.17f:.28f);
            }
            break;
        case Local::Courier:{
            reach(1,offset(.068,.393+.071*pulse,-.17+.041*pulse),front-up*.27,-rightward+up*.51,Form::Pinch,1.);
            reach(0,offset(-.085,.129,-.142),up*.63+front,-front+rightward,Form::Staff,.68f);
            mood=.53+.47*pulse;
            break;
        }
        case Local::Herbalist:
            reach(0,offset(-.201,.228,.015+.067*pulse),up+front*.55,rightward,Form::Pinch,1.);
            reach(1,offset(.12,.237,-.219),front+up*.6,-rightward,Form::Staff,.78f);
            break;
        case Local::Scout:{
            V lowered=unit(front+rightward*.42-up*.41);
            aim=tailoring::orient(unit(tailoring::between(lowered,b.skull.y,observation)),b.skull.x);
            V lens=b.eyes+b.skull.x*(.034*faceScale(b))+b.skull.y*.016;
            eyepiece=tailoring::between(offset(.018,.174,-.064),lens,observation);
            telescope=eyepiece+aim.z*(.111*s);
            reach(1,telescope+rightward*.048-up*.092,up+.28*front,-rightward,Form::Staff,.79f);
            reach(0,telescope+aim.z*.063-rightward*.066-up*.067,rightward+up*.22,up,Form::Sword,.48f);
            break;
        }
        case Local::Orchard:
            reach(1,offset(.067,.361+.08*pulse,-.203+.091*pulse),front+up*.21,up,Form::Sword,.235f);
            reach(0,offset(-.167,.123,-.292),-up+rightward*.44,-front,Form::Sword,.19f);
            mood=.61+.35*pulse;
            break;
        case Local::Smith:
            headOfHammer=stock+Z*((dieHeight+.079)*s+.293*smooth(pulse))-
                bench.y*(.067*pulse)+bench.x*(.057*pulse);
            reach(1,headOfHammer+bench.x*.048-bench.y*.242-Z*.022,
                bench.y+Z*.17,-bench.x,Form::Staff,.87f);
            reach(0,stock-bench.x*.268-bench.y*.17+Z*.191,
                bench.y+bench.x*.73,Z,Form::Staff,.81f);
            break;
        case Local::Warden:
            reach(0,offset(-.096,.198,-.293),front+rightward*.22,rightward,Form::Staff,.83f);
            reach(1,offset(.151,.143,-.221),-rightward+.32*up,-front,Form::Sword,.41f);
            mood=.06;
            break;
        case Local::Bard:
            reach(0,offset(-.293-.039*pulse,.208,-.113+.014*pulse),front+up*.68,rightward,Form::Staff,.80f);
            strum=up*(s*.039*std::sin(time*5.84));
            reach(1,offset(.129,.292,-.244)+strum,front-rightward-up*.42,-front,Form::Pinch,.91f);
            mood=.21;
            break;
        }
    }
    void hands(){
        auto& dest=actor.parts[Fabric];
        for(int j:{0,1}){
            const double scale0=lady(id)?.854:.934;
            auto joints=cast.arms[j].script(forms[j],Cast::source(b.wrist[j]),Cast::source(b.fingers[j]),
                                            Cast::source(b.palm[j]),bend[j]);
            auto scalePoint=[&](V a){return b.wrist[j]+(a-b.wrist[j])*scale0;};
            auto& finger=actor.fingers[j];finger={};finger.valid=finger.hasJoints=true;
            for(int k=0;k<21;++k)finger.joints[k]=scalePoint(Cast::game(joints[k]));
            finger.grasp.p=pinch(j);finger.tip=finger.joints[8];
            if(!fine){
                // At the distant tier the prop still follows all 21 samples,
                // but the dense skin is replaced by the articulated silhouette.
                auto& bones=finger.joints;
                const auto finish=Finish{style(id).skin,.64f};
                auto breadth=unit(bones[5]-bones[17]);
                Basis hand=tailoring::orient(b.fingers[j],breadth);
                tool.pad(palm(j)-b.fingers[j]*.02,hand,.041,.021,.055,finish,.67,9);
                tool.rod(bones[0],b.wrist[j]+(b.elbow[j]-b.wrist[j])*.136,.023,finish);
                for(int k:{1,5,9,13,17})for(int digit=0;digit<3;++digit)
                    tool.rod(bones[k+digit],bones[k+digit+1],k==1?.011:.0096-.00085*digit,finish);
                continue;
            }
            auto start=dest.vertices.size();
            cast.palmMesh(dest,j,joints,b.elbow[j]);
            for(size_t k=start;k<dest.vertices.size();++k){
                auto& v=dest.vertices[k];
                v.position=scalePoint(v.position);
                // Resident hands retain the skinned finger normals and match
                // their own painted complexion, including market shade.
                v.color=style(id).skin;v.rough=.57f;v.u=v.v=0.;
            }
        }
    }
    void lathe(V point,Basis basis,int count,std::initializer_list<std::array<double,2>> rings,Finish surface){
        for(auto h=rings.begin();h+1<rings.end();++h){
            const auto& l=*h;const auto& r=*(h+1);
            tool.cut(count,1,surface,[&](double u,double t){
                double w=l[0]+(r[0]-l[0])*t,z=l[1]+(r[1]-l[1])*t;
                return point+basis.world({w*std::cos(u*2*pi),w*std::sin(u*2*pi),z})*s;
            });
        }
    }
    void ceramic(){
        const V c=palm(1)+front*.028-rightward*.035+up*.011;
        const Finish clay{0xcc8656,.49f},glaze{0x223b79,.237f,.1f};
        const int n=fine?40:20;
        lathe(c,b.chest,n,{{.001,.0},{.048,.0},{.052,.009},{.049,.014},{.076,.038},{.084,.067},
                 {.083,.09},{.073,.113},{.057,.122},{.058,.135}},clay);
        lathe(c,b.chest,n,{{.058,.134},{.064,.135},{.064,.141},{.057,.142},{.051,.137},{.05,.112},{.066,.095},{.01,.065}},glaze);
        lathe(c,b.chest,n,{{.064,.138},{.065,.139},{.064,.141}},gold);
        for(int i=0;i<14;++i){
            double a=2*pi*i/14;
            auto ray=[&](double angle,double h,double r){return c+b.chest.world({r*std::sin(angle),r*std::cos(angle),h})*s;};
            tool.rod(ray(a,.118,.068),ray(a+.062,.10,.083),.002,glaze);
            tool.rod(ray(a+.062,.10,.083),ray(a+.15,.075,.085),.0022,glaze);
            tool.pad(ray(a+.126,.096,.084),b.chest,.0042,.0034,.007,glaze);
        }
    }
    void apple(){
        const V c=palm(1)+front*.023+up*.051;
        const auto skin=Finish{0xb52120,.32f};
        tool.cut(fine?30:16,fine?21:11,skin,[&](double u,double t){
            double a=2.*pi*u,phi=pi*(t-.5),x=std::cos(phi),z=std::sin(phi);
            double r=.053*x*(1.+.064*z+.027*std::sin(5*a)*std::abs(z));
            return c+b.chest.world({r*std::cos(a),r*std::sin(a),.052*z-.011*std::pow(z,7)})*s;
        });
        tool.rod(c+up*.039,c+up*.064-rightward*.009,.0024,wood);
        tool.pad(c+up*.056+rightward*.011,b.chest,.022,.008,.005,{0x617e41},1.2);
    }
    void post(){
        const Basis f=axes(std::atan2(front.x,front.y)+.035,-.221,.14*std::sin(time));
        const V paper=pinch(1)+f.x*.063-f.z*.024;
        tool.pad(paper,f,.095,.006,.065,{0xe8c797},.17,16);
        for(double side:{1.,-1.})tool.rod(paper+f.world({side*.091,.006,.054}),paper+f.y*.009-f.z*.013,.0018,{0x9a683d});
        tool.pad(paper+f.y*.009-f.z*.012,f,.018,.006,.017,{0xb12521,.34f},.89,14);
        tool.pad(paper+f.y*.015-f.z*.012,f,.009,.003,.009,gold,.54,8);
    }
    void herbs(){
        const V bottle=pinch(0)-up*.025;
        lathe(bottle,b.chest,16,{{.013,.009},{.014,-.015},{.031,-.031},{.037,-.046},{.033,-.069},
              {.022,-.076},{.003,-.077}},Finish{0x8bdac2,.29f,.16f});
        lathe(bottle,b.chest,16,{{.011,.024},{.013,.024},{.013,.012},{.017,.008}},wood);
        lathe(bottle,b.chest,16,{{.016,.009},{.017,.003}},gold);
        tool.pad(bottle+front*.032-up*.049,b.chest,.011,.005,.013,pale,.51);
        V start=palm(1)-rightward*.017;
        for(int j=-1;j<=1;++j){
            V end=start+up*(.213-.038*std::abs(j))+rightward*(.042*j);
            tool.rod(start-up*.039,end,.0021,{0x618148});
            for(int k=0;k<8;++k){
                double u=2.399*k;
                V q=end-up*(k*.0081)+rightward*(.008*std::sin(u))+front*(.009*std::cos(u));
                tool.pad(q,b.chest,.007,.006,.009,{k%2?0xb49cd2u:0x805999u});
                if(k%3==1)tool.pad(q-up*.077,b.chest,.016,.004,.01,{0x5b844a});
            }
        }
    }
    void optics(){
        const V tube=telescope;
        lathe(tube,aim,20,{{.012,-.111},{.023,-.108},{.021,-.097},{.021,-.041},
            {.026,-.036},{.028,.036},{.034,.041},{.036,.12},{.001,.12}},bronze);
        for(double z:{-.106,-.039,.037,.115}){
            double r=z<-.09?.024:z<0?.029:.038;
            lathe(tube,aim,20,{{r,z-.006},{r+.001,z+.004}},gold);
        }
        lathe(tube,aim,20,{{.033,.121},{.02,.126},{.0001,.127}},{0x24465e,.26f,.48f});
    }
    void forge(){
        const V grip=palm(1)-rightward*.021,handle=unit(headOfHammer-grip);
        tool.rod(headOfHammer-handle*.341,headOfHammer,.015,wood);
        tool.pad(headOfHammer,bench,.042,.042,.076,black,.27,12);
        tool.pad(headOfHammer-Z*(.068*s),bench,.044,.041,.011,silver,.32);
        tool.rod(stock-Z*.828,stock-Z*.064,.139,wood);
        tool.pad(stock,bench,.128,.097,.084,black,.53);
        tool.pad(stock+Z*(.09*s),bench,.214,.107,.026,silver,.29);
        tool.pad(stock+Z*(.125*s),bench,.126,.031,.008,{0xde6b26,.35f,.44f},.42);
        auto hinge=stock-bench.x*.141-bench.y*.051+Z*(.144*s);
        for(int k:{-1,1}){
            V start=palm(0)+Z*.017+bench.y*(k*.011);
            V q=stock+Z*(.125*s)-bench.x*.073-bench.y*(k*.031);
            tool.rod(start,hinge,.006,black);tool.rod(hinge,q,.005,black);
        }
        tool.pad(hinge,bench,.012,.012,.009,bronze);
        if(pulse<.056){
            double t=1.-smooth(pulse/.056);
            for(int j=0;j<8;++j){
                double a=j*2.399;
                V dir=unit(V{std::cos(a),std::sin(a),.18+.14*j});
                V q=stock+Z*(.133*s)+dir*(.027+.064*(1.-t));
                tool.rod(q,q+dir*(.012*t),.00095,{0xffd464,.046f});
            }
        }
    }
    void instrument(){
        const auto neckEnd=palm(0)-front*.042+rightward*.012;
        // The lute is braced by the torso. The picking fingers cross its
        // strings, rather than dragging the soundboard with every downbeat.
        const auto body=pinch(1)-front*.053+rightward*.057-up*.021-strum;
        const V axis=unit(neckEnd-body);
        Basis base=tailoring::orient(axis,up);
        if(dot(base.y,front)<0){base.x=-base.x;base.y=-base.y;}
        auto B=[&](double x,double y,double z){return body+base.world({x,y,z});};
        auto shell=[&](double a,double h,double air){
            double f=.94-.206*std::sin(a)+.102*std::cos(2.*a);
            return B(std::cos(a)*(.148*f+air),h,.182*std::sin(a));
        };
        int n=fine?48:24;
        tool.cut(n,11,{0x71341f,.54f},[&](double u,double v){
            V plate=shell(u*2*pi,.041,0.);
            return tailoring::between(body-front*.088,plate,std::sin(v*pi*.5))+base.y*(.015*std::sin(v*2*pi));
        });
        tool.cut(n,8,{0xc5924d,.58f},[&](double u,double v){
            double q=2*pi*u;V edge=shell(q,.066,0.);
            return tailoring::between(B(0,.072,0),edge,.0005+.9995*v);
        });
        tool.cut(n,4,wood,[&](double u,double v){return shell(u*2*pi,.039+.028*v,.001);});
        for(int j=0;j<n;++j)tool.rod(shell(2*pi*j/n,.067,0.),shell(2*pi*(j+1)/n,.067,0.),.0026,gold);
        tool.pad(B(0,.074,.034),base,.04,.005,.04,dark,1.,14);
        const double reach0=length(neckEnd-body);
        tool.pad(B(0,.036,.5*reach0+.102),base,.027,.019,.5*reach0-.013,wood,.22);
        tool.pad(B(0,.045,reach0+.126),base,.043,.026,.055,bronze,.45);
        tool.pad(B(0,.076,-.076),base,.058,.01,.013,dark,.27);
        for(int j=-2;j<=2;++j)tool.rod(B(.0105*j,.085,-.074),B(.0075*j,.079,reach0+.113),.00126,
            j%2?gold:Finish{0xeae2c4,.37f,.56f});
        for(int j=0;j<7;++j)tool.rod(B(-.029,.056,.194+j*.025),B(.029,.056,.194+j*.025),.0018,gold);
        for(double sign:{-1.,1.})for(int k=0;k<3;++k)
            tool.pad(B(sign*.042,.046,reach0+.092+k*.026),base,.013,.01,.008,gold,.48);
    }
    void command(){
        const auto h=palm(0)+rightward*.021+front*.002;
        const auto point=h+unit(-up+front*.22)*.78;
        if(!fine){
            tool.rod(h,point,.018,black);
            tool.rod(h+up*.096,h-up*.08,.015,wood);
            tool.rod(h-up*.074+rightward*.105,h-up*.074-rightward*.105,.009,silver);
            tool.pad(h+up*.106,b.chest,.019,.019,.021,bronze);
            return;
        }
        Weapon sword;sword.tool=Tool::Sword;sword.side=0;sword.state=Weapon::State::Sheathed;
        sword.center=h;sword.axis=unit(point-h);sword.across=rightward;
        Model prop;drawWeapon(prop,sword);
        auto& dest=tool.mesh;
        for(const auto& part:prop.w.parts)for(const auto& tri:part.tris){
            auto color=pigment(int(tri.tone));
            auto byte=[](double x){return uint32_t(std::sqrt(sat(x))*255.);};
            auto rgb=(byte(color.r)<<16)+(byte(color.g)<<8)+byte(color.b);
            V n=unit(cross(tri.b-tri.a,tri.c-tri.a));
            auto start=uint32_t(dest.vertices.size());
            for(V v:{tri.a,tri.b,tri.c})dest.add({h+(v-h)*.91,n,0,0,rgb,.38f,float(color.metal)});
            dest.tri(start,start+1,start+2);
        }
    }
    void play(Motion action,V look){
        actor.clear();
        act(action);actor.pose=b;
        auto& mesh=actor.parts[Fabric];
        Costume(mesh,b,id,time,fine).make();hands();
        if(!working){
            if(id==Local::Scout)look=tailoring::between(look,eyepiece+b.skull.y*9.,observation);
            else if(id==Local::Smith)look=stock+Z*.133;
            else if(id==Local::Bard)look=pinch(1);
            else if(id==Local::Herbalist)look=pinch(0)-up*.046;
            else if(id==Local::Potter && pulse<.375)look=(palm(0)+palm(1))*.5+up*.058;
        }
        face.apply(mesh,id,b,time,mood,look,observation);
        Coiffure(mesh,b,id,time,fine).make();
        if(working)return;
        switch(id){
        case Local::Potter:ceramic();break;
        case Local::Courier:post();break;
        case Local::Herbalist:herbs();break;
        case Local::Scout:optics();break;
        case Local::Smith:forge();break;
        case Local::Orchard:apple();break;
        case Local::Warden:command();break;
        case Local::Bard:instrument();break;
        }
    }
};
inline void perform(const Cast& cast,Person& person,const FaceBase& face,Local id,V foot,double yaw,
                    double stamp,double time,Motion move,V look,bool detailed){
    auto p=cast.clips.sample(move,std::fmod(stamp/cast.clips.duration(move),1.),foot,yaw,height(id),false);
    stature(p,id,yaw,time);
    Life(cast,person,face,id,p,time,detailed,foot,yaw).play(move,look);
}
} // namespace ain::people::town
