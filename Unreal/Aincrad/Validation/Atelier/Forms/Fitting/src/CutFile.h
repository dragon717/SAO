#pragma once
#include "Wear/Cloth.h"
#include <set>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <stdexcept>
namespace ain::wear {
inline Tailoring readCut(std::string path,bool lady){
    auto d=Tailoring::fitted(lady);
    std::ifstream stream(path);std::string line;
    if(!stream)throw std::runtime_error("No pattern file "+path);
    std::set<std::string> fields;
    while(std::getline(stream,line)){
        auto after=line.find('#');
        if(after!=std::string::npos)line.resize(after);
        std::istringstream in(line);std::string tag,extra;double value=0;
        if(!(in>>tag))continue;
        if(!(in>>value)||!std::isfinite(value)||in>>extra||!fields.insert(tag).second)
           throw std::runtime_error("Malformed or repeated field "+tag);
        double v=value*.001;
        if(tag=="waistHalfWidth")d.waistX=v;
        else if(tag=="waistHalfDepth")d.waistY=v;
        else if(tag=="aboveHip")d.aboveHip=v;
        else if(tag=="front")d.front=v;
        else if(tag=="back")d.back=v;
        else if(tag=="flare")d.flare=v;
        else if(tag=="fold")d.fold=v;
        else if(tag=="openingDeg")d.opening=value*pi/180.;
        else if(tag=="sideSeam")d.sideSeam=v;
        else if(tag=="backSeam")d.backSeam=v;
        else if(tag=="sleeveEase")d.sleeveEase=v;
        else if(tag=="seamAllowance")d.allowance=v;
        else if(tag=="turnUnder")d.turnUnder=v;
        else throw std::runtime_error("Unknown field "+tag);
    }
    if(!d.valid()||fields.empty())throw std::runtime_error("Invalid or empty cut "+path);
    return d;
}
struct PaperSheet {
    struct Mark{double x,y;};
    std::ofstream out;
    int width=1980,height=1210;
    explicit PaperSheet(const std::string& file):out(file){
        if(!out)throw std::runtime_error("pattern output");
        out<<std::fixed<<std::setprecision(3);
        out<<"<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 "<<width<<" "<<height<<"\" width=\""<<width<<"mm\" height=\""<<height<<"mm\">\n"
              "<defs><pattern id=\"grid\" width=\"20\" height=\"20\" patternUnits=\"userSpaceOnUse\"><path d=\"M0 20V0H20\" stroke=\"#bfcbcd\" fill=\"none\" stroke-width=\".42\"/></pattern></defs>\n"
              "<rect width=\"100%\" height=\"100%\" fill=\"#fbfaf5\"/><g font-family=\"PingFang SC, sans-serif\" fill=\"#142832\">\n";
    }
    void text(double x,double y,int size,const std::string& label,const char* rgb="#173544",const char* anchor="start"){
        out<<"<text x=\""<<x<<"\" y=\""<<y<<"\" fill=\""<<rgb<<"\" font-size=\""<<size<<"\" text-anchor=\""<<anchor<<"\">"<<label<<"</text>\n";
    }
    void path(const std::vector<Mark>& xy,bool closed,const char* stroke,double w,const char* fill="none",bool broken=false){
        out<<"<path d=\"";for(unsigned i=0;i<xy.size();i++)out<<(i?"L":"M")<<xy[i].x<<" "<<xy[i].y;
        if(closed)out<<"Z";
        out<<"\" fill=\""<<fill<<"\" stroke=\""<<stroke<<"\" stroke-width=\""<<w<<"\" stroke-linejoin=\"round\"";
        if(broken)out<<" stroke-dasharray=\"6 4\"";
        out<<"/>\n";
    }
    void piece(const Pattern& p,unsigned first,int w,int h,double X,double Y,bool flip,const std::string& label){
        std::vector<Mark> sewing,edge;
        auto mark=[&](int i,int j){
            auto& a=p.vertices[first+i+j*w];return Mark{X+a.x*1000*(flip?-1:1),Y+a.y*1000};
        };
        for(int i=0;i<w;i++)sewing.push_back(mark(i,0));
        for(int j=1;j<h;j++)sewing.push_back(mark(w-1,j));
        for(int i=w-2;i>=0;i--)sewing.push_back(mark(i,h-1));
        for(int j=h-2;j>0;j--)sewing.push_back(mark(0,j));
        // Offset the closed sewing line along adjacent outward normals. The
        // return allowance is stored separately for the lower edge.
        auto unit2=[](Mark a,Mark b){double x=b.x-a.x,y=b.y-a.y,r=std::max(.0001,std::hypot(x,y));return Mark{y/r,-x/r};};
        int n=int(sewing.size());
        for(int i=0;i<n;i++){
            Mark a=sewing[(i+n-1)%n],b=sewing[i],c=sewing[(i+1)%n];
            Mark l=unit2(a,b),r=unit2(b,c);
            double factor=(flip?-1:1)*1000./std::max(.5,1.+l.x*r.x+l.y*r.y);
            double widthMM=p.cut.allowance;
            if(i>=w+h-2&&i<=w+h-2+w-1)widthMM=p.cut.turnUnder;
            edge.push_back({b.x+(l.x+r.x)*widthMM*factor,b.y+(l.y+r.y)*widthMM*factor});
        }
        path(edge,true,"#183a47",1.9,"#f3f2e8");
        path(sewing,true,"#a05236",1.2,"url(#grid)",true);
        for(int j=1;j<h-1;j++){
            std::vector<Mark> row;
            for(int i=0;i<w;i++)row.push_back(mark(i,j));
            path(row,false,"#96aaa6",.55);
        }
        for(int i=1;i<w-1;i++){
            std::vector<Mark> col;
            for(int j=0;j<h;++j)col.push_back(mark(i,j));
            path(col,false,"#96aaa6",.55);
        }
        for(auto& s:p.links)if(s.type==EdgeKind::Stitch)for(auto idx:{s.a,s.b})if(idx>=first&&idx<first+w*h){
            auto k=idx-first;auto m=mark(k%w,k/w);
            out<<"<circle cx=\""<<m.x<<"\" cy=\""<<m.y<<"\" r=\"3.8\" fill=\"#197668\"/>\n";
        }
        text(X,Y-24,20,label,"#163c48","middle");
        auto l=mark(0,0),r=mark(w-1,0);
        text(X,Y+35,15,std::to_string(int(std::round(std::abs(l.x-r.x))))+" mm","#224658","middle");
        auto dir=mark((w-1)/2,h/2);
        path({{dir.x,dir.y-26},{dir.x,dir.y+26},{dir.x-6,dir.y+16},{dir.x,dir.y+26},{dir.x+6,dir.y+16}},false,"#29596c",2.1);
    }
    void draw(const Cloth& c,const std::string& title){
        const auto& p=c.pattern;const auto& d=p.cut;
        text(51,62,36,title);
        text(1925,59,20,"数字裁片    /    缝合与解算    /    毫米","#416272","end");
        path({{52,87},{1926,87}},false,"#345769",1.4);
        const std::string labels[]={"左前片","左后片","右前片","右后片","左上袖","左下袖","右上袖","右下袖"};
        for(int i=0;i<4;i++){
            double x=253+i*491;
            piece(p,p.at(i,0,0),d.guides,d.rows,x,153,i<2,labels[i]);
            auto& arm=c.sleeves[i/2][i%2];
            auto paper=arm.paper;paper.cut=d;
            piece(paper,0,Sleeve::width,Sleeve::height,x,806,i<2,labels[4+i]);
        }
        path({{53,1147},{1925,1147}},false,"#345769",1.1);
        text(53,1187,20,"实线为裁边，虚线为缝线，绿点为缝合约束。上沿宽度按缝线量取，箭头指向下摆或袖口。");
        path({{1802,1180},{1902,1180}},false,"#193b48",2.4);
        text(1852,1172,13,"100 mm","#193b48","middle");
        out<<"</g></svg>\n";
    }
};
}
