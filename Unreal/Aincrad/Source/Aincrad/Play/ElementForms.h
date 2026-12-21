#pragma once
// Included inside legacySpell. Each form is expressed in local metres.
inline void facet(Model& g,V p,V axis,double r,double a){
    if(r<.0002)return;
    V n=unit(axis),u=normal(n),v=cross(n,u);
    auto rim=[&](double b){return (u*std::cos(b)+v*std::sin(b))*r;};
    V tip=p+axis+rim(a)*.38;
    for(int i=0;i<6;i++){
        V x=rim(a+i*pi/3),y=rim(a+(i+1)*pi/3);
        V l=p+x*.75,h=p+y*.75,c=p+x+axis*(.74+.07*std::cos(i*pi/3)),d=p+y+axis*(.74+.07*std::cos((i+1)*pi/3));
        double light=.45+.32*dot(unit(x+y),unit(V{-.5,.4,1}));
        g.tri(l,h,d,shade(Rime,light));
        g.tri(l,d,c,shade(Rime,light+.16));
        g.tri(c,d,tip,shade(Rime,.41+.32*light));
        if(i==1||i==4)g.tri(l,c,c+(d-c)*.09,shade(Rime,.87));
    }
}
inline void floret(Model& g,V p,double h,double age,double a,bool small,unsigned seed){
    if(h<.012)return;
    auto rnd=[&](unsigned k){return noise(seed*97u+k);};
    const double form=rnd(1),phase=rnd(2),bend=.13+.29*rnd(3);
    const bool bud=form<.12;
    const double open=smooth((age-.16-.14*phase)/(.33+.18*rnd(4)))*(bud?.075:1.);
    V d=radial(a),side=cross(Z,d);
    V joint=p+(Z*.53+d*(.42*bend)+side*(.09*phase))*h;
    V head=p+(Z+d*bend+side*(.055*std::sin(a+age*3.1)))*h;
    // Two continuous tapered sections share a ring at the bend.
    auto rib=[&](int i){return radial(a+i*(2*pi/3))*(h*.014);};
    for(int i=0;i<3;i++){
        V x=rib(i),y=rib(i+1);
        g.quad(p+x,p+y,joint+y*.78,joint+x*.78,shade(Leaf,.36+.08*i));
        g.quad(joint+x*.78,joint+y*.78,head+y*.54,head+x*.54,shade(Herb,.43+.08*i));
    }
    for(int i=0;i<3;i++){
        V base=i==2?joint:p+(joint-p)*(.13+.41*i);
        V dir=radial(a+i*2.4+.65*rnd(10+i)),l=cross(Z,dir)*(.084*h);
        double span=h*(.55+.16*rnd(16+i)-.105*i);
        V mid=base+(dir*.44+Z*.39)*span,end=base+(dir+Z*(.22+.44*rnd(20+i)))*span;
        for(int k:{-1,1}){
            V edge=mid+l*k-Z*(.052*h);
            g.tri(base,edge,mid,shade(Leaf,.42+.07*k));
            g.tri(mid,edge,end,shade(Herb,.51+.08*k));
        }
    }
    V n=unit(Z+d*(.16+.68*rnd(5))+side*(.7*(phase-.5)));
    V u=normal(n),v=cross(n,u);
    auto ray=[&](double b){return u*std::cos(b)+v*std::sin(b);};
    const double r=h*(small?.155:.18)*(.83+.34*rnd(6))*(bud?.62:1.);
    int count=bud?4:form<.69?5:6;
    int ink=form<.52?Pink:form<.85?Petal:Sunflower;
    for(int i=0;i<count;i++){
        double b=a+i*(2*pi/count),o=open*(.91+.09*rnd(30+i));
        V out=ray(b),across=cross(n,out);
        double len=r*(.89+.14*rnd(40+i));
        V mid=head+(out*(.28+.32*o)+n*(.59-.54*o))*len;
        V tip=head+(out*(.08+.92*o)+n*(1.-o*(.69+.22*rnd(50+i))))*len;
        V width=across*(len*(.19+.22*o));
        for(int k:{-1,1}){
            V edge=mid+width*k+n*(len*.11),lip=tip+width*(.66*k)+(mid-tip)*.25;
            g.tri(head,edge,mid,shade(ink,.45+.07*k));
            g.quad(mid,edge,lip,tip,shade(ink,.72+.07*k+.06*rnd(60+i)));
        }
    }
    if(bud||open<.12)return;
    V crown=head+n*(r*.26*open);
    for(int i=0;i<6;i++){
        V x=ray(a+i*pi/3),y=ray(a+(i+1)*pi/3);
        V base=head+x*(r*.235*open);
        g.tri(base,head+y*(r*.235*open),crown,shade(i%2?Sunflower:Amber,.81));
        if(!small)g.tri(base,crown,(base+crown)*.5+n*(r*open*(.18+.13*rnd(70+i))),shade(Flare,.83));
    }
}
// Compact folded volumes keep a readable silhouette when seen edge-on.
inline void drift(Model& g,V p,V axis,double width,int tone){
    if(width<.0001)return;
    V u=normal(axis)*width,v=unit(cross(axis,u))*width*.51;
    V ring[]={u,v,-u,-v,u};
    for(int i=0;i<4;i++){
        g.tri(p+ring[i],p+ring[i+1],p+axis,shade(tone,.57+.09*i));
        g.tri(p+ring[i+1],p+ring[i],p-axis*.62,shade(tone,.43+.09*i));
    }
}
#include "WindFront.h"
inline void splashCrown(Model& g,V p,double age,double scale){
    double f=sat(age/.59);
    if(f<=0||f>=1)return;
    auto point=[&](int i,int row){
        double a=i*circle/84,s=std::sin(pi*f);
        const double tooth=.47+.21*std::cos(5*a+3.8*f)+.12*std::sin(9*a-2.6*f)+.1*noise(7*(i%84)+9);
        double h=(.16+.57*tooth*tooth+.087*std::sin(a*3))*s;
        double radius=(.11+1.77*(1-(1-f)*(1-f))+.09*std::sin(5*a))*scale;
        return p+radial(a)*(radius+s*scale*(row==0?-.28:row==1?-.09:.18*tooth))+Z*(.055+scale*h*(row==0?0:row==1?.63:1));
    };
    for(int i=0;i<84;i++)for(int j=0;j<2;j++){
        V a=point(i,j),b=point(i+1,j),c=point(i+1,j+1),d=point(i,j+1);
        if(!j || noise(7*i+109)>.5*f)g.quad(a,b,c,d,shade(Spray,.47+.13*std::cos(i*.38)));
        if(j && noise(i*39+117)>.25){
            double z=.016+.041*noise(i*13+8);
            g.quad(d,c,c+Z*z,d+Z*(z*.7),shade(Spray,.89));
        }
    }
}
