#pragma once
#include "Geography.h"
#include <cstdint>

namespace ain::land {

// 生态群落类别：供地形地表着色、3D 崖岩锚固与 BiomeFlora 植被管线共享同一分类标准。
enum class BiomeKind : uint8_t {
    Meadow = 0,     // 阳光缓坡草甸
    Broadleaf = 1,  // 河谷/迎风湿润阔叶林
    Conifer = 2,    // 中高海拔/背风干燥针叶林
    Wetland = 3,    // 湖岸与溪流浅滩湿地
    AlpineRock = 4, // 陡坡露岩/高山岩坡
    RoadVerge = 5   // 主干道/岔路路肩与坡坎过渡带
};

// 道路距离查询结果：统一覆盖主干道 route[] 与全部岔路 spurs[]。
struct RoadQuery {
    double dist = 1e6;       // 到最近道路中心线的水平距离 (m)
    double halfWidth = 5.87; // 最近道路路面半宽 (m)：主路 ~5.87，岔路 ~2.4..2.6
    double shoulderW = 2.8;  // 碎石路肩与坡坎过渡宽度 (m)
    bool isSpur = false;     // true 表示最近为岔路，false 为主干道
};

// 单点完整生境样本：作为山体、水系、道路与生态植被群落的统一真值输出。
struct Habitat {
    double height = 0;           // 地表高度 field(x, y) (m)
    V normal{0, 0, 1};           // 单位地表法线
    double slope = 0;            // 坡度 tan(theta)
    double slopeDeg = 0;         // 坡度角 (0..90 度)
    double altitude01 = 0;       // 归一化海拔 [0, 1]
    double temperature01 = 0;    // 海拔递减率气温 [0, 1]
    double moisture01 = 0;       // 地形雨影 + 湖泊/溪流汇水湿度 [0, 1]
    double sunlight01 = 0;       // 地形朝向向阳度 [0, 1]
    RoadQuery road{};            // 最近主路/岔路信息
    double lakeDist = 1e6;       // 距湖岸有符号距离 (m, <0 在湖内)
    double riverDist = 1e6;      // 距星落溪流/碧潭水岸有符号距离 (m, <0 在河道或碧潭水面内)
    double riverErosion = 0.;    // 河岸侵蚀度 (-1=凸岸白沙卵石浅滩 / +1=凹岸陡坎湿岩根)
    double riverRapids = 0.;     // 河段湍急度 (0=静潭 / 1=急流白浪)
    int riverStage = 0;          // 所属瀑布阶次 (0=非瀑布, 1=上瀑, 2=中瀑双叠, 3=下瀑跌水)
    double buildingClear = 1e6;  // 距城镇/战斗空地/栈桥/拱桥/驿站/地标的最小余量 (<0 在排斥带内)
    BiomeKind biome = BiomeKind::Meadow;
    uint32_t groundRGB = 0x5c9638; // 该点等效地表 sRGB (0xRRGGBB)，供植被根部融合
};

// 内部辅助：确定性二维宏观平滑波纹，用于在无外部纹理的纯 C++ 环境中形成自然群落斑块。
inline double biomePatchNoise(double x,double y){
    double a=std::sin(x*.0047+y*.0038)*std::cos(x*.0029-y*.0051);
    double b=std::sin(x*.0113-y*.0089+1.37)*0.5;
    double c=std::cos(x*.0217+y*.0173-0.82)*0.25;
    return std::clamp(0.5+(a+b+c)*0.34,0.,1.);
}

// 估算距湖岸的有符号水平距离（米）：<0 在湖内，0 为湖岸线，>0 在岸外。
inline double signedLakeDistance(double x,double y){
    // 湖盆长短半轴分别约为 813m / 528m，取平均等效半径 655m 将无量纲 lakeShape 折算为米。
    return (lakeShape(x,y)-1.0)*655.0;
}

// 精确查询点 (x, y) 到主干道 route[] 与全部岔路 spurs[] 的最近关系。
inline RoadQuery roadQuery(double x,double y){
    constexpr int routeN=int(sizeof(route)/sizeof(route[0]));
    double mainDist=1e9;
    // 主干道沿 y 单调递增；仅检查 y 接近的折线段以保持高频调用下的极低延迟。
    for(int i=1;i<routeN;++i){
        double y0=route[i-1].y, y1=route[i].y;
        if(y<y0-180.||y>y1+180.) continue;
        double d=segmentDist2D(x,y,route[i-1],route[i]);
        if(d<mainDist) mainDist=d;
    }
    if(mainDist>1e8){
        // 兜底：若超出快速剪枝范围，取首尾端点距离。
        mainDist=std::min(std::hypot(x-route[0].x,y-route[0].y),
                          std::hypot(x-route[routeN-1].x,y-route[routeN-1].y));
    }

    double spurHalf=2.5, spurShoulder=2.0;
    double spurDist=nearestSpurDist(x,y,&spurHalf,&spurShoulder);

    RoadQuery mainQ{mainDist, 5.87, 2.80, false};
    RoadQuery spurQ{spurDist, spurHalf, spurShoulder, true};
    // 以“距各自路面外缘的余量”做仲裁，确保在岔路口交汇处不会误判归属。
    if(spurQ.dist-spurQ.halfWidth < mainQ.dist-mainQ.halfWidth) return spurQ;
    return mainQ;
}

// 计算点 (x, y) 距所有城镇、战斗空地、栈桥、拱桥、驿站、门楼与巨石拱门落脚的最小安全余量 (<0 表示在排斥带内)。
inline double exclusionDistance(double x,double y){
    double clear=1e6;
    // 1. 首层 5000m 边界内留出安全缓冲，防止植被长出地板边缘。
    clear=std::min(clear, 4812.0-std::hypot(x,y));
    // 2. 起始主城与南城墙（以 {0,-4989} 为中心、半径 500m 城墙 + 外部广场缓冲）。
    clear=std::min(clear, std::hypot(x,y+4989.0)-522.0);
    if(y<-4455.) clear=std::min(clear, y+4455.);
    // 3. 战斗空地（origin={-92,-4336}，为近景演出区 Meadow.cpp 留出 52m 独立空地）。
    clear=std::min(clear, std::hypot(x+92.0,y+4336.0)-52.0);
    // 4. 北端托尔巴纳城镇、风车群与北迷宫塔广场。
    if(y>4240. && std::abs(x-axis(y))<230.) clear=std::min(clear, std::max(4240.-y, std::abs(x-axis(y))-230.));
    if(y>4540.) clear=std::min(clear, 4540.-y);
    // 5. 东岸木栈桥走廊（y=-2510, x∈[232,374]）及湖心岛建筑（{674,-2503}）。
    double jettyDx=std::max({230.-x, x-378., 0.});
    double jettyDy=std::max(std::abs(y+2510.)-14., 0.);
    clear=std::min(clear, std::hypot(jettyDx,jettyDy)-(jettyDx==0.&&jettyDy==0.?14.:0.));
    if(x>=230.&&x<=378.&&std::abs(y+2510.)<=14.) clear=std::min(clear, -1.);
    clear=std::min(clear, std::hypot(x-674.0,y+2503.0)-52.0);
    // 6. L2 星落青石拱桥本体与桥头灯柱保护带（防止巨树穿插桥身与桥栏）。
    double brDx=std::max(std::abs(x-bridgeCenterX)-9.5, 0.);
    double brDy=std::max(std::abs(y-bridgeCenterY)-17.5, 0.);
    if(brDx==0. && brDy==0.) clear=std::min(clear, -1.);
    else clear=std::min(clear, std::hypot(brDx, brDy));
    // 7. L5 天穹巨石拱门东西双足基础（拱心 {-145, 520}，半跨 ~38m，避开拱脚巨岩防穿模）。
    clear=std::min(clear, std::hypot(x+183.0, y-516.0)-16.0);
    clear=std::min(clear, std::hypot(x+107.0, y-524.0)-16.0);
    // 8. 沿途 16 处驿站棚屋（坐标与 Frontier.h::stops[] 一致）。
    constexpr int stops[]={-4383,-4108,-3678,-3174,-2725,-2525,-2182,-1464,-758,-381,285,926,1750,2487,3391,3782};
    for(int stop:stops){
        if(std::abs(y-stop)>24.) continue;
        int side=stop%2?-1:1;
        if(stop>-2800&&stop<-2000) side=-1;
        double sx=axis(stop)+side*10.3;
        clear=std::min(clear, std::hypot(x-sx,y-stop)-9.0);
    }
    // 9. 沿途 7 处门楼牌坊（坐标与 Context.cpp::Wayside 一致）。
    constexpr double waysides[]={-3510.,-1910.,-243.,1609.,2646.,3662.,4494.};
    for(double wy:waysides){
        if(std::abs(y-wy)>22.) continue;
        clear=std::min(clear, std::hypot(x-axis(wy),y-wy)-13.5);
    }
    // 10. 15 根首层巨型石撑柱（与 Context.cpp::F01.Piers 坐标一致）。
    for(int i=0;i<15;++i){
        double py=-3670.+i*530.8;
        if(std::abs(y-py)>75.) continue;
        double px=axis(py)+(i%2==0?1.:-1.)*(468.+216.*std::cos(i*4.67));
        if(lakeShape(px,py)<1.16) continue;
        clear=std::min(clear, std::hypot(x-px,y-py)-44.0);
    }
    return clear;
}

// 打包 sRGB 浮点色 (0..1) 到 0xRRGGBB，供植被根部融合与地表一致化使用。
inline uint32_t packRGB(double r,double g,double b){
    auto ch=[](double v){ return uint32_t(std::clamp(int(std::lround(v*255.)),0,255)); };
    return (ch(r)<<16)|(ch(g)<<8)|ch(b);
}

// 依据已采样生境计算该点的等效地表融合色 (0xRRGGBB)，与 F01.Terrain + 新一代 M_Land
// 的吉卜力明快翠绿草甸与青石古道色阶严格对齐，彻底消除旧版发灰偏暗的草根色差。
inline uint32_t computeGroundRGB(const Habitat& h){
    double r=0.40, g=0.61, b=0.23; // 默认明快阳光翠绿草甸
    switch(h.biome){
        case BiomeKind::Wetland:
            // 溪谷与翡翠湖湾湿岸：清亮嫩翠绿
            r=0.33; g=0.62; b=0.26;
            break;
        case BiomeKind::Broadleaf:
            // 樱金林冠下林荫苔地：清润森绿，保持足够明度防止草丛发黑
            r=0.31; g=0.52; b=0.22;
            break;
        case BiomeKind::Conifer:
            // 高山松柏林地：清透青松绿
            r=0.30; g=0.48; b=0.25;
            break;
        case BiomeKind::AlpineRock:
            // 青灰苔藓山岩
            r=0.42; g=0.43; b=0.41;
            break;
        case BiomeKind::RoadVerge: {
            // 青石板古道碎石路肩向鲜绿草甸平滑过渡，杜绝惨白或土黄割裂感
            double t=std::clamp((h.road.dist-h.road.halfWidth)/std::max(.5,h.road.shoulderW),0.,1.);
            r=0.46*(1.-t)+0.40*t;
            g=0.47*(1.-t)+0.58*t;
            b=0.42*(1.-t)+0.24*t;
            break;
        }
        case BiomeKind::Meadow:
        default: {
            // 向阳草坡偏明亮嫩金绿，湿润草甸偏青翠翡翠绿
            double dry=1.-h.moisture01;
            r=0.36+0.19*dry;
            g=0.60+0.04*(1.-dry)-0.02*dry;
            b=0.21+0.03*dry;
            break;
        }
    }
    // 河岸侵蚀地貌分色：凸岸（erosion<0）铺明亮白沙卵石边滩，凹岸（erosion>0）露出深褐湿润土岩陡坎。
    if(h.riverDist<6.0 && h.riverStage==0){
        if(h.riverDist<1.5){
            // 水下与贴水线白沙卵石河床（向凸岸边滩自然延伸），透出物理水焦散。
            double convexExt=std::max(0., -h.riverErosion)*0.35;
            double sandMix=1.-ramp((h.riverDist+0.4)/(2.2+convexExt*2.0));
            r=r*(1.-sandMix)+0.78*sandMix;
            g=g*(1.-sandMix)+0.75*sandMix;
            b=b*(1.-sandMix)+0.66*sandMix;
        }
        if(h.riverErosion<-0.10){
            // 凸岸白沙卵石边滩：温润暖亮砂砾，自然过渡到岸边嫩绿草甸。
            double barMask=ramp((-h.riverErosion-0.10)/0.55)*(1.-ramp((h.riverDist+0.2)/5.8));
            r=r*(1.-barMask)+0.80*barMask;
            g=g*(1.-barMask)+0.76*barMask;
            b=b*(1.-barMask)+0.65*barMask;
        }else if(h.riverErosion>0.12 && h.riverDist>-0.6){
            // 凹岸侵蚀陡坎：深暗湿褐泥岩与暴露湿岩根，拉强湾道视觉层次。
            double cutMask=ramp((h.riverErosion-0.12)/0.55)*(1.-ramp((h.riverDist+0.3)/4.6));
            r=r*(1.-cutMask)+0.27*cutMask;
            g=g*(1.-cutMask)+0.24*cutMask;
            b=b*(1.-cutMask)+0.21*cutMask;
        }
    }
    double sunLift=0.92+0.16*h.sunlight01;
    r*=sunLift; g*=sunLift; b*=sunLift;
    if(h.biome!=BiomeKind::AlpineRock && h.slopeDeg>18.){
        double rockMix=ramp((h.slopeDeg-18.)/14.);
        r=r*(1.-rockMix)+0.43*rockMix;
        g=g*(1.-rockMix)+0.44*rockMix;
        b=b*(1.-rockMix)+0.42*rockMix;
    }
    return packRGB(r,g,b);
}

// 完整生境采样：整合高度、法线、坡度、海拔递减率气温、地形雨影湿度、星落溪流水系、向阳度、道路与排斥带。
inline Habitat sampleHabitat(double x,double y){
    Habitat h;
    constexpr double eps=1.5;
    double zc=field(x,y);
    double ze=field(x+eps,y), zw=field(x-eps,y);
    double zn=field(x,y+eps), zs=field(x,y-eps);
    double dhdx=(ze-zw)/(2.*eps);
    double dhdy=(zn-zs)/(2.*eps);

    h.height=zc;
    h.normal=unit(V{-dhdx,-dhdy,1.0});
    h.slope=std::hypot(dhdx,dhdy);
    h.slopeDeg=std::atan(h.slope)*(180.0/pi);

    // 1. 海拔垂直递减率（Lapse Rate）：低谷温暖、高脊寒冷，驱动阔叶->针叶->高山岩坡演替。
    h.altitude01=std::clamp((zc-3.0)/68.0,0.0,1.0);
    double northFactor=std::clamp((y+4500.0)/9000.0,0.0,1.0);
    h.temperature01=std::clamp(1.0-h.altitude01*0.92-0.08*northFactor,0.0,1.0);

    // 2. 地形雨影效应 + 翡翠湖泊与星落溪流双水系汇水增湿。
    constexpr double wx=0.821, wy=0.571;
    double hUp1=field(x-wx*160.,y-wy*160.);
    double hUp2=field(x-wx*340.,y-wy*340.);
    double barrier=std::max(0.0,std::max(hUp1,hUp2)-zc);
    double rainShadow=std::clamp(barrier/28.0,0.0,1.0);
    double windward=std::clamp(-(dhdx*wx+dhdy*wy)*1.45,-0.32,0.42);
    h.lakeDist=signedLakeDistance(x,y);
    const RiverQuery rq=riverQuery(x,y);
    h.riverDist=rq.dist-rq.halfWidth;
    h.riverErosion=rq.erosion;
    h.riverRapids=rq.rapids;
    h.riverStage=rq.stage;
    double lakeHumid=std::exp(-std::max(0.0,h.lakeDist)/250.0)*0.48;
    double riverHumid=(h.riverDist<120.0)?std::exp(-std::max(0.0,h.riverDist)/42.0)*0.55:0.0;
    double concavity=((ze+zw+zn+zs)*0.25-zc);
    double valleyGain=std::clamp(concavity*0.18,-0.12,0.20);
    h.moisture01=std::clamp(0.47+windward-0.44*rainShadow+std::max(lakeHumid,riverHumid)+valleyGain,0.0,1.0);

    // 3. 向阳度：对照主定向光计算山坡受光冷暖倾向。
    constexpr double sx=-0.44, sy=-0.62, sz=0.65;
    double sdot=h.normal.x*sx+h.normal.y*sy+h.normal.z*sz;
    h.sunlight01=std::clamp(sdot*0.65+0.35,0.0,1.0);

    // 4. 道路距离与建筑/玩法区排斥余量。
    h.road=roadQuery(x,y);
    h.buildingClear=exclusionDistance(x,y);

    // 5. 群落分类优先级：道路与路肩 -> 陡坡/高山岩脊 -> 湖岸与溪流湿地 -> 森林/草甸生态带。
    double patch=biomePatchNoise(x,y);
    if(h.road.dist<=h.road.halfWidth+h.road.shoulderW){
        h.biome=BiomeKind::RoadVerge;
    }else if(h.slopeDeg>=27.0 || (h.altitude01>0.78 && h.slopeDeg>=17.5)){
        h.biome=BiomeKind::AlpineRock;
    }else if((h.lakeDist>=-1.0 && h.lakeDist<32.0 && zc<7.2) || (h.riverDist>=-0.5 && h.riverDist<22.0 && !rq.isWaterfall)){
        h.biome=BiomeKind::Wetland;
    }else if(h.temperature01<0.46 || (h.altitude01>0.44 && h.moisture01<0.52)){
        h.biome=(patch>0.30 || h.altitude01>0.55)?BiomeKind::Conifer:BiomeKind::Meadow;
    }else if(h.moisture01>0.46 && patch>0.34){
        h.biome=BiomeKind::Broadleaf;
    }else{
        h.biome=BiomeKind::Meadow;
    }

    h.groundRGB=computeGroundRGB(h);
    return h;
}

// 快捷查询等效地表融合色 (0xRRGGBB)，供草树根部 RVT 式融合调用。
inline uint32_t groundTintRGB(double x,double y){
    return sampleHabitat(x,y).groundRGB;
}

} // namespace ain::land
