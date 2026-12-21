#include "FieldPortrait.h"
using namespace studioPhoto;
int main(int argc,char** argv){
    assert(argc==3);Portrait studio(argv[1]);std::string stem=argv[2];
    constexpr int w=490,h=518;
    Workshop camera(w,h,2,1536);
    Plate tile(w,h),sheet(w*4,h*2);
    for(int role:{0,1}){
        Traveler actor;
        assert(studio.read(role?"Traveler1":"Traveler0",actor));
        for(int hand:{0,1})for(int form=2*role;form<2+2*role;++form){
            Person traveller;traveller.wardrobe.enabled=true;
            auto& cast=studio.cast;
            assert(cast.player(traveller,actor,form==3?22:8,.365,{},0.,.01,false,form==3?Tool::Spell:Tool::Sword,hand));
            Weapon arm=traveller.prop;assert(arm.held());arm.form=BladeForm(form%3);
            const Pose from{arm.center,{arm.across,cross(arm.axis,arm.across),arm.axis}};
            Geometry g;Model model;
            arm.center={};arm.across=X;arm.axis=Z;
            drawWeapon(model,arm);
            auto& palms=traveller.parts[Hands];Mesh one;
            const auto count=palms.vertices.size()/2;
            for(size_t i=0;i<palms.vertices.size();++i){
                auto v=palms.vertices[i];v.position=from.local(v.position);v.normal=from.r.local(v.normal);
                v.color=role?0xe8c7b0:0xd5b39d;
                one.add(v);
            }
            for(size_t i=0;i<palms.indices.size();i+=3){
                if((palms.indices[i]<count)!=(hand==0))continue;
                one.tri(palms.indices[i],palms.indices[i+1],palms.indices[i+2]);
            }
            Portrait::surface(g,one);
            // Show the matching articulated sleeve, not a detached test hand.
            const auto& b=traveller.pose;
            Mesh sleeve;
            wear::Tailor tailor(sleeve,b,traveller.wardrobe.solver,traveller.wardrobe.kit,true);
            tailor.sleeves(hand);
            for(auto& v:sleeve.vertices){
                v.position=from.local(v.position);v.normal=from.r.local(v.normal);
            }
            Portrait::surface(g,sleeve);
            Portrait::prop(g,model);
            Camera cam;cam.center=Z*.023;cam.span=.344;
            cam.eye=cam.center+V{hand?-1.53:1.53,hand?-1.02:1.02,.34};
            cam.floor=0;cam.shadowSpan=.43;
            camera.paint(g,cam,tile);sheet.insert(tile,form*w,hand*h);
            V wrist=from.local(traveller.pose.wrist[hand]);
            std::cout<<"role="<<role<<" hand="<<hand<<" form="<<form<<" wrist="<<wrist.x<<","<<wrist.y<<","<<wrist.z<<"\n";
        }
    }
    sheet.png(stem+".png");
}
