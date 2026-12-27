#include "People/FirstPerson.h"
#include "Play/HandFrame.h"
#include "Vision/Battle.h"
#include "SupportHand.h"
#include <cassert>
#include <fstream>
#include <iostream>
using namespace ain;
using namespace ain::play;

static void exact(V a,V b){assert(length(a-b)<1.e-6);}
static void match(const Finger& a,const Finger& b){
    assert(a.valid==b.valid && a.hasJoints==b.hasJoints && a.held==b.held);
    for(int i=0;i<21;i++)exact(a.joints[i],b.joints[i]);
    exact(a.grasp.p,b.grasp.p);exact(a.tip,b.tip);
    exact(a.grasp.r.x,b.grasp.r.x);exact(a.grasp.r.z,b.grasp.r.z);
}
int main(){
    auto read=[](const char* name,auto& asset){
        std::ifstream file(std::string("Art/People/")+name+".bin",std::ios::binary);
        std::vector<uint8_t> data((std::istreambuf_iterator<char>(file)),{});
        return file && asset.load(data.data(),data.size());
    };
    people::Cast cast;assert(cast.load(read));
    int observations=0,poses=0,rests=0,inside=0;
    double minGap=1.,vertexGap=1.,maxLinkError=0.;
    size_t probes=0;
    auto validate=[&](const people::FirstPerson& view,const xr::AppleGrip& grip){
        const auto& mesh=view.player.parts[people::Hands];
        if(!grip.present)return;
        std::vector<V> points;
        auto check=[&](V p){
            ++probes;
            const double distance=length(p)>.060?length(p)-.055:grip.shape.density(p);
            minGap=std::min(minGap,distance);
            if(distance<-.00005)inside++;
            return distance;
        };
        for(const auto& v:mesh.vertices){
            const V p=grip.pose.local(view.world(v.position))/grip.scale;
            points.push_back(p);vertexGap=std::min(vertexGap,check(p));
        }
        for(size_t i=0;i<mesh.indices.size();i+=3){
            V a=points[mesh.indices[i]],b=points[mesh.indices[i+1]],c=points[mesh.indices[i+2]];
            check((a+b)*.5);check((b+c)*.5);check((a+c)*.5);check((a+b+c)/3.);
        }
    };
    for(int role:{0,1}){
        people::Traveler actor;assert(read(role?"Traveler1":"Traveler0",actor));
        for(int side:{left,right})for(int hz:{30,60,90,120})for(int approach:{0,1}){
            const auto& rig=cast.handRig(role,side);
            assert((int(rig.left)==int(side==left)) && !rig.src.empty());
            const auto wrist=people::Traveler::vec(actor.info.rest.limb[side].wrist);
            exact(wrist,people::Cast::game(rig.rest[0]));
            Session s,t;s.mode=t.mode=Entry::Field;s.page=t.page=Page::Hidden;
            s.dominant=t.dominant=approach;s.equipped=t.equipped=Tool::Palm;
            xr::HandFrame live,recording;
            people::FirstPerson view;
            const auto fruit=s.kept.fruit.pose.p;
            const auto dir=unit(V{side?-.20:.20,.82,.02});
            const auto normal=unit(V{side?-.95:.95,-.24,-.21});
            using Rig=people::Cast;
            for(int i=0;i<=2*hz;i++){
                const double time=double(i)/hz;
                const double curl=smooth((time-(approach?.25:.86))/.13)*(1.-smooth((time-1.55)/.10));
                const double offset=.19-.146*smooth((time-.49)/.28);
                const auto source=rig.script(handrig::Pose::Pinch,{},Rig::source(dir),Rig::source(normal),float(curl));
                const auto mid=Rig::game((source[4]+source[8])*.5f);
                const V centre=fruit-Y*offset+Z*(.165*smooth((time-1.17)/.20));
                hands::Landmarks points{};
                std::array<V,26> raw{};
                // Independent OpenXR order. Unused metacarpals are not fingertip samples.
                constexpr int bone[21]={1,2,3,4,5,7,8,9,10,12,13,14,15,17,18,19,20,22,23,24,25};
                for(int k=0;k<21;k++)raw[bone[k]]=points[k]=centre+(Rig::game(source[k])-mid)*(role?1.19:1.15);
                const bool tracking=time<1.82;
                live.begin();recording.begin();
                Command a,b;a.physical=b.physical=true;
                const auto phaseA=live.sample(s,a,side,xr::HandFrame::landmarks(raw),s.head(),time,tracking,s.kept.fruit.hand==side);
                const auto phaseB=recording.sample(t,b,side,points,t.head(),time,tracking,t.kept.fruit.hand==side);
                assert(phaseA==phaseB);
                match(a.palms[side],b.palms[side]);match(live.observed[side],a.palms[side]);
                s.elapsed=t.elapsed=time;s.stepObjects(a,1./hz,true);t.stepObjects(b,1./hz,true);
                assert(s.kept.fruit.hand==t.kept.fruit.hand && s.contactReport.stage==t.contactReport.stage);
                exact(s.kept.fruit.pose.p,t.kept.fruit.pose.p);
                if(time<.18)assert(s.kept.fruit.hand<0);
                if(time>=1.15 && time<1.5){
                    assert(s.kept.fruit.hand==side);
                    const auto& apple=s.kept.fruit;
                    const auto target=apple.inPalm(a.palms[side],apple.pose.r);
                    if(!s.contactReport.obstructed && time>1.39){
                        assert(length(apple.pose.p-target.p)<.001);rests++;
                    }
                }
                if(time>1.73)assert(s.kept.fruit.hand<0);
                if(i%std::max(1,hz/3)==0){
                    assert(view.pose(cast,actor,s,.18,live.observed));
                    assert(view.player.parts[people::Fabric].vertices.size()>5000);
                    assert(view.player.parts[people::Locks].vertices.empty() && view.player.parts[people::Complexion].vertices.empty());
                    if(tracking){
                        assert(view.hands[side] && !view.hands[1-side]);
                        assert(view.player.parts[people::Hands].vertices.size()==rig.src.size());
                        const xr::AppleGrip contact(s.kept.fruit);
                        auto resolved=recording.observed[side];
                        contact.solve(resolved,side);
                        for(int k=0;k<21;k++)exact(view.world(view.player.fingers[side].joints[k]),resolved.joints[k]);
                        exact(view.world(view.player.fingers[side].joints[0]),points[0]);
                        for(int k=1;k<21;k++)if(k%4!=1){
                            const auto& j=resolved.joints;
                            maxLinkError=std::max(maxLinkError,std::abs(length(j[k]-j[k-1])-length(points[k]-points[k-1])));
                        }
                        validate(view,contact);
                        for(auto& v:view.player.parts[people::Hands].vertices)assert(std::isfinite(dot(v.position,v.position)));
                    }else assert(view.player.parts[people::Hands].vertices.empty());
                    poses++;
                }
                observations++;
            }
            live.reset();assert(!live.observed[side].valid && !live.trackers[side].pinched);
        }
    }
    for(int side:{left,right})for(bool loss:{false,true}){
        Session s;Interface ui;xr::Pocket pack;xr::HandFrame input;
        s.mode=Entry::Field;s.page=Page::Satchel;ui.draw(s);s.elapsed=1.;ui.draw(s);
        auto& fruit=s.kept.fruit;fruit.hand=side;fruit.stowed=false;
        const auto target=xr::Pocket::centre(ui.plane,0);
        auto feed=[&](handtest::Grip form,bool tracked){
            auto j=handtest::pose(side,{},form).h;
            const auto from=(j[4]+j[8])*.5;
            for(auto& p:j)p=p+target-from;
            Command c;c.physical=true;input.begin();s.elapsed+=1./60.;
            auto event=input.sample(s,c,side,j,s.head(),s.elapsed,tracked,true);
            bool consumed=pack.process(s,ui,side,c.palms[side],event==hands::Action::Press,event==hands::Action::Release);
            s.stepObjects(c,1./60.,true);
            return consumed;
        };
        fruit.pose.p=target;fruit.offset={};
        assert(!feed(handtest::Grip::Fist,true) && fruit.hand==side);
        const auto before=s.kept.revision;
        assert(feed(handtest::Grip::Open,!loss)==!loss);
        assert(fruit.hand<0 && fruit.stowed==!loss && s.kept.revision==before+unsigned(!loss));
        feed(handtest::Grip::Open,true);
        assert(s.kept.revision==before+unsigned(!loss));
    }
    for(int role:{0,1})for(int side:{left,right}){
        Session s;Interface ui;xr::Pocket bag;xr::HandFrame input;
        s.equipped=Tool::Palm;s.mode=Entry::Field;s.page=Page::Satchel;s.kept.fruit.stowed=true;
        ui.draw(s);s.elapsed=.6;ui.draw(s);
        auto& apple=s.kept.fruit;
        const V start=xr::Pocket::centre(ui.plane,0);
        auto& rig=cast.handRig(role,side);
        const V pull=unit(s.head()-start);
        for(int i=0;i<=70;i++){
            using Rig=people::Cast;
            const double grip=smooth((i-9.)/9.),d=.098*smooth((i-27.)/40.);
            const auto joints=rig.script(handrig::Pose::Pinch,{},Rig::source(Y),Rig::source(side?-X:X),float(grip));
            const V centre=Rig::game((joints[4]+joints[8])*.5f);
            hands::Landmarks raw;
            for(int j=0;j<21;j++)raw[j]=start+pull*d+(Rig::game(joints[j])-centre)*1.18;
            s.elapsed+=1./90.;Command cmd;cmd.physical=true;
            input.begin();
            const auto edge=input.sample(s,cmd,side,raw,s.head(),s.elapsed,true);
            auto& hand=cmd.palms[side];
            bag.process(s,ui,side,hand,edge==hands::Action::Press,edge==hands::Action::Release);
            if(apple.hand!=side)hand={};
            s.stepObjects(cmd,1./90.,true);
            ui.draw(s);bag.sync(ui,s);
            if(apple.hand==side){
                const auto& sample=input.observed[side];
                const V seat=apple.inPalm(sample).p;
                assert(length(apple.pose.p-seat)<.0001);
                V pad,normal;assert(Apple::palmAnchor(sample,pad,normal));
                assert(std::abs(apple.density(apple.pose.local(pad)))<.005);
                assert(bag.visible.index!=0 && !bag.count(s,0));
            }
        }
        assert(apple.hand==side && !apple.stowed);
    }
    std::cerr<<"Palm: seated samples "<<rests<<" | skin probes "<<probes<<" | penetration samples "<<inside
        <<" | vertex min mm "<<1000.*vertexGap<<" | triangle min mm "<<1000.*minGap
        <<" | finger length error mm "<<1000.*maxLinkError<<std::endl;
    assert(rests>=32 && probes>1000000 && !inside && maxLinkError<.00001);
    std::cout<<"PASS four role-specific satchel pulls, palm support, single ownership and matching last pose\n";
    std::cout<<"PASS tracked curl-to-open return and lost-hand cancellation for both hands\n";
    std::cout<<"PASS "<<observations<<" identical OpenXR and rig pose/gesture/contact/ownership samples, "
             <<poses<<" dressed views with both roles and both hands, skin, release, loss\n";
}
