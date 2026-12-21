#pragma once
#include "Skin.h"
namespace rehearsal {
struct ToolFrame {
    V p,x,y,z; // x points to the blade edge, z along the centre line
    V at(double a,double b,double c)const{return p+x*a+y*b+z*c;}
    V v(double a,double b,double c)const{return x*a+y*b+z*c;}
    ToolFrame offset(double a,double b,double c)const{return {at(a,b,c),x,y,z};}
};
inline ToolFrame shaftFrame(V center,V axis,V edge){
    V z=unit(axis),x=safe(reject(edge,z),orthogonal(z));return {center,x,cross(z,x),z};
}
inline ToolFrame tool(const Hand& h){return shaftFrame(h.grasp,h.axis,h.edge);}
inline ToolFrame world(V p){return {p,X,Y,Z};}
struct Shapes{
    Geometry& g;
    using Id=uint32_t;
    Id point(V p,V n,double tone){
        auto id=Id(g.points.size());g.points.push_back({float(p.x),float(p.y),float(p.z),float(tone),float(n.x),float(n.y),float(n.z),0});return id;
    }
    void tab(Id a,Id b,Id c){g.indices.insert(g.indices.end(),{a,b,c});}
    void squareFace(V a,V b,V c,V d,double tone){
        V n=unit(cross(b-a,d-a)+cross(c-b,a-b));
        auto i=point(a,n,tone);point(b,n,tone);point(c,n,tone);point(d,n,tone);tab(i,i+1,i+2);tab(i,i+2,i+3);
    }
    void box(ToolFrame t,V dims,double tone){
        V x=t.x*dims.x*.5,y=t.y*dims.y*.5,z=t.z*dims.z*.5;
        V a[3]={x,y,z};
        for(int i=0;i<3;i++)for(double s:{-1.,1.}){
            V p=t.p+a[i]*s,u=a[(i+1)%3],v=a[(i+2)%3]*s;
            squareFace(p-u-v,p+u-v,p+u+v,p-u+v,tone);
        }
    }
    void prism(ToolFrame t,double h0,double h1,double bottom,double top,double tone,int n=16,double scaleY=1,bool cap=true){
        auto ring=Id(g.points.size());
        for(int i=0;i<n;i++){
            double a=i*twopi/n,c=std::cos(a),s=std::sin(a);
            V v=t.v(c,s*scaleY,0),normal=unit(t.v(c,s/scaleY,(bottom-top)/std::max(.000001,h1-h0)));
            point(t.p+t.z*h0+v*bottom,normal,tone);point(t.p+t.z*h1+v*top,normal,tone);
        }
        for(int i=0;i<n;i++){
            Id a=ring+i*2,b=ring+2*((i+1)%n);
            tab(a,b,b+1);tab(a,b+1,a+1);
        }
        if(cap)for(int j=0;j<2;j++){
            double r=j?top:bottom;V centre=t.p+t.z*(j?h1:h0),normal=j?t.z:-t.z;
            if(r<.0001)continue;
            auto base=point(centre,normal,tone);for(int i=0;i<n;i++){
                double a=i*twopi/n;
                point(centre+t.v(std::cos(a)*r,std::sin(a)*scaleY*r,0),normal,tone);
                tab(base,base+1+i,base+1+(i+1)%n);
            }
        }
    }
    void line(V a,V b,double r,double tone,int n=10){
        if(length(a-b)<.0001)return;
        prism(shaftFrame(a,b-a,X),0.,length(b-a),r,r,tone,n);
    }
    void ellipsoid(ToolFrame t,V radii,double tone,int n=20,int layers=14){
        Id start=Id(g.points.size());
        for(int j=0;j<=layers;j++){
            double lat=pi*(double(j)/layers-.5),l=std::cos(lat),z=std::sin(lat);
            for(int i=0;i<n;i++){
                double a=i*twopi/n,x=l*std::cos(a),y=l*std::sin(a);
                V normal=unit(t.v(x/radii.x,y/radii.y,z/radii.z));
                point(t.at(x*radii.x,y*radii.y,z*radii.z),normal,tone);
            }
        }
        for(int j=0;j<layers;j++)for(int i=0;i<n;i++){
            Id a=start+j*n+i,b=start+j*n+(i+1)%n;
            tab(a,b,b+n);tab(a,b+n,a+n);
        }
    }
    void orb(V p,double radius,double tone,int n=15){ellipsoid(world(p),{radius,radius,radius},tone,n,n/2+1);}
    void gem(ToolFrame t,double r,double tone){
        int n=7;
        for(int i=0;i<n;i++){
            double a=twopi*i/n,b=twopi*(i+1)/n;
            V u=t.v(std::cos(a),std::sin(a),0),v=t.v(std::cos(b),std::sin(b),0);
            squareFace(t.p+u*r,t.p+v*r,t.p+t.z*r*1.7+v*.001,t.p+t.z*r*1.7+u*.001,tone);
            squareFace(t.p+u*r,t.p+v*r,t.p-t.z*r*1.43+v*.001,t.p-t.z*r*1.43+u*.001,tone*.9);
        }
    }
    void handle(ToolFrame t,double z0,double z1,double radius){
        prism(t,z0,z1,radius*.975,radius*.975,.29,20);
        for(double a=z0+.002;a<z1-.003;a+=.0082)
            prism(t,a,a+.0018,radius,radius,.51,16,1,false);
        for(double a:{z0,z1-.005})prism(t,a,a+.005,radius*1.19,radius*1.19,.81);
    }
    void sword(ToolFrame t,double radius,bool great=false,bool rapier=false){
        double h=great?.074:.060,start=great?-.202:-.097;
        double len=great?.965:rapier?.805:.749;
        double half=great?.042:rapier?.011:.024;
        handle(t,start,h,radius);
        prism(t,start-.033,start-.012,radius*.64,radius*1.74,.6,10);
        prism(t,start-.012,start,radius*1.74,radius*1.33,.79,10);
        prism(t,h-.006,h+.026,.019,.028,.54,10);
        for(double side:{-1.,1.}){
            double r=great?.121:.085;
            auto at=[&](double x,double y,double z){return t.at(x*side,y,h+z);};
            V a=at(.007,0,.016),b=at(r*.72,0,.001),c=at(r,0,.013);
            line(a,b,great?.013:.009,.615,8);line(b,c,.008,.74,8);
            if(rapier&&side<0){
                V last=b;
                for(int i=1;i<=14;i++){
                    double u=i*pi/14;
                    auto pt=t.at(-r*.72*std::cos(u*.5)-.02*std::sin(u),0,(h+start)*.5+.5*(h-start)*std::cos(u));
                    line(last,pt,.0038,.83,8);last=pt;
                }
            }
        }
        prism(t,h+.018,h+.052,half*1.2,half,.77,8,.51);
        for(double v:{-1.,1.})orb(t.at(0,v*.016,h+.022),great?.0135:.0112,.36,10);
        const double levels[]={h+.037,h+.087,h+len*.81,h+len*.932,h+len};
        const double widths[]={half*.91,half,half*.739,half*.537,.00055};
        for(int j=0;j<4;j++)for(double k:{-1.,1.})for(double m:{-1.,1.}){
            double ax[]={0.,.76,1.},ay[]={.313,.143,0.};
            auto at=[&](int l,int i){return t.at(ax[i]*widths[l]*k,ay[i]*widths[l]*m,levels[l]);};
            for(int i=0;i<2;i++)squareFace(at(j,i),at(j,i+1),at(j+1,i+1),at(j+1,i),i?.99:(k*m>0?.8:.57));
        }
    }
    void staff(ToolFrame t,double radius,double glow){
        prism(t,-.539,.622,radius*.79,radius*.92,.39,14);
        handle(t,-.139,.136,radius);
        prism(t,-.577,-.517,.006,.018,.795,8);
        prism(t,.49,.612,.016,.03,.67,12);
        for(double h:{.492,.527,.594,.601})prism(t,h,h+.008,.027,.028,.93,10);
        for(int i=0;i<3;i++){
            V u=t.x*std::cos(twopi*i/3)+t.y*std::sin(twopi*i/3);
            V a=t.p+t.z*.59+u*.015;
            for(int j=1;j<=12;j++){
                double f=j/12.;
                V b=t.p+t.z*(.59+.164*f)+u*(.018+.047*std::sin(pi*f*.89));
                line(a,b,.009*(1.-.50*f),.74,9);a=b;
            }
        }
        gem(t.offset(0,0,.689),.041,.62+glow*.65);
    }
};
}
