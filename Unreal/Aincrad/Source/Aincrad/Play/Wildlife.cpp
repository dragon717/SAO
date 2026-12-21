#include "Pelt.h"
#include "CutSurface.h"
namespace ain::play {
namespace {
using namespace dye;
constexpr double tau=2*pi;
void coat(Model& g,const PigFrame& b,const Boar& animal){
    const double wash=animal.wet>.01?.79:1.;
    const int warm=animal.frozen>.01?Ice:(animal.flash>.106&&animal.reaction<=0?Velvet:Hide);
    const int dark=animal.frozen>.01?Dew:Mane;
    constexpr int N=cut::Around,K=cut::RingCount;
    std::array<cut::Trace,4> paths={cut::Trace(animal.marks[0]),cut::Trace(animal.marks[1]),
                                    cut::Trace(animal.marks[2]),cut::Trace(animal.marks[3])};
    auto clearance=[&](double y,double phi){
        double result=1.;
        for(int k=0;k<4;k++){
            if(animal.marks[k].extent>0 && std::abs(y-paths[k].y)<paths[k].dy+.06)
                result=std::min(result,paths[k].clearance(y,phi));
        }
        return result;
    };
    auto shell=[&](double y,double phi){return peltPosition(b,-.754+y*1.806,phi);};
    std::array<std::array<V,N>,K+1> rings;
    for(int j=0;j<=K;j++)for(int k=0;k<N;k++)
        rings[j][k]=shell(double(j)/K,tau*k/N);
    for(int i=0;i<K;i++)for(int j=0;j<N;j++){
        V p=rings[i][j],q=rings[i+1][j],r=rings[i+1][(j+1)%N],s=rings[i][(j+1)%N];
        unsigned seed=(i*N+j)*341u;
        double f=(i+.5)/K;double theta=(j+.5)*tau/N;
        if(b.age>0 && noise(seed+17)<b.age)continue;
        const double top=std::sin(theta);
        const double under=smooth((.27-top)*1.22);
        double ash=.46+.048*top+.019*std::cos(32*f+theta)-under*.083;
        // Dark saddle, silver cheeks and a short, close coat on the bridge.
        double bridge=smooth((f-.774)*10.);
        ash+=.050*smooth((f-.62)*11.)*(1.-bridge)*(1.-top*top)-.068*bridge-.144*smooth((top-.64)*3.);
        g.quad(p,q,r,s,shade(warm,ash*wash));
        if(f>.973)continue;
        V outward=unit(cross(q-p,s-p));
        V east=unit(q-p);
        double crest=std::pow(std::max(0.,top),5.)*smooth((.78-f)/.18)*smooth((f-.11)/.24);
        double cheek=smooth((f-.678)*12.)*smooth((.888-f)*13.);
        int count=f<.82?8:5;
        // Keep the crest and silhouette. Each distant tuft stands in for a
        // group of subpixel strands; use deterministic selection (no flicker).
        double lod=smooth((b.coatRange-2.2)/5.1);
        double density=1.-lod*(.89-.27*crest);
        count=std::max(1,int(count*density+noise(seed+1349)));
        double fall=(1.-top*top)*(.91+.26*cheek+.19*std::sin(32*f+theta*3.))*(1.-.78*bridge);
        bool nearMark=animal.wounds>0 && clearance(-.754+f*1.806,theta)<.09;
        for(int k=0;k<count;k++){
            unsigned key=seed+151*k;
            double u=noise(key+121),v=noise(key+237);
            double distance=nearMark?clearance(-.754+(i+u)*1.806/K,(j+v)*tau/N):1.;
            if(distance<.002)continue;
            V at=u>=v?p*(1-u)+q*(u-v)+r*v:p*(1-v)+r*u+s*(v-u);
            double thick=(.0008+.0023*noise(key+16))*(1.-.62*bridge)*(.76+crest*.45)*(1.+1.7*lod);
            V brush=unit(outward*(.25+.59*crest-.19*bridge)-east*(.646+.29*noise(key+115))-
                         Z*(fall+.16*noise(key+46)) + b.rightSide*((noise(key+8)-.5)*.23));
            double lengthOf=(.027+.059*noise(key+3)+crest*.046+cheek*.016)*(f>.813?.56:1.);
            if(f>.73 && top>.18)lengthOf*=.61;
            if(f>.73 && top<-.11)lengthOf*=.75;
            if(f<.26 && top<0.)lengthOf*=1.44;
            if(top<-.28)lengthOf*=.69;
            lengthOf*=.17+.83*smooth(distance/.042);
            V across=unit(cross(brush,outward));
            V tip=at+brush*lengthOf+outward*(.006-.004*bridge);
            V mid=at+brush*(lengthOf*.51)+outward*(.01-.007*bridge);
            double n=noise(key+51);
            double color=n<.17-.13*bridge?shade(dark,.64+.22*noise(key+59)):shade(warm,ash*(.75+.42*noise(key+113))*wash);
            if(n>.93-.055*cheek && top>-.4)color=shade(BarkFace,.68);
            g.tri(at-across*thick,mid+across*thick,at+across*thick,color);
            g.tri(at-across*thick,mid-across*(.51*thick),mid+across*thick,color);
            g.tri(mid-across*(.51*thick),tip,mid+across*thick,color);
        }
    }
}
void skull(Model& g,const PigFrame& b){
    auto point=[&](double x,double y,double z){return headSite(b,x,y,z);};
    const Basis body=b.sideFrame().combine(axes(b.rig.glance,-.26+b.rig.nod,-.017));
    V snout=point(0,1.043,.328);
    // The upper rim projects past the flexible lower lip.
    g.ball(snout,{.079+.005*b.rig.inhale,.026,.058+.003*b.rig.inhale},shade(Nose,.56),21,11,body);

    g.ball(point(0,.871,.302),{.094,.114,.046},shade(Hide,.54),19,8,body);
    for(int sign:{-1,1}){
        V outward=b.rightSide*sign;
        V disk=point(sign*.033,1.065,.333);
        Basis nostril=body.combine(axes(sign*.135,0,sign*.28));
        g.ball(disk,{.014+.004*b.rig.inhale,.007,.021+.003*b.rig.inhale},shade(Pupil,.35),13,8,nostril);
        g.band(disk+body.y*.004,nostril.x,nostril.z*1.37,.016+.004*b.rig.inhale,.0024,shade(Nose,.73),16,-.43,pi+.43);
        // Deep-set eyes on the lateral socket. The brow follows the skull
        // with a furred upper eyelid rather than a floating sphere.
        V socket=point(.154*sign,.662,.551);
        Basis plane=b.sideFrame().combine(axes(b.rig.glance+sign*1.13,.09+b.rig.nod));
        g.ball(socket,{.038,.015,.019},shade(Mane,.42),13,6,plane);
        g.ball(socket+plane.y*.008,{.024,.014,.012},shade(Pupil,.77),13,6,plane);
        g.ball(socket+plane.y*.019,{.010,.004,.009},shade(Leather,.40),12,6,plane);
        g.ball(socket+plane.y*.022,{.007,.002,.007},shade(Pupil,.76),10,6,plane);
        g.ball(socket+plane.y*.024+plane.z*.003+plane.x*.002,{.0016,.001,.0016},shade(Petal,.91),6,4,plane);
        // Taper the eyelids into the temple on both sides.
        for(int lid:{-1,1}){
            auto fold=[&](double t){
                double arch=1.-t*t;
                return socket+plane.world({sign*.035*t,.007+.012*arch,
                    .004*t+lid*(.002+.009*arch)});
            };
            for(int j=0;j<10;j++){
                double t=j*.2-1;
                g.line(fold(t),fold(t+.2),.004,.004,shade(lid>0?Hide:Nose,.41),5);
            }
        }
        for(int k=0;k<48;k++){
            double t=noise(17*k+8);
            V root=socket+plane.world({sign*(.041*t-.022),.012+.004*noise(k*73),
                .014+.006*noise(k*37)-.009*t});
            V end=root+outward*.012-b.advance*(.021+.018*noise(31*k))+Z*(.004+.009*noise(k*13));
            g.tri(root-Z*.0017,end,root+Z*.0017,shade(k%4?Hide:Mane,.49));
        }
        V earRoot=point(sign*.143,.5,.683);
        double twitch=(sign<0?.147*b.rig.earTurn:0.)+.069*b.rig.ears*sign+.016*std::sin(b.clock*1.56+sign)+.046*std::pow(std::abs(std::cos(b.clock*2.8+sign*.4)),19.);
        V tip=point(sign*(.279+.31*twitch),.421-twitch,.875-.37*std::abs(twitch)+.022*std::sin(b.clock*.85));
        V inside=point(sign*.096,.565,.741);
        V outside=point(sign*.239,.452,.651);
        V innerBowl=earRoot+outward*.042-b.advance*.029+Z*.065;
        // Deepest part of the auricle and a soft, hairy fold at the base.
        V baseFold=earRoot+outward*.041+b.advance*.014+Z*.002;
        for(int h=0;h<138;h++){
            double t=noise(h*83+3),f=noise(h*117+5);
            V root=(inside*(1-t)+outside*t)*(1-f)+baseFold*f;
            V end=root+outward*(.009+.017*t)+Z*(.012+.032*noise(h*59))-b.advance*.015;
            g.tri(root-b.advance*.002,end,root+b.advance*.002,shade(h%4?Hide:Mane,.44+.15*t));
        }
        auto rim=[&](int i){
            double a=i/12.;double f=a*2.;
            if(a>.5){f=(1-a)*2.;return outside*(1-f)+tip*f+outward*(.032*std::sin(f*pi));}
            return inside*(1-f)+tip*f-outward*(.026*std::sin(f*pi));
        };
        for(int i=0;i<12;i++){
            V u=rim(i),v=rim(i+1);
            V a=u*.69+innerBowl*.31+b.advance*.011;
            V c=v*.69+innerBowl*.31+b.advance*.011;
            g.quad(u,a,c,v,shade(Hide,.39+.09*std::sin(i*.57)));
            g.tri(a,innerBowl,c,shade(i>4?Mane:Nose,.46));
            g.tri(v,innerBowl-b.advance*.047,u,shade(Hide,.57));
            g.line(u,v,.005,.004,shade(Hide,.52),5);
            for(int j=0;j<15;j++){
                V base=u+(v-u)*(j/15.);
                V guard=base*.68+innerBowl*.32+b.advance*.014;
                g.tri(guard-Z*.002,guard+outward*.016+b.advance*.008+Z*(.019+.022*noise(i*45+j)),
                      guard+Z*.002,shade(j%5?Hide:Mane,.48));
                g.tri(base+Z*.003,base+outward*.011-b.advance*.013+Z*(.006+.014*noise(71*i+j)),
                      base-Z*.002,shade(j%3==0?BarkFace:Mane,.68));
            }
        }
        g.tri(outside,innerBowl,baseFold,shade(Mane,.46));
        g.tri(baseFold,innerBowl,inside,shade(Hide,.39));
        g.tri(inside,innerBowl-b.advance*.047,outside,shade(Hide,.51));
        V jaw=point(sign*.071,1.012,.292);
        for(int i=1;i<=9;i++){
            double f=i/9.;
            V next=point(sign*(.07+.068*f),1.012-.256*f,.292+.047*f-.0157*std::sin(f*pi));
            g.line(jaw,next,.0049,.0052,shade(Mane,.36),5);jaw=next;
        }
        V tooth=point(sign*.101,.869,.293);
        g.line(point(sign*.083,.935,.302),point(sign*.114,.839,.312),.007,.013,shade(Nose,.43),8);
        for(int i=0;i<11;i++){
            double f=(i+1)/11.;
            V tipOf=point(sign*(.101+.046*std::sin(f*2.01)),.869+.018*f-.056*f*f,.293+.099*f);
            g.line(tooth,tipOf,.0158*(1.-i/11.),.0158*(1.-f),shade(Teeth,.32+.41*f),7);
            tooth=tipOf;
        }
        for(int i=0;i<15;i++){
            double t=noise(i*91+8);
            V start=point(sign*(.078+.059*t),.976-.179*t,.327+.042*noise(i*11));
            g.line(start,start+outward*.031-b.advance*.07-Z*(.044*noise(97*i)),.0013,0.,shade(i%2?Hide:Grain,.57),3);
        }
    }
}
void limbs(Model& g,const PigFrame& b){
    Basis body=b.sideFrame();
    for(int front:{-1,1})for(int side:{-1,1}){
        const FootPose& foot=b.rig.legs[(front>0?2:0)+(side>0?1:0)];
        V root=b.position(foot.hip);
        V elbow=b.position(foot.elbow);
        V knee=b.position(foot.joint);
        V ankle=b.position(foot.pastern);
        V tip=b.position(foot.toe);
        V rightDir=body.x,fore=body.y;
        double size=front>0?.152:.149;
        // The muscle follows the upper segment, hock folds backwards in swing.
        V upper=(root+elbow)*.5;
        // Blend the outside of the thigh into overlapping downward guard hairs.
        Basis muscle=body.combine(axes(0,-std::atan2(dot(elbow-root,fore),std::max(.11,root.z-elbow.z))*.53));
        // A tapered thigh continues into the flank. Use the same section for
        // hair roots so the coat follows expansion under load.
        auto surface=[&](double h,double az){
            double w=std::sqrt(std::max(0.,1.-h*h))*(.89+.17*h+.063*foot.load);
            // Sink the proximal end under the moving hip instead of exposing
            // the upper pole of the muscle through the dorsal coat.
            double blend=smooth((h+.21)/.98);
            return upper-rightDir*(side*.039*blend)+muscle.world({size*.702*w*std::cos(az),
                size*1.16*w*std::sin(az),.242*h-.065*blend});
        };
        for(int i=0;i<12;i++)for(int j=0;j<16;j++){
            double a=tau*j/16.,c=tau*(j+1)/16.;
            double h=std::sin(pi*(i/12.-.5)),v=std::sin(pi*((i+1)/12.-.5));
            g.quad(surface(h,a),surface(h,c),surface(v,c),surface(v,a),shade(Hide,.412));
        }
        for(int j=0;j<720;j++){
            double az=2.399963*j;
            double h=2*noise(j*71+83)-1;
            V normal=muscle.world({std::sqrt(1-h*h)*std::cos(az),std::sqrt(1-h*h)*std::sin(az),h});
            if(dot(normal,rightDir)*side<-.27)continue;
            V rootHair=surface(h,az);
            V axis=unit((elbow-root)*1.73-fore*(.14+.29*noise(j*6))+normal*.16);
            V edge=unit(cross(axis,normal))*(.0023+.002*noise(j*19));
            V end=rootHair+axis*(.032+.058*noise(j*113))*(.68+.32*smooth((h+.86)*2.))+normal*.008;
            g.tri(rootHair-edge,end,rootHair+edge,shade(j%4==0?Mane:Hide,.32+.31*noise(j*73)));
        }

        // Continue the lower thigh into the tendon and the back of the hock.
        // A broader forearm carries the chest. All rings follow the same IK.
        bool rear=front<0;
        Basis hoof=body.combine(axes(foot.yaw,-.59*foot.fold));
        V crown=tip+Z*(.028*foot.fold)+hoof.world({0,-.009,.049});
        V centers[]={elbow*.68+root*.32,elbow,elbow*.65+knee*.35,elbow*.31+knee*.69,
            elbow*.12+knee*.78+ankle*.10,knee*.66+ankle*.34,
            knee*.31+ankle*.69,ankle,crown};
        constexpr double widths[]={.097,.091,.076,.052,.046,.036,.032,.039,.035};
        constexpr double depths[]={.139,.128,.099,.074,.060,.045,.039,.044,.035};
        V rings[9][12];
        for(int j=0;j<12;j++){
            double a=tau*j/12.,x=std::cos(a),y=std::sin(a);
            for(int i=0;i<9;i++){
                double bulk=rear && i<4 ? 1.17-.042*i:1.;
                double tendon=rear && i<5 ? -.046*(1.-.25*i):0.;
                const Basis& frame=i==8?hoof:body;
                rings[i][j]=centers[i]+frame.x*(widths[i]*x)+frame.y*(depths[i]*bulk*y+tendon);
            }
        }
        for(int i=0;i<8;i++)for(int j=0;j<12;j++){
            int k=(j+1)%12;
            V a=rings[i][j],c=rings[i][k],d=rings[i+1][j],e=rings[i+1][k];
            g.quad(a,d,e,c,shade(Hide,.36-.023*i));
            for(int h=0;h<(i<5?10:7);h++){
                unsigned seed=(i*12+j)*91+h*7;
                double u=noise(seed),v=noise(seed+1);
                V start=(a*(1-u)+c*u)*(1-v)+(d*(1-u)+e*u)*v;
                V edge=(c-a)*(.026+.032*noise(seed+4));
                V end=start+unit(d-a-body.y*(.012+.015*noise(seed+5))+body.x*((u-.5)*.013))*((.027+.055*noise(seed+2))*(1.-i*.089))
                    +unit(cross(d-a,c-a))*.005;
                g.tri(start-edge,end,start+edge,shade(h%4?Hide:Mane,.25+.14*noise(seed+3)));
            }
        }
        for(int j=0;j<12;j++)g.tri(crown,rings[8][(j+1)%12],rings[8][j],shade(Hide,.21));
        fore=hoof.y;rightDir=hoof.x;
        // Keep the contact edge below the coronary band and off a swinging hoof.
        if(foot.planted && b.fall<.001){
            V center=tip+Z*.0064;
            for(int k=0;k<12;k++){
                auto edge=[&](int n){
                    double a=tau*n/12.;
                    return center+rightDir*(.046*std::cos(a))+fore*(.052*std::sin(a));
                };
                g.tri(center,edge(k),edge(k+1),shade(Mane,.42));
            }
        }
        for(int j:{-1,1}){
            // Paired keratin walls. The outer wall rounds over the toe,
            // the inner walls stay nearly parallel along the cleft.
            V claw[4][11];
            for(int k=0;k<11;k++){
                double a=j*tau*k/11.,x=std::cos(a),y=std::sin(a);
                for(int h=0;h<4;h++){
                    constexpr double height[]={0.,.012,.040,.060};
                    constexpr double width[]={.018,.020,.018,.014};
                    constexpr double depth[]={.044,.047,.035,.024};
                    double gap=.0006+.005*std::max(0.,y);
                    claw[h][k]=tip+Z*(.028*foot.fold)+hoof.world({
                        j*(gap+width[h]*(1.+x)*(1.-.30*y)),depth[h]*y+.005-.005*h,height[h]});
                }
            }
            for(int k=0;k<11;k++){
                int m=(k+1)%11;
                g.tri(tip+rightDir*(j*.02)+Z*(.028*foot.fold),claw[0][m],claw[0][k],shade(Pupil,.45));
                g.tri(tip+hoof.world({j*.014,-.01,.065})+Z*(.028*foot.fold),claw[3][k],claw[3][m],shade(Hide,.25));
                for(int i=0;i<3;i++)g.quad(claw[i][k],claw[i][m],claw[i+1][m],claw[i+1][k],
                    shade(i==0?Mane:Nose,.34+.059*i+.038*noise(k*11)));
            }
            V spur=ankle+rightDir*(j*.026)-fore*.029;
            g.line(spur,spur-fore*.014-Z*.029,.012,.004,shade(Pupil,.62),6);
        }
    }
}
}
void quadruped(Model& g,const PigFrame& b,const Boar& animal){
    coat(g,b,animal);
    if(b.age<.74)skull(g,b);
    if(b.age<.68)limbs(g,b);
    if(b.age<.51){
        V prev=b.position(b.rig.deform({0,-.684,.685}));
        for(int i=0;i<11;i++){
            double t=(i+1)/11.;
            V next=b.position(b.rig.deform({.054*std::sin(b.clock*2.71+t*1.21)*t,-.684-.133*std::sin(t*1.58),
                               .685-.326*std::pow(t,1.36)}));
            g.line(prev,next,.016-.007*(t-1./11.),.016-.007*t,shade(Mane,.62));prev=next;
        }
        for(int i=0;i<87;i++){
            V drift=radial(i*2.4);
            V root=prev+drift*.007+Z*(.043*noise(131*i));
            V tip=root+drift*(.008+.019*noise(53*i))-Z*(.075+.07*noise(23*i))-b.advance*.019;
            g.tri(root-drift*.003,tip,root+drift*.003,shade(i%5?Mane:Hide,.55));
        }
    }
}
} // namespace ain::play
