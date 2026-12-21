#include "Play/WeaponDraw.h"
#include <cassert>
#include <cstdio>

using namespace ain;
using namespace ain::play;
namespace {
const V eye{0,0,1.65};
Finger sample(V p,int side,int count,bool pad=false){
    Finger f;f.valid=true;f.controller=pad;f.hasJoints=!pad;f.grasp.p=p;f.held=count>0;
    V normal=X*(side?-1.:1.);
    auto& j=f.joints;
    V row=p+Y*(.08*.17)-normal*(.060*.405);
    j[0]=row-Y*.080;
    j[1]=row-Y*.045+Z*.025;j[2]=row-Y*.025+Z*.046;
    j[3]=j[2]+normal*.020;j[4]=j[3]+Y*.023;
    for(int i=0;i<4;i++){
        int k=5+i*4;
        j[k]=row+Z*(.030-i*.020);
        if(i<count){
            j[k+1]=j[k]+Y*.016+normal*.029;
            j[k+2]=j[k+1]-Y*.020+normal*.010;
            j[k+3]=j[k+2]-Y*.019-normal*.009;
        }else for(int m=1;m<=3;m++)j[k+m]=j[k]+Y*(m*.024);
    }
    if(count==1)j[4]=j[8];
    return f;
}
double floorZ(V){return .18;}
void testWeapon(int hz,int side,bool pad){
    double dt=1./hz;
    Weapon w;
    w.select(Tool::Spell,side,eye,Y);
    V p=w.center;
    auto feed=[&](int n,V at,bool allow=true){
        w.update(dt,sample(at,side,n,pad),eye,Y,allow,floorZ);
    };
    feed(4,p);assert(!w.held());
    feed(0,p,false);feed(4,p,false);assert(!w.busy());
    feed(0,p+X*.28);feed(4,p+X*.28);assert(!w.busy());
    feed(0,p);assert(w.busy()&&!w.held());
    if(!pad){feed(1,p);feed(2,p);assert(!w.held());}
    feed(4,p);assert(w.held() && w.axis.z>.999 && length(w.center-p)<1.e-6);
    for(int i=0;i<2*hz;i++){
        feed(4,p);assert(!w.press && !w.hold && length(w.center-p)<1.e-6);
    }
    // Moving the entire body must not accumulate travel relative to the head.
    for(int i=1;i<=hz;i++){
        V offset=Y*(i*dt*.3);
        w.update(dt,sample(p+offset,side,4,pad),eye+offset,Y,true,floorZ);
        assert(w.held() && !w.press && !w.hold);
    }
    for(int i=hz-1;i>=0;i--){
        V offset=Y*(i*dt*.3);
        w.update(dt,sample(p+offset,side,4,pad),eye+offset,Y,true,floorZ);
        assert(w.held() && !w.press && !w.hold);
    }
    // Rotate all landmarks with the same rigid transform as a controller.
    for(Basis basis:{Basis{X*-1.,Y*-1.,Z}, Basis{X,Z,Y*-1.}}){
        for(int i=0;i<hz;i++){
            V point=p+Y*(i*dt*.15);
            auto hand=sample(point,side,4,pad);
            hand.grasp.r=basis;
            for(auto& joint:hand.joints)joint=point+basis.world(joint-point);
            w.update(dt,hand,eye,Y,true,floorZ);
            assert(w.held() && !w.press && !w.hold);
        }
        for(int i=0;i<hz/5;i++)feed(4,p);
    }
    for(int i=0;i<hz;i++){
        feed(4,p+Y*(i*dt*.15),false);
        assert(w.held() && !w.press && !w.hold);
    }
    for(int i=0;i<hz/5;i++)feed(4,p);
    for(int i=0;i<2*hz;i++){
        feed(4,p+Y*(i*dt*.14));
        assert(!w.press && !w.hold);
    }
    for(int i=2*hz-1;i>=0;i--)feed(4,p+Y*(i*dt*.14),false);
    for(int i=0;i<hz/5;i++)feed(4,p);
    int pulses=0;
    for(int i=1;i<=hz/5;i++){
        feed(4,p+Y*(i*.60*dt));pulses+=w.press;
        assert(length(w.center-(p+Y*(i*.60*dt)))<=.004001);
    }
    assert(pulses==1 && w.hold);
    for(int i=0;i<hz;i++){feed(4,p+Y*.12);assert(w.hold&&!w.press);}
    feed(4,p);assert(w.release && !w.hold);
    for(int i=0;i<hz/5;i++)feed(4,p);
    feed(4,p+Y*.10);assert(w.press);
    w.update(dt,Finger{},eye,Y,true,floorZ);assert(w.cancel && !w.release && !w.held());
    feed(4,p+Y*.10);assert(w.held() && !w.press && !w.hold);
    for(int i=0;i<hz*13;i++){
        w.update(dt,Finger{},eye,Y,true,floorZ);
        assert(w.owned()&&!w.grounded()&&!w.held()&&!w.release&&!w.returned);
    }
    for(int i=0;i<hz/2;i++)feed(0,p);
    assert(w.held() && !w.sweepValid && !w.activeGrip());
    feed(4,p);for(int i=0;i<hz/3;i++)feed(1,p);
    assert(w.held()&&w.activeGrip());
    if(!pad){
        for(int i=0;i<hz/3;i++)feed(0,p);
        assert(w.owned());
        feed(4,p);
    }
    for(int i=1;i<=hz/3 && w.owned();i++)feed(0,p-Z*(i*dt*.79));
    assert(!w.owned());
    w.select(Tool::Sword,side,eye,Y);p=w.center;
    feed(0,p);feed(4,p);
    assert(!w.sweepValid && !w.swinging);
    for(int i=1;i<=hz/5;i++){
        V offset=Y*(i*dt*2.);
        w.update(dt,sample(p+offset,side,4,pad),eye+offset,Y,true,floorZ);
        assert(w.sweepValid && !w.swinging);
    }
    w.update(dt,Finger{},eye,Y,true,floorZ);
    assert(!w.sweepValid && !w.swinging);
    p=w.center;feed(4,p);
    assert(w.held() && !w.sweepValid);
    V oldTip=w.tip(),oldRoot=w.root();
    feed(4,p+X*(dt*3.));
    assert(w.swingStart && w.swinging && w.sweepValid);
    assert(length(w.previousTip-oldTip)<1.e-6 && length(w.previousRoot-oldRoot)<1.e-6);
    feed(4,p+X*(dt*6.));assert(!w.swingStart && w.swinging);
    p=p+X*(dt*6.);
    for(int i=0;i<hz/4;i++)feed(4,p);
    assert(!w.swinging);
    for(int i=1;i<=hz/5;i++){
        feed(4,p+Y*(i*dt));
        double lag=dot(p+Y*(i*dt)-w.center,Y);
        assert(lag<.020 && lag>=-1.e-6);
    }
    Finger rendered;w.apply(rendered);
    assert(length(rendered.bladeEnd-w.tip())<1.e-6);
    assert(std::abs(length(w.tip()-w.center)-1.0126)<1.e-6);
    V throwFrom=w.center;
    for(int i=1;i<=hz/4&&w.held();i++)feed(0,throwFrom-Z*(.97*i*dt));
    assert(!w.held()&&w.velocity.y>.85);
    double launch=w.center.y;
    int returned=0,grounded=0;
    for(int i=0;i<hz*2 && !w.grounded();i++)feed(0,p);
    assert(w.grounded() && w.center.y>launch+.32);
    Weapon onGround=w;
    auto floorGrip=w.center;
    feed(4,floorGrip);assert(!w.held());
    feed(0,floorGrip);feed(4,floorGrip);assert(w.held() && !w.swingStart);
    w=onGround;
    for(int i=0;i<hz*10-1;i++){
        feed(0,p);
        if(w.grounded()){++grounded;assert(w.center.z>=.18&&w.remaining()>0);}
        returned+=w.returned;
    }
    assert(grounded==hz*10-1 && returned==0 && w.visible());
    feed(0,p);assert(w.returned && !w.visible());feed(0,p);assert(!w.returned);
    w=onGround;assert(w.recall(eye,Y) && !w.grounded() && w.visible());
    assert(!w.recall(eye,Y));
    // Lateral and diagonal strokes cut with a sharpened bevel. The hilt and
    // blade length are independent of rotation around the long axis.
    for(V v:{Y,-Y,X,-X,unit(X+Y),unit(X-Y)}){
        w.select(Tool::Sword,side,eye,Y);p=w.center;
        feed(0,p);feed(4,p);feed(4,p+v*(dt*3.2));
        assert(w.swinging && std::abs(dot(w.across,v))>.995 && std::abs(dot(w.axis,w.across))<.0001);
    }
    if(!pad){
        for(int i=0;i<hz/3;i++)w.update(dt,sample(p,side,0),eye,Y,true,floorZ,-Y);
        for(int i=0;i<hz/3;i++)feed(0,p);
        assert(w.held()&&!w.activeGrip());
    }
    // A miss or a simple head turn never holsters. A deliberate back stroke
    // must clear the shoulder gate, then withdraw before it can trigger again.
    w.select(Tool::Sword,side,eye,Y);p=w.center;
    feed(0,p);feed(4,p);
    V gate=w.socket(eye,Y);
    auto aimed=[&](V point){
        auto hand=sample(point,side,4,pad);
        const Basis b{X,unit(Y+Z*.65),unit(Z-Y*.65)};
        hand.grasp.r=b;
        for(auto& joint:hand.joints)joint=point+b.world(joint-point);
        w.update(dt,hand,eye,Y,true,floorZ);
    };
    for(int i=1;i<=hz/2;i++)aimed(p+(gate+Y*.095-p)*(2.*i/hz));
    assert(w.held());
    for(int i=0;i<hz/5;i++)aimed(gate+Y*.095);
    assert(w.stowCue());
    for(int i=1;i<=hz/4&&!w.onBack();i++)aimed(gate+Y*(.095-.81*i*dt));
    assert(w.onBack() && !w.owned());
    assert(dot(w.center-eye,Y)<-.21 && length(w.center-gate)>.30);
    for(int k=0;k<24;++k){
        const V f=heading(k*pi/12.),right=unit(cross(f,Z));
        w.update(dt,Finger{},eye,f,true,floorZ);
        assert(w.onBack() && std::abs(dot(w.axis,w.across))<.00001);
        for(double z:{-.192,.104,.57,1.03}){
            const V at=w.center+w.axis*z-eye;
            assert(dot(at,f)<-.205 && std::abs(dot(at,right))<.19);
        }
    }
    for(int i=0;i<hz/2;i++)feed(4,gate);
    assert(w.onBack());
    feed(0,gate+Y*.35);
    for(int i=0;i<=hz/4&&!w.held();i++)feed(0,gate+Y*(.197-.7*i*dt));
    assert(w.held() && !w.swinging && !w.activeGrip());
    for(int i=0;i<hz/2;i++)feed(0,w.center);
    assert(w.held());feed(4,w.center);assert(w.activeGrip());
}
}
int main(){
    for(int hz:{30,60,90,120})for(int side:{0,1})for(bool pad:{false,true})testWeapon(hz,side,pad);
    std::puts("Weapon: 16 hand/controller x side x rate combinations passed.");
}
