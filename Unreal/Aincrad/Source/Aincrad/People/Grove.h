#pragma once
#include "People/Performance.h"
#include <cmath>
#include <cstring>
namespace ain::plants {
struct Grove {
    struct Point { float x,y,z,nx,ny,nz,u,v; };
    struct Part {std::vector<Point> points;std::vector<uint32_t> faces;};
    Part parts[10];
    bool load(const void* data,size_t n){
        if(!data||n<4||std::memcmp(data,"GRV1",4))return false;
        const auto* p=static_cast<const unsigned char*>(data)+4;n-=4;
        Grove temp;
        for(auto& part:temp.parts){
            uint32_t a,b;
            if(n<8)return false;
            std::memcpy(&a,p,4);std::memcpy(&b,p+4,4);p+=8;n-=8;
            if(!a||!b||a>100000||b>600000||b%3||n<a*sizeof(Point)+b*4)return false;
            part.points.resize(a);part.faces.resize(b);
            std::memcpy(part.points.data(),p,a*sizeof(Point));p+=a*sizeof(Point);n-=a*sizeof(Point);
            std::memcpy(part.faces.data(),p,b*4);p+=b*4;n-=b*4;
            for(auto i:part.faces)if(i>=a)return false;
            for(auto q:part.points)if(!(std::abs(q.x)<16&&std::abs(q.y)<16&&std::abs(q.z)<16&&q.u>=0&&q.u<=1&&q.v>=0&&q.v<=1&&std::abs(q.nx*q.nx+q.ny*q.ny+q.nz*q.nz-1)<.01))return false;
        }
        if(n)return false;
        *this=std::move(temp);return true;
    }
    void add(ain::people::Mesh& mesh,int species,ain::V position,double h,double yaw,bool detailed)const{
        if(species<0||species>3||!(h>0))return;
        // Sink the bare stem and spread the crown. Keep both atlas LODs in the same frame.
        const bool shrub=species==3;
        const double width=shrub?1.86:1.,depth=shrub?1.48:1.,rise=shrub?1.58:1.;
        int k=shrub?(detailed?0:1):species==2?4+int(std::abs(std::sin(yaw*31.7))*5.999):species*2+(detailed?0:1);
        const auto& part=parts[k];auto start=uint32_t(mesh.vertices.size());
        double c=std::cos(yaw),s=std::sin(yaw);
        for(auto q:part.points){
            V point{c*q.x-s*q.y,s*q.x+c*q.y,q.z},normal{c*q.nx-s*q.ny,s*q.nx+c*q.ny,q.nz};
            if(shrub){
                point={c*q.x*width-s*q.y*depth,s*q.x*width+c*q.y*depth,(q.z-.38)*rise};
                normal=unit({c*q.nx/width-s*q.ny/depth,s*q.nx/width+c*q.ny/depth,q.nz/rise});
            }
            mesh.add({position+point*h,normal,q.u,q.v,0xffffff,.84f,0});
        }
        for(auto i:part.faces)mesh.indices.push_back(start+i);
    }
};
}
