#pragma once
#include "Study.h"
#include "Neutral.h"
namespace study {
struct Design {
    const char *source[4];
    double ratio[4];
    // Face width, gonial taper, midface length, eye width / height, outer
    // corner lift in mm, alar width, nose projection in mm, mouth, neck.
    double width,jaw,length0,eyeX,eyeZ,tilt,nose,tip,mouth,neck;
};
inline constexpr Design roster[]={
    {{"Aera","Vivian","Tuya","Jelena"},{.39,.15,.185,.275}, .984,.94,.965,1.175,1.205,1.16,.893,1.12,.957,.927},
    {{"Tuya","Aera","Jelena","Ada"},{.326,.231,.308,.135},1.013,.938,.93,1.194,1.242,.66,.921,.33,1.031,.899},
    {{"Aera","Vivian","Tuya","Celeste"},{.58,.163,.188,.069},.958,.917,.954,1.173,1.256,1.24,.867,1.73,.943,.905},
    {{"Vivian","Jelena","Aera","Tuya"},{.31,.295,.164,.231},.987,.967,.992,1.128,1.135,.48,.922,1.41,1.016,.951},
    {{"Kelvin","Bruce","Mateo","Aera"},{.456,.186,.215,.143},.976,.969,.964,1.154,1.245,1.14,.885,.63,1.01,.966},
    {{"Kelvin","Aera","Jelena","Tuya"},{.499,.19,.177,.134},.98,.914,.955,1.179,1.324,.49,.839,1.02,1.056,.914},
    {{"Kelvin","Mateo","Aera","Bruce"},{.449,.294,.18,.077},.949,.934,.971,1.18,1.222,1.97,.839,1.59,.966,.946},
    {{"Aera","Kelvin","Vivian","Mateo"},{.287,.28,.174,.259},.949,.916,.963,1.165,1.176,1.76,.82,1.40,1.011,.907}
};
struct Paired {
    Part head,body;
    double sourceHeight=0.;
    int number=-1;
    V center{};
    std::array<V,2> pupils{};
    void blendSources(const Path& dir,int index){
        const auto& d=roster[index];number=index;
        auto build=[&](Part& dest,const string& part){
            dest.load(dir/(d.source[0]+part+".mhs"));
            for(auto& v:dest.points)v.position=v.position*d.ratio[0];
            for(auto& b:dest.skeleton)b.position=b.position*d.ratio[0];
            for(int k=1;k<4;++k){
                Part donor;donor.load(dir/(d.source[k]+part+".mhs"));
                ensure(dest.points.size()==donor.points.size()&&dest.faces.size()==donor.faces.size(),"different vertex layout");
                for(size_t j=0;j<dest.faces.size();++j){
                    const auto& a=dest.faces[j];const auto& b=donor.faces[j];
                    ensure(a.a==b.a&&a.b==b.b&&a.c==b.c&&a.material==b.material,"topology mismatch");
                }
                for(size_t j=0;j<dest.points.size();++j)
                    dest.points[j].position=dest.points[j].position+donor.points[j].position*d.ratio[k];
                for(auto& b:dest.skeleton)b.position=b.position+donor.pivot(b.name)*d.ratio[k];
            }
        };
        build(head,"Head");build(body,"Body");
        // Single global scale before local sculpting. Feet stay on z = 0.
        double floor=2.,crown=0.;
        for(auto& a:body.points)floor=std::min(floor,a.position.z);
        for(auto& a:head.points)crown=std::max(crown,a.position.z);
        sourceHeight=crown-floor;
        double scale=neutral::cast[index].height/sourceHeight;
        for(auto* part:{&head,&body}){
            for(auto& v:part->points)v.position=(v.position-Z*floor)*scale;
            for(auto& b:part->skeleton)b.position=(b.position-Z*floor)*scale;
        }
        pupils=head.eyes();
        center=(pupils[0]+pupils[1])*.5;
    }
    V shape(V world)const{
        using neutral::bell;using neutral::blend;using neutral::ramp;
        const auto& d=roster[number];const bool lady=number<4;
        V q=world-center;
        double x=std::abs(q.x),y=q.y,z=q.z;
        const double anterior=ramp(-.067,-.011,y);
        const double skull=ramp(-.161,-.083,z);
        const double jaw=ramp(-.018,-.069,z)*ramp(-.14,-.095,z);
        const double socket=ramp(.002,.014,x)*bell(x,.032,.031)*bell(z,.0,.027)*anterior;
        const double mouth=bell(x,0,.028)*bell(z,-.059,.014)*anterior;
        const double nasal=bell(x,0,.018)*bell(z,-.031,.028)*anterior;
        const double bridge=bell(x,0,.0118)*bell(z,-.016,.027)*anterior;
        const double brow=bell(x,.031,.028)*bell(z,.020,.013)*anterior;
        const double cheek=bell(x,.045,.021)*bell(z,-.021,.027)*anterior;
        const double lower=ramp(.002,-.051,z);
        const double neck=ramp(-.237,-.160,z)*(1.-ramp(-.11,-.085,z))*ramp(.103,.048,x);
        const V eye=pupils[q.x>0?1:0]-center;
        double side=q.x>0?1.:-1.;
        // The brow and cheek move in broad bands. The eye cavity, nose
        // base and lips retain independent curvature at conversational scale.
        double softness=number==1||number==5?.95:number==3||number==4?.42:.67;
        double cheekbone=ramp(.038,.065,x)*bell(z,-.017,.036)*anterior;
        double lowerFace=bell(z,-.073,.042)*ramp(-.129,-.027,y);
        double corner=bell(z,-.075,.034)*ramp(.024,.056,x)*ramp(-.123,-.028,y);
        q.x*=1.+(d.width-1.)*skull+(d.neck-1.)*neck-.037*cheekbone;
        q.x*=1.-.039*bell(z,.0,.055)*ramp(.060,.092,x);
        q.x*=1.+(d.jaw-.966)*lowerFace-(lady?.076:.103)*corner;
        q.x*=1.-(lady?.073:.101)*ramp(.022,.047,x)*bell(z,-.095,.029)*ramp(-.11,-.025,y);
        q.z+=((d.length0-1.)-.078)*z*lower*skull*anterior;
        q.x*=1.+(d.mouth-.988)*mouth-(1.-d.nose+.091)*nasal;
        q.x+=((q.x-eye.x)*(d.eyeX-(lady?.898:.874))+side*.00045)*socket;
        q.z+=socket*((z-eye.z)*(d.eyeZ-(lady?.926:.986))+d.tilt*.0011*(x-.032)/.017);
        q.z-=socket*ramp(-.003,.007,z)*((number==1||number==5)?.00031:.00087);
        q.y+=nasal*.001*(d.tip-.35)+bridge*(lady?.0028:.0036)+.00065*cheek+.00053*brow;
        q.y+=.0017*bell(x,.035,.028)*bell(z,-.016,.016)*anterior;
        q.y+=(.0028+.0011*softness)*bell(x,.035,.032)*bell(z,-.042,.037)*anterior;
        q.x*=1.+.055*softness*bell(z,-.047,.028)*ramp(-.055,.009,y);
        q.y-=.0013*bell(z,-.032,.017)*bell(x,.016,.021)*anterior;
        q.z+=bell(z,-.042,.018)*anterior*bell(x,0,.022)*.00218;
        q.y+=.0018*anterior*bell(z,-.090,.017)*bell(x,0,.025);
        q.y-=jaw*anterior*.0021;
        q.y+=mouth*(lady?-.0012:-.0015);
        q.z-=mouth*(z+.058)*.161;
        q.z+=mouth*ramp(.003,.022,x)*(number==1||number==5?.0032:.0017);
        // Keep a rounded occiput. Profile variation is concentrated above
        // the nuchal insertion rather than pulling the whole neck forward.
        q.y-=(1.-anterior)*bell(z,.033,.062)*.0028*skull;
        return center+q;
    }
    void evenContours(){
        vector<vector<I>> adjacent(head.points.size());
        for(const auto& f:head.faces)if(f.material==0){
            adjacent[f.a].push_back(f.b);adjacent[f.b].push_back(f.c);adjacent[f.c].push_back(f.a);
        }
        vector<double> mask(head.points.size());
        for(size_t i=0;i<mask.size();++i){
            auto a=head.points[i].position-center;
            double x=std::abs(a.x);
            double region=neutral::ramp(-.070,-.015,a.y)*neutral::ramp(-.111,-.086,a.z)*
                          neutral::ramp(.061,.032,a.z)*neutral::ramp(.079,.061,x);
            double eye=neutral::bell(x,.032,.025)*neutral::bell(a.z,0,.012);
            double lip=neutral::bell(x,0.,.029)*neutral::bell(a.z,-.052,.010);
            double nose=neutral::bell(x,0.,.02)*neutral::bell(a.z,-.032,.011);
            mask[i]=region*(1.-std::max({eye,lip,.69*nose}));
        }
        vector<V> next(head.points.size());
        for(int iteration=0;iteration<12;++iteration){
            for(size_t i=0;i<mask.size();++i){
                V point=head.points[i].position;
                next[i]=point;if(mask[i]<.001 || adjacent[i].empty())continue;
                V d{};for(auto j:adjacent[i])d=d+head.points[j].position-point;
                next[i]=point+d*(.415*mask[i]/double(adjacent[i].size()));
            }
            for(size_t i=0;i<mask.size();++i)head.points[i].position=next[i];
        }
    }
    void refine(){
        for(auto* part:{&head,&body}){
            for(auto& point:part->points)point.position=shape(point.position);
            for(auto& joint:part->skeleton)joint.position=shape(joint.position);
            part->normals();
        }
        evenContours();head.normals();
        pupils=head.eyes();center=(pupils[0]+pupils[1])*.5;
    }
};
}
