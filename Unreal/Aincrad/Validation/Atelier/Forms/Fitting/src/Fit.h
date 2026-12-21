#pragma once
#include "BodyRig.h"
namespace rehearsal {
// Offline, bounded damped least squares. One aim + two grip frames and elbows.
// Rotations are evaluated on the sphere; we never interpolate Euler wrist angles.
template<int N>struct Fit {
    using Values=std::array<double,N>;
    struct Residual {
        double v[184]{};int n=0;
        void add(double x){v[n++]=x;}
        void add(V p,double weight){add(p.x*weight);add(p.y*weight);add(p.z*weight);}
        void rotation(Q a,Q b,double weight){
            Q delta=a*b.inverse();add(delta.v,(delta.w<0?-2.:2.)*weight);
        }
        double cost()const{
            double c=0;
            for(int i=0;i<n;++i)c+=v[i]*v[i];
            return c;
        }
    };
    template<class Function>static double solve(Values& x,const Function& evaluate,int steps=16){
        Residual r;evaluate(x,r);double cost=r.cost(),lambda=.002;
        for(int it=0;it<steps;it++){
            double J[N][184]={};
            for(int i=0;i<N;++i){
                Values p=x;
                const double h=.00003;
                p[i]+=h;
                Residual s;evaluate(p,s);
                if(s.n!=r.n||s.n>=184)throw std::runtime_error("residual size");
                for(int k=0;k<r.n;k++)J[i][k]=(s.v[k]-r.v[k])/h;
            }
            double hess[N][N]{},rhs[N]{};
            for(int i=0;i<N;++i){
                for(int k=0;k<r.n;k++)rhs[i]-=J[i][k]*r.v[k];
                for(int j=0;j<=i;++j){
                    double d=0;
                    for(int k=0;k<r.n;k++)d+=J[i][k]*J[j][k];
                    hess[i][j]=hess[j][i]=d;
                }
            }
            bool accepted=false;
            for(int sub=0;sub<6&&!accepted;sub++){
                double a[N][N],b[N];
                std::memcpy(a,hess,sizeof(a));std::memcpy(b,rhs,sizeof(b));
                for(int i=0;i<N;i++)a[i][i]+=lambda*(1.+a[i][i]);
                for(int i=0;i<N;i++){
                    for(int j=i+1;j<N;j++){
                        double d=a[j][i]/a[i][i];
                        for(int l=i+1;l<N;l++)a[j][l]-=a[i][l]*d;
                        b[j]-=b[i]*d;
                    }
                }
                Values trial=x;double mag=0;
                for(int i=N-1;i>=0;--i){
                    double d=b[i];for(int j=i+1;j<N;j++)d-=a[i][j]*b[j];
                    b[i]=d/a[i][i];mag=std::max(mag,std::abs(b[i]));
                }
                if(mag<.000005)return cost;
                double scale=std::min(1.,.55/mag);
                for(int j=0;j<N;j++)trial[j]+=b[j]*scale;
                Residual nr;evaluate(trial,nr);
                double next=nr.cost();
                if(next<cost){
                    x=trial;r=nr;
                    accepted=true;
                    if(cost-next<1.e-8)return next;
                    cost=next;lambda=std::max(lambda*.28,.000002);
                }else lambda=std::min(100.,lambda*7.);
            }
            if(!accepted)return cost;
        }
        return cost;
    }
};
inline Q contactHand(const Q& hint,V shaft,int j,double slant,double phase){
    double k=sign(j);
    V axis=hint.y()*std::cos(slant)+hint.x()*(k*std::sin(slant));
    return Q::about(shaft,phase)*Q::swing(axis,shaft)*hint;
}
struct FitArm{
    Arm arm;double wrist=0,over=0,axial=0;
};
inline FitArm solveContact(const RestSide& rest,int j,const Arm& reference,
                     V grip,V shaft,Q orientation,double slant,double beta,V desiredUpper,V desiredLower){
    FitArm out;
    auto& a=out.arm;auto& h=a.hand;
    const double k=sign(j);
    a.collar=reference.collar;
    h.attitude=orientation;
    h.frameF=orientation.x()*k;h.thumb=orientation.y();h.down=-orientation.z();
    h.grasp=grip;h.axis=shaft;
    h.edge=unit(h.frameF*std::cos(slant)-h.thumb*std::sin(slant));
    h.fingers={1.,1.,0.,0.,Item::GreatSword,slant,.0123};
    h.wrist=grip-h.frameF*(.0343*rest.handScale)-h.down*(.0125*rest.handScale+.0123);
    V shoulder=reference.chain.a;
    V line=unit(h.wrist-shoulder);
    V source=unit(desiredUpper*rest.upper+desiredLower*rest.lower);
    V elbow0=safe(reject(desiredUpper,source),orthogonal(source));
    V plane=Q::about(line,beta)(Q::swing(source,line)(elbow0));
    Two chain=solve(shoulder,h.wrist,rest.upper,rest.lower,plane,7.*deg,141.*deg);
    V correction=h.wrist-chain.b;
    out.over=length(correction);
    chain.a=chain.a+correction;chain.m=chain.m+correction;chain.b=h.wrist;
    a.collar.p=a.collar.p+correction;
    a.chain=chain;
    V u=unit(chain.m-chain.a),f=unit(chain.b-chain.m);
    V normal=unit(cross(u,f))*k;
    auto hum=limbBasis(u,normal,j),neutral=limbBasis(f,normal,j);
    Q restU=armRef(rest,j),restF=foreRef(rest,j);
    // Swing transports the hand to the forearm centre line. Only the twist
    // left around this line is distributed through radius and ulna.
    Q unbend=Q::swing(h.frameF,f)*orientation;
    double twist=k*signedAngle(neutral.y(),unbend.y(),f);
    auto twistAt=[&](double phase){return Q::about(f,k*twist*phase)*neutral*restF.inverse();};
    a.upper=hum*restU.inverse();a.fore=twistAt(1.);
    a.elbow=mix(a.upper,twistAt(.0),.50);a.proximal=twistAt(.125);a.distal=twistAt(.58);
    a.flexAxis=normal;a.twist=twist;
    a.flex=std::asin(clamp(-dot(h.frameF,unbend.z()),-1.,1.));
    a.ulnar=std::atan2(-dot(h.frameF,unbend.y()),dot(h.frameF,f));
    out.wrist=angle(f,h.frameF);
    out.axial=twist;
    return out;
}
}
