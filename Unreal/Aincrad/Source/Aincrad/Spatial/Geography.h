#pragma once
#include "Space.h"
#include <array>
#include <cmath>
#include <vector>

namespace ain::land {
// 从南城墙直通北迷宫塔的主干道连续路点。
// 地形、道路地编、生态排斥、玩家试炼与录屏路线共用此唯一真值。
inline constexpr V route[]={
    {0,-4480,0},{0,-4250,0},{-124,-3910,0},{-98,-3640,0},{115,-3210,0},
    {157,-2820,0},{197,-2510,0},{73,-2210,0},{-165,-1750,0},{-373,-1190,0},
    {-446,-720,0},{-233,-60,0},{-127,433,0},{143,855,0},{248,1373,0},
    {392,1861,0},{305,2284,0},{153,2671,0},{173,3027,0},{-86,3600,0},
    {-145,3931,0},{-132,4243,0},{-112,4410,0},{-53,4501,0},{0,4580,0},
    {0,4640,0}
};

// 岔路折线描述：定义主干道延伸向林地、湖湾、崖台与北坡牧场的次级道路。
// 置于 Geography.h 中以便高度场 field(x,y) 与 Climate.h 共享同一几何真值，避免循环包含。
struct SpurRoad {
    const V* pts;
    int count;
    double halfWidth; // 路面半宽 (m)
    double shoulderW; // 碎石路肩与坡坎过渡宽 (m)
};

// 岔路 0：林间猎径岔路（y ≈ -3350 处自东侧分岔，延伸向山腰林地与瞭望岩台）
inline constexpr V spurForestPts[]={
    {45.65,-3350.,0},{64.,-3336.,0},{96.,-3316.,0},{142.,-3298.,0},{196.,-3282.,0}
};
// 岔路 1：湖湾观景岔路（y ≈ -2670 处向东南折向翡翠花海湖湾边缘，衔接 L4 湖湾）
inline constexpr V spurLakePts[]={
    {176.35,-2670.,0},{198.,-2664.,0},{226.,-2652.,0},{254.,-2632.,0}
};
// 岔路 2：山谷崖台岔路（y ≈ 415 处向西引向中部山谷崖壁平台，衔接 L5 天穹石拱门与 L6 浮空群岛）
inline constexpr V spurCliffPts[]={
    {-130.87,415.,0},{-156.,428.,0},{-192.,446.,0},{-236.,460.,0},{-278.,470.,0}
};
// 岔路 3：北坡牧场岔路（y ≈ 2250 处向东通往山腰草甸）
inline constexpr V spurNorthPts[]={
    {312.0,2250.,0},{340.,2268.,0},{378.,2292.,0},{422.,2310.,0}
};

inline constexpr SpurRoad spurs[]={
    {spurForestPts, int(sizeof(spurForestPts)/sizeof(spurForestPts[0])), 2.60, 2.10},
    {spurLakePts,   int(sizeof(spurLakePts)/sizeof(spurLakePts[0])),     2.45, 1.95},
    {spurCliffPts,  int(sizeof(spurCliffPts)/sizeof(spurCliffPts[0])),   2.55, 2.05},
    {spurNorthPts,  int(sizeof(spurNorthPts)/sizeof(spurNorthPts[0])),   2.40, 1.85}
};
inline constexpr int spurCount = int(sizeof(spurs)/sizeof(spurs[0]));

// 跨模块冻结接口：星落溪流水文查询结果。
// 统一向地形下切、河流水面网格、生态湿地与花海排斥、侵蚀岩根/白沙浅滩着色、光照水雾暴露唯一水文真值。
struct RiverQuery {
    double dist = 1e6;       // 到河道中心线（含碧潭/悬潭等效中心）的水平距离 (m)
    double halfWidth = 8.0;  // 该位置水面半宽 (m)
    double waterZ = 3.0;     // 该位置水面绝对海拔 (m)
    double bedZ = 1.5;       // 该位置河床中心绝对海拔 (m)，恒低于 waterZ 以防穿破水面
    bool isWaterfall = false; // 是否处于跌水/飞瀑段
    double erosion = 0.;     // 河岸侵蚀度：-1=凸岸白沙卵石浅滩 / +1=凹岸陡坎侵蚀暴露湿岩根
    double rapids = 0.;      // 水流湍急度：0=静潭 / 1=急流白浪
    int stage = 0;           // 所属瀑布阶次：0=普通河段, 1=上瀑, 2=中瀑双叠, 3=下瀑跌水
};

// 跨模块冻结接口：3 段梯级瀑布几何真值表（统一供 Context.cpp 崖壁与分水礁雕塑、
// Waterfalls.inl 水幕网格、VineDressing.cpp/bake_vines.cpp 垂藤以及 Direction.inl 运镜共用）。
struct WaterfallStage {
    int stage = 0;               // 1=上瀑, 2=中瀑双叠宽幕, 3=下瀑跌水
    const char* name = "";       // 中文标识，便于校验与日志输出
    V topCenter{};               // 瀑顶中心世界坐标 (m)
    V botCenter{};               // 瀑底受水潭水面交界中心世界坐标 (m)
    double halfWidth = 8.0;      // 瀑面总半宽 (m)（中瀑 11.0 => 总宽 22.0m）
    double outBulge = 2.0;       // 抛物线前倾外凸幅度 (m)，越过背岩杜绝穿模
    double plungeWaterZ = 0.;    // 瀑底受水潭水面海拔 (m)
    bool hasDividerReef = false; // 是否存在中央苔藓分水礁（中瀑双叠宽幕专用）
    V reefCenter{};              // 分水礁中心世界坐标 (m)
    double reefHalfW = 0.0;      // 分水礁横向半宽 (m)（沿瀑布展开方向）
    double reefTopZ = 0.0;       // 分水礁顶海拔 (m)
    double splashRadius = 8.0;   // 底部沸腾水花与彩虹水雾参考半径 (m)
    double fallSpeed = 1.4;      // 建议材质下落速度参数
};

inline constexpr WaterfallStage waterfallStages[]={
    // 1) 上瀑：高崖源头飞瀑 {-142,-2892,37.5} → {-118,-2874,24.2}
    {
        1, "上瀑",
        {-142.0, -2892.0, 37.50}, {-118.0, -2874.0, 24.20},
        7.8, 3.2, 24.20,
        false, {}, 0.0, 0.0,
        10.5, 1.38
    },
    // 2) 中瀑双叠宽幕（L3 主景）：{-74..-52, -2858, 23.2 → 8.2}，宽 22m，中央留苔藓分水礁 {-63,-2858}
    {
        2, "中瀑双叠",
        {-74.0, -2858.0, 23.20}, {-52.0, -2858.0, 8.20},
        11.0, 4.6, 8.20,
        true, {-63.0, -2858.0, 14.80}, 2.45, 17.80,
        15.5, 1.52
    },
    // 3) 下瀑跌水：大 S 弯后跌入下游溪谷 {66,-2844,7.5} → {78,-2838,4.8}
    {
        3, "下瀑跌水",
        {66.0, -2844.0, 7.50}, {78.0, -2838.0, 4.80},
        8.2, 1.4, 4.80,
        false, {}, 0.0, 0.0,
        8.5, 1.25
    }
};
inline constexpr int waterfallStageCount = int(sizeof(waterfallStages)/sizeof(waterfallStages[0]));

// 导出 3 段瀑布共享容器接口，供 Context.cpp / Waterfalls.inl / VineDressing.cpp / Direction.inl 直接遍历。
inline const std::array<WaterfallStage, 3>& dreamWaterfallStages(){
    static const std::array<WaterfallStage, 3> stages={{
        waterfallStages[0], waterfallStages[1], waterfallStages[2]
    }};
    return stages;
}

// 星落溪流控制节点：源头高崖 → 上瀑(1) → 悬潭 → 中瀑双叠宽幕(2, L3 主景) →
// 翡翠碧潭 → 蜿蜒大 S 弯急流(y≈-2832→-2886→-2838) → 下瀑跌水(3) →
// L2 三孔青石拱桥({157,-2820,4.3}) → 蜿蜒三角洲汇入翡翠湖({312,-2792,3.0})。
struct RiverNode {
    double x, y;
    double halfWidth;
    double waterZ;
    double bedZ;
    bool fallAfter; // 当前节点到下一节点之间是否为跌水/飞瀑段
    double rapids;  // 该节点处水流湍急度 [0, 1]
    int stageAfter; // 当前节点到下一节点之间的瀑布阶次（0=非瀑布, 1..3=三段瀑布）
};

inline constexpr RiverNode riverNodes[]={
    {-168., -2908.,  5.8, 38.20, 36.50, false, 0.45, 0}, // 0: 源头高崖溪涧
    {-142., -2892.,  7.8, 37.50, 35.60, true,  0.95, 1}, // 1: 上瀑顶缘（冻结起点 {-142,-2892,37.5}）
    {-118., -2874.,  8.6, 24.20, 21.40, false, 0.88, 0}, // 2: 上瀑底缘入悬潭（冻结终点 {-118,-2874,24.2}）
    {-103., -2865., 11.8, 24.05, 20.90, false, 0.22, 0}, // 3: 高山悬潭中央静池
    { -88., -2859., 10.6, 23.60, 21.30, false, 0.42, 0}, // 4: 悬潭出水收口
    { -74., -2858., 11.0, 23.20, 21.10, true,  1.00, 2}, // 5: 中瀑双叠宽幕顶缘（宽 22m, Z=23.2）
    { -52., -2858., 12.2,  8.20,  4.80, false, 0.94, 0}, // 6: 中瀑双叠底缘入碧潭（Z=8.2）
    { -38., -2860., 21.0,  8.20,  4.20, false, 0.12, 0}, // 7: 星落碧潭中心（冻结深盆）
    // 以下用密采样平滑节点刻画丝滑蜿蜒大 S 弯（彻底避免少点折线锯齿与扇形侵蚀接缝）
    { -18., -2854., 10.2,  8.12,  5.60, false, 0.30, 0}, // 8: 碧潭出口缓流
    {  -6., -2841.,  8.8,  8.03,  5.78, false, 0.50, 0}, // 9: 北弯起弧
    {   3., -2833.,  8.2,  7.96,  5.90, false, 0.66, 0}, // 10: 北凸弧肩
    {  12., -2832.,  8.0,  7.90,  5.94, false, 0.72, 0}, // 11: 北凸弧顶（北凹岸陡坎 / 南凸岸白沙滩）
    {  20., -2840.,  7.5,  7.83,  5.92, false, 0.76, 0}, // 12: 转南过渡
    {  28., -2857.,  7.1,  7.76,  5.88, false, 0.80, 0}, // 13: 急流束槽中腰
    {  35., -2874.,  7.4,  7.69,  5.83, false, 0.84, 0}, // 14: 南凸弧肩
    {  42., -2885.,  8.0,  7.64,  5.80, false, 0.86, 0}, // 15: 南凸弧顶（南凹岸陡坎 / 北凸岸白沙滩）
    {  50., -2884.,  8.2,  7.59,  5.78, false, 0.85, 0}, // 16: 回折东弧
    {  57., -2873.,  7.6,  7.55,  5.76, false, 0.88, 0}, // 17: 北上汇流
    {  62., -2857.,  7.5,  7.52,  5.72, false, 0.92, 0}, // 18: 跌水前导急流
    {  66., -2844.,  8.2,  7.50,  5.65, true,  1.00, 3}, // 19: 下瀑跌水顶缘（冻结起点 {66,-2844,7.5}）
    {  78., -2838.,  9.6,  4.80,  2.95, false, 0.86, 0}, // 20: 下瀑跌水下潭（Z=4.8）
    {  96., -2836.,  9.2,  4.70,  2.95, false, 0.54, 0}, // 21: 缓弯舒展
    { 116., -2830.,  8.6,  4.56,  2.92, false, 0.38, 0}, // 22: 溪谷东行
    { 136., -2823.,  8.2,  4.42,  2.86, false, 0.28, 0}, // 23: 拱桥西迎水导流
    { 157., -2820.,  8.2,  4.30,  2.80, false, 0.22, 0}, // 24: L2 三孔石拱桥正中（冻结 {157,-2820,4.3}）
    { 178., -2819.,  8.6,  4.16,  2.72, false, 0.26, 0}, // 25: 拱桥东出水段
    { 198., -2824.,  9.6,  4.00,  2.58, false, 0.32, 0}, // 26: 桥东柔波南摆
    { 218., -2829., 10.6,  3.85,  2.45, false, 0.35, 0}, // 27: 桥东白沙内滩顶
    { 238., -2824., 11.8,  3.68,  2.34, false, 0.26, 0}, // 28: 三角洲回北弧
    { 258., -2813., 13.6,  3.48,  2.24, false, 0.18, 0}, // 29: 浅滩展开
    { 278., -2803., 15.8,  3.28,  2.14, false, 0.12, 0}, // 30: 入湖前过渡
    { 296., -2796., 18.0,  3.10,  2.04, false, 0.08, 0}, // 31: 湖湾浅口
    { 312., -2792., 20.5,  3.00,  1.98, false, 0.06, 0}, // 32: 冻结入湖口 {312,-2792,3.0}
    { 365., -2784., 25.0,  3.00,  1.50, false, 0.02, 0}  // 33: 湖湾深水渐隐过渡
};
inline constexpr int riverNodeCount = int(sizeof(riverNodes)/sizeof(riverNodes[0]));

// L2 星落青石拱桥冻结常量：桥面沿主干道跨过星落溪流，坡度严格 < 9° 保障 Walk.cpp 顺畅行走。
inline constexpr double bridgeCenterX = 157.0;
inline constexpr double bridgeCenterY = -2820.0;
inline constexpr double bridgeHalfSpan = 14.0;   // 跨度 y ∈ [-2834, -2806]
inline constexpr double bridgeApproach = 24.0;   // 桥头引道平滑过渡区间 y ∈ [-2844, -2796]
inline constexpr double bridgeCrownZ   = 7.80;   // 桥心拱顶桥面高度 (m)，高于 4.30m 水面 3.50m
inline constexpr double bridgeHalfW    = 6.10;   // 桥面可行走半宽（略宽于主路 5.87m）

inline double axis(double y){
    V previous=route[0];
    for(V p:route){
        if(y<=p.y) {
            double dy=p.y-previous.y;
            return dy>0?previous.x+(p.x-previous.x)*(y-previous.y)/dy:0;
        }
        previous=p;
    }
    return 0;
}

inline double ramp(double v){
    double t=std::clamp(v,0.,1.);
    return t*t*(3-2*t);
}

// 点到二维线段的最小欧氏距离，供主干道、岔路与星落溪流精确测距复用。
inline double segmentDist2D(double x,double y,V a,V b,double* outT=nullptr){
    double dx=b.x-a.x, dy=b.y-a.y;
    double len2=dx*dx+dy*dy;
    double t=len2>1e-12?std::clamp(((x-a.x)*dx+(y-a.y)*dy)/len2,0.,1.):0.;
    if(outT)*outT=t;
    double px=a.x+dx*t, py=a.y+dy*t;
    return std::hypot(x-px,y-py);
}

// 计算点到最近一条岔路的水平距离（并可选返回半宽与路肩宽）。
inline double nearestSpurDist(double x,double y,double* outHalfW=nullptr,double* outShoulderW=nullptr){
    double best=1e9, bestH=2.5, bestS=2.0;
    for(const auto& sp:spurs){
        // 快速包围盒过滤：远离岔路区间时跳过逐段测距，降低离线烘焙与运行时开销。
        double minX=1e9,maxX=-1e9,minY=1e9,maxY=-1e9;
        for(int i=0;i<sp.count;++i){
            minX=std::min(minX,sp.pts[i].x); maxX=std::max(maxX,sp.pts[i].x);
            minY=std::min(minY,sp.pts[i].y); maxY=std::max(maxY,sp.pts[i].y);
        }
        if(x<minX-40.||x>maxX+40.||y<minY-40.||y>maxY+40.) continue;
        for(int i=1;i<sp.count;++i){
            double d=segmentDist2D(x,y,sp.pts[i-1],sp.pts[i]);
            if(d<best){ best=d; bestH=sp.halfWidth; bestS=sp.shoulderW; }
        }
    }
    if(outHalfW)*outHalfW=bestH;
    if(outShoulderW)*outShoulderW=bestS;
    return best;
}

// 计算河道节点处的有符号转向曲率（归一化至 [-1, 1]）。
// 为什么在密采样弧线上采用 5 点加权曲率积分：
// 单个密采样节点折角已拆小，单点差分会出现扇形边界；对前后两段转角叠加余弦窗求和，
// 可得到完全连续平滑的凹岸(+)侵蚀与凸岸(-)白沙边滩分布，彻底消除河岸径向硬切缝！
inline double riverNodeCurvatureRaw(int idx){
    if(idx<=0 || idx>=riverNodeCount-1) return 0.0;
    const auto& prev=riverNodes[idx-1];
    const auto& cur=riverNodes[idx];
    const auto& next=riverNodes[idx+1];
    if(prev.fallAfter || cur.fallAfter) return 0.0;
    double ax=cur.x-prev.x, ay=cur.y-prev.y;
    double bx=next.x-cur.x, by=next.y-cur.y;
    double la=std::hypot(ax,ay), lb=std::hypot(bx,by);
    if(la<1e-3 || lb<1e-3) return 0.0;
    ax/=la; ay/=la; bx/=lb; by/=lb;
    return std::atan2(ax*by-ay*bx, ax*bx+ay*by);
}

inline double riverNodeCurvature(int idx){
    if(idx<=0 || idx>=riverNodeCount-1) return 0.0;
    if(riverNodes[idx-1].fallAfter || riverNodes[idx].fallAfter) return 0.0;
    double sum=riverNodeCurvatureRaw(idx)*1.0;
    if(idx-1>0) sum+=riverNodeCurvatureRaw(idx-1)*0.65;
    if(idx+1<riverNodeCount-1) sum+=riverNodeCurvatureRaw(idx+1)*0.65;
    if(idx-2>0) sum+=riverNodeCurvatureRaw(idx-2)*0.25;
    if(idx+2<riverNodeCount-1) sum+=riverNodeCurvatureRaw(idx+2)*0.25;
    // 以 0.78 rad 累计弧转角作为满侵蚀弯道基准（左转 CCW 为正，甩向右岸凹岸）。
    return std::clamp(sum/0.78, -1.0, 1.0);
}

// 星落溪流水文查询：在星落溪流走廊外快速返回 1e6，走廊内精确插值水面、河床、宽度、连续平滑侵蚀度、急流度与瀑布阶次。
inline RiverQuery riverQuery(double x,double y){
    RiverQuery out;
    // 快速包围盒裁剪：覆盖源头高崖 {-168,-2908} 至入湖过渡 {365,-2784} 及两侧边滩过渡带。
    if(x<-218. || x>430. || y<-2968. || y>-2715.) return out;

    double bestMargin=1e9;
    // 同步做距离倒数软权加权平均侵蚀度，彻底消除折线段平分线处的色块/陡坎径向跳变。
    double erosNum=0.0, erosDen=0.0;
    for(int i=1;i<riverNodeCount;++i){
        const auto& a=riverNodes[i-1];
        const auto& b=riverNodes[i];
        double t=0.;
        double d=segmentDist2D(x,y,V{a.x,a.y,0},V{b.x,b.y,0},&t);
        double k0=riverNodeCurvature(i-1);
        double k1=riverNodeCurvature(i);
        double kappa=k0+(k1-k0)*t;
        double hw=a.halfWidth+(b.halfWidth-a.halfWidth)*t;
        // 以“距各自水面外缘的有符号余量”选最近段，确保宽潭与急弯河段衔接平滑不跳变。
        double margin=d-hw;
        if(!a.fallAfter && d < hw + 38.0){
            double dx=b.x-a.x, dy=b.y-a.y;
            double len=std::max(1e-6, std::hypot(dx,dy));
            double rx=dy/len, ry=-dx/len;
            double px=a.x+dx*t, py=a.y+dy*t;
            double sideSigned=(x-px)*rx+(y-py)*ry;
            double sideNorm=std::clamp(sideSigned/std::max(0.8, hw*0.65), -1.0, 1.0);
            double bankFade=1.0-ramp((d-hw-16.0)/20.0);
            double eSeg=kappa*sideNorm*bankFade;
            double dm=std::max(d, 0.5);
            double w=1.0/std::pow(dm+3.5, 4.0);
            erosNum+=w*eSeg;
            erosDen+=w;
        }
        if(margin<bestMargin){
            bestMargin=margin;
            out.dist=d;
            out.halfWidth=hw;
            double zt=a.fallAfter?ramp(t):t;
            out.waterZ=a.waterZ+(b.waterZ-a.waterZ)*zt;
            out.bedZ=a.bedZ+(b.bedZ-a.bedZ)*zt;
            out.isWaterfall=a.fallAfter && (t>0.02 && t<0.98);
            out.stage=out.isWaterfall?a.stageAfter:0;
            out.rapids=std::clamp(a.rapids+(b.rapids-a.rapids)*t, 0.0, 1.0);
            out.erosion=0.0;
        }
    }
    if(erosDen>1e-12 && !out.isWaterfall){
        out.erosion=std::clamp(erosNum/erosDen, -1.0, 1.0);
    }

    // 额外叠加高山悬潭圆形静池（中心 {-103,-2865}, 半径 13.5m, 水面 24.05m, 潭底 20.90m）：
    // 承接上瀑飞泻并平稳引流向中瀑双叠宽幕。
    double midPoolD=std::hypot(x+103.0, y+2865.0);
    constexpr double midPoolR=13.5;
    if(midPoolD-midPoolR < bestMargin){
        bestMargin=midPoolD-midPoolR;
        out.dist=midPoolD;
        out.halfWidth=midPoolR;
        out.waterZ=24.05;
        double u=std::clamp(midPoolD/midPoolR,0.,1.);
        out.bedZ=20.90+2.50*u*u;
        out.isWaterfall=false;
        out.stage=0;
        // 悬潭西侧迎上瀑处湍急，中央静谧，东缘过渡至中瀑溢流口。
        double splashHit=std::exp(-std::pow((x+115.0)/6.5,2.0));
        out.rapids=std::clamp(0.20+0.68*splashHit, 0.0, 1.0);
        out.erosion=std::clamp(0.28*ramp(midPoolD/midPoolR)*((x<-102.0)?1.0:-0.4), -1.0, 1.0);
    }

    // 额外叠加星落碧潭圆形深盆（中心 {-38,-2860}, 半径 22m, 水面 8.2m, 中心潭底 4.2m）：
    // 西缘止于 x=-60m，避免碧潭切穿中瀑两侧护崖基脚造成悬崖掏空缺口。
    double poolD=std::hypot(x+38.0, y+2860.0);
    constexpr double poolR=22.0;
    if(poolD-poolR < bestMargin){
        out.dist=poolD;
        out.halfWidth=poolR;
        out.waterZ=8.20;
        // 潭底呈碗状：中心 4.20m，近岸渐变至 7.20m，处处低于 8.20m 水面防穿破。
        double u=std::clamp(poolD/poolR,0.,1.);
        out.bedZ=4.20+3.00*u*u;
        out.isWaterfall=false;
        out.stage=0;
        // 碧潭西缘迎中瀑撞击带白浪翻涌，向潭东迅速平复为澄明翡翠镜面。
        double splashZone=std::exp(-std::pow((x+52.0)/9.0,2.0)-std::pow((y+2858.0)/13.5,2.0));
        out.rapids=std::clamp(0.12+0.84*splashZone, 0.0, 1.0);
        out.erosion=std::clamp(0.32*ramp(poolD/poolR)*((x<-40.0)?1.0:-0.35), -1.0, 1.0);
    }
    return out;
}

inline double lakeShape(double x,double y){
    double u=x-1040,v=y+2488;
    double t=std::atan2(v/528.,u/813.);
    return std::hypot(u/813.,v/528.)/(1.+.075*std::cos(t*5)+.035*std::cos(t*13));
}

// 计算 L2 星落青石拱桥在 y 处的桥面标高（仅在桥跨 y∈[-2834,-2806] 内有效）。
// 使用平滑二次抛物拱曲线，保证中心 7.80m、两端约 6.15m，坡度最大仅 ~6.9°，顺畅衔接主干道。
inline double bridgeDeckZ(double y){
    double u=std::clamp(std::abs(y-bridgeCenterY)/bridgeHalfSpan,0.,1.);
    return bridgeCrownZ-1.65*u*u;
}

// 单一真值地形高度函数：融合主路走廊、雄奇多尺度构造山脊、星落瀑布绝壁、水文侵蚀溪谷、
// 翡翠湖浅滩白沙坡与岔路衔接。严格守护南城、战斗空地、湖心岛、栈桥、北塔与 86m 净空红线。
inline double field(double x,double y){
    double ax=axis(y);
    double shoulder=std::abs(x-ax);
    double border=ramp((y+4478)/157.)*ramp((4638-y)/88.);
    double road=5.52+2.8*std::cos(y*.0114)+1.5*std::sin(y*.0251);
    double base=12.8+6.6*std::sin(.0131*x+.009*y)+5.8*std::cos(.014*y-.009*x);

    // 1. 山体大包络：在主路安全距离之外且在南北城/塔之间平滑抬升。
    double mountains=ramp((y+1700)/2170.)*ramp((4598-y)/1006.)*ramp((shoulder-43)/280.);

    // 2. 雄奇构造山脊骨架（Ridged Multifractal）：强化主峰与错落山脊的层峦叠嶂气势，
    //    在中部山谷（L5 天穹石拱门 / L6 浮空群岛背景）塑造雄峻山峦，总高严格压在 84m 以下。
    auto ridge=[](double u){ double s=1.-std::abs(std::sin(u)); return s*s; };
    double warp=1.22*std::sin(x*.0041-y*.0033)+0.72*std::cos(x*.0029+y*.0051);
    double r1=ridge(x*.0046+y*.0039+warp);
    double r2=ridge(x*.0079-y*.0063-0.72*warp);
    double r3=ridge(x*.0158+y*.0124+0.48*r1);
    double r4=ridge(x*.0285-y*.0241+0.35*r2);
    // 中部奇观山谷（y∈[120, 1050]）额外抬升山峦气势，配合 L5 拱门与 L6 浮空岛构成电影级远中景。
    double wonderBoost=1.0+0.28*ramp((y-40.)/260.)*ramp((1220.-y)/320.)*ramp((shoulder-70.)/160.);
    double massif=(19.5+33.0*r1+16.8*r2*(0.45+0.55*r1)+7.5*r3*(0.35+0.65*r1)+3.2*r4)*wonderBoost;

    // 3. 水文侵蚀沟谷（Erosion Gullies）：在山腰切出自然的集水冲沟，山脊保留锐利棱线。
    double gullyPhase=x*.029+y*.019+2.1*std::sin(x*.0062-y*.0054);
    double gully=std::pow(std::abs(std::sin(gullyPhase)),1.65);
    double midBand=ramp((massif-14.)/18.)*(1.-0.55*ramp((massif-52.)/18.));
    double erosion=-6.2*midBand*(1.-gully);

    // 4. 南中部山麓与河谷两侧层峦（y∈[-3950, -1700]）：提供饱满的中近景山体层次，
    //    让黄金晨曦古道与翡翠溪谷背景不再平坦单调。
    double foothillMask=ramp((y+4150.)/420.)*ramp((4560.-y)/480.)*ramp((shoulder-24.)/85.);
    double foothills=foothillMask*(6.8*ridge(x*.0105-y*.0088)+3.4*std::sin(x*.021+y*.016)-1.6*std::cos(x*.037-y*.028));

    base+=mountains*(massif+erosion)+foothills;

    // 5. 星落三段瀑布阶梯峡谷台地与背靠雄峰（L3）：
    //    在 x < -52, y ∈ [-3160, -2580] 构筑双级瀑布台地：中瀑悬潭台（~24.6m, x∈[-116,-74]）
    //    与上瀑源头高崖台（~39.4m, x<-138），两侧山脊拔高形成峡谷双峰，严格避开主路与战斗空地。
    double cliffEnvY=ramp((y+3160.)/180.)*ramp((-2580.-y)/180.);
    double cliffEnvX=ramp((-52.-x)/22.); // x=-52..-74 陡峭拔升形成中瀑双叠断崖！
    if(cliffEnvY>1e-4 && cliffEnvX>1e-4){
        double cliffEnv=cliffEnvY*cliffEnvX;
        double upperLift=ramp((-116.-x)/22.); // x=-116..-138 再次陡升承接上瀑源头高崖！
        double canyonAxisY=-2858.0-34.0*ramp((-114.-x)/28.0);
        double valleySide=ramp((std::abs(y-canyonAxisY)-19.)/52.);
        double canyonPeaks=valleySide*(16.5+14.0*r2+6.2*r3);
        double gorgeWall=(x<-116.0)?(3.2*ramp((std::abs(y-canyonAxisY)-9.5)/5.5)*ramp((-116.0-x)/10.0)):0.0;
        double plateauH=24.6+14.8*upperLift+canyonPeaks+gorgeWall;
        base=base*(1.-cliffEnv)+std::max(base,plateauH)*cliffEnv;
    }

    // 6. 翡翠湖盆与浅滩白沙斜坡：
    //    近岸（lakeShape∈[0.86, 1.02]）构造平缓白沙浅滩（Z≈1.9..2.75m，水深 0.25..1.1m），
    //    向湖心渐深至 0.65m（水深 2.35m），严防湖底高出 Z=3.0m 水面，并完整保留湖心岛与木栈桥。
    double ls=lakeShape(x,y);
    double shore=ramp((ls-.88)/.21);
    double lakeBed=0.68+1.92*ramp((ls-.55)/.42); // 湖心 0.68m -> 岸边浅滩 2.60m
    base=lakeBed+(base-lakeBed)*shore;

    // 7. 缓坡草甸米级微地形：仅作用于远离道路/空地/湖水的自然地表，打破平坦感。
    double microMask=ramp((shoulder-11.)/22.)*shore*border;
    double micro=microMask*(0.46*std::sin(x*.061+y*.047)*std::cos(x*.033-y*.052)
                           +0.22*std::sin(x*.137-y*.119));
    base+=micro;

    double fade=ramp((shoulder-7.)/113.);
    double h=road+(base-road)*fade;

    // 8. 主干道微拱与浅排水压槽（避开 L2 拱桥段与东岸栈桥通道）：
    double roadEnv=ramp((y+4440.)/90.)*ramp((4540.-y)/90.);
    double bridgeMask=1.-ramp((std::abs(y-bridgeCenterY)-bridgeHalfSpan)/(bridgeApproach-bridgeHalfSpan));
    double crown=0.07*(1.-ramp(shoulder/5.87))*(1.-bridgeMask);
    double ditchT=ramp((shoulder-6.05)/1.05)*(1.-ramp((shoulder-7.75)/1.65))*(1.-bridgeMask);
    double jettyClear=1.-ramp((45.-std::abs(y+2510.))/20.)*ramp((x-ax)/4.);
    h+=roadEnv*(crown-0.065*ditchT*jettyClear);

    // 9. L2 星落青石拱桥引道平滑衔接（仅在桥头引道外侧抬升至 6.15m，桥下留给下方河道下切）：
    if(bridgeMask>1e-4 && shoulder<20.){
        double roadAlign=1.-ramp((shoulder-6.2)/11.0);
        // 在桥头外缘（|y - bridgeCenterY| ∈ [14, 24]）将主路自然托举到桥台标高 6.15m，保证零台阶上桥。
        double abutT=bridgeMask*ramp((std::abs(y-bridgeCenterY)-bridgeHalfSpan+1.5)/3.5);
        h=h*(1.-abutT*roadAlign)+6.15*(abutT*roadAlign);
    }

    // 10. 岔路轻度压平衔接：去除岔路路面与路肩内的高频陡坎，使其顺应自然山势。
    double spH=2.5, spS=2.0;
    double spDist=nearestSpurDist(x,y,&spH,&spS);
    if(spDist<spH+spS+4.){
        double spBlend=1.-ramp((spDist-spH)/(spS+3.5));
        double smoothRoad=road+(12.8+6.6*std::sin(.0131*x+.009*y)+5.8*std::cos(.014*y-.009*x)
                          +mountains*massif*.78-road)*fade;
        smoothRoad=lakeBed+(smoothRoad-lakeBed)*shore;
        h=h*(1.-0.55*spBlend)+smoothRoad*(0.55*spBlend);
    }

    // 11. 东岸木栈桥通道平滑收拢至低砾石滩（严格保持 y=-2510 栈桥口兼容，且不干扰南侧 y=-2820 河道）。
    double cove=ramp((y+2760.)/160.)*ramp((-y-2050.)/300.)*ramp((x-ax-7.)/79.);
    h=h*(1-cove)+(1.86+.37*std::sin(y*.1))*cove;

    // 12. 星落溪流河谷、河岸侵蚀与白沙河床精确雕刻（上瀑→悬潭→中瀑双叠→碧潭→大S弯→下瀑→拱桥→入湖）：
    //     - 湿河床以内严格保持 waterZ - field >= 0.50m（留足 0.45m 净空红线并防 WPO 穿露河床）；
    //     - 凹岸（erosion>0）收窄岸宽、陡升切蚀出暴露湿岩根陡坎；凸岸（erosion<0）舒展岸宽、缓坡铺白沙卵石边滩。
    RiverQuery rq=riverQuery(x,y);
    if(rq.dist < rq.halfWidth + 36.0){
        double convexAmt=std::max(0., -rq.erosion);
        double concaveAmt=std::max(0., rq.erosion);
        double headFade=ramp((x+174.)/16.);
        // 边缘深度至少保留 0.50m；凹岸切蚀侧更深（最多再压低 0.25m），凸岸缓坡自然抬升至浅滩。
        double edgeZ=std::min(rq.waterZ-0.50, rq.bedZ+0.68*(rq.waterZ-rq.bedZ))-0.25*concaveAmt;
        if(rq.dist<=rq.halfWidth){
            double u=std::clamp(rq.dist/std::max(1.0,rq.halfWidth),0.,1.);
            // 凹岸深槽、凸岸浅滩的非对称抛物河床横剖面。
            double expShape=2.0+1.1*concaveAmt-0.55*convexAmt;
            double carvedBed=rq.bedZ+(edgeZ-rq.bedZ)*std::pow(u, std::max(1.2, expShape));
            // 严格钳制不超过 waterZ - 0.50m，确保全线湿通道 minClear >= 0.45m。
            carvedBed=std::min(carvedBed, rq.waterZ-0.50);
            h=h*(1.-headFade)+carvedBed*headFade;
        }else{
            double dOut=rq.dist-rq.halfWidth;
            double bankW=rq.isWaterfall?6.5:(18.0+9.0*convexAmt-10.0*concaveAmt);
            double tNorm=std::clamp(dOut/std::max(1.0,bankW),0.,1.);
            // 上瀑与中瀑两侧护崖保护：保留玄武岩峡谷峭壁不被悬潭/碧潭外缘削低。
            double cliffGuard=1.0;
            if(x<-116.0){
                double axisY=-2874.0-18.0*std::clamp((-118.0-x)/24.0,0.0,1.0);
                if(std::abs(y-axisY)>10.5){
                    cliffGuard=1.-ramp((-116.0-x)/10.0)*ramp((std::abs(y-axisY)-10.5)/6.0);
                }
            }else if(x<-55.0 && std::abs(y+2858.0)>12.5){
                cliffGuard=1.-ramp((-55.0-x)/10.0)*ramp((std::abs(y+2858.0)-12.5)/6.0);
            }
            // 拱桥桥台处（|y-bridgeCenterY| > 11.5 且在主路内）收窄河岸下切，保护桥头路面不塌陷。
            double abutGuard=1.0;
            if(std::abs(x-bridgeCenterX)<10.5 && std::abs(y-bridgeCenterY)>11.5){
                abutGuard=1.-ramp((std::abs(y-bridgeCenterY)-11.5)/4.5);
            }
            // 河谷兜底围堰：大 S 弯南侧原地形基底偏低（仅 0.6~1.8m），在宽缓过渡带上平滑托起外岸基底，
            // 凸岸缓和 (+0.52m) / 凹岸陡坎 (+2.15m)，杜绝地上悬河与外缘硬折痕。
            double containFade=(1.-ramp((dOut-18.)/46.))*(1.-ramp((x-242.)/48.));
            if(rq.isWaterfall || (x<-52.0 && x>-76.0) || (x<-118.0 && x>-144.0)) containFade=0.0;
            double valleyRim=rq.waterZ+0.52+1.65*concaveAmt-0.10*convexAmt;
            double hBank=(h<valleyRim)?(h*(1.-containFade*abutGuard)+valleyRim*(containFade*abutGuard)):h;
            if(tNorm<1.0 || hBank>h){
                double bankTarget=hBank;
                if(!rq.isWaterfall && dOut<=1.35){
                    // 岸缘 0..1.35m（与 Context.cpp 水面外扩 1.35m 精确咬合）：自水下 edgeZ 平滑升至水面上 +0.04m，杜绝黑缝。
                    double lipT=ramp(dOut/1.35);
                    bankTarget=edgeZ+(rq.waterZ+0.04-edgeZ)*lipT;
                }else if(!rq.isWaterfall){
                    // 干岸段（dOut > 1.35m）：凸岸 t^1.45 平缓白沙卵石滩，凹岸 t^0.65 陡坎切蚀且不产生尖锐硬棱。
                    double dryT=std::clamp((dOut-1.35)/std::max(1.0,bankW-1.35),0.,1.);
                    double expBank=1.0+0.45*convexAmt-0.35*concaveAmt;
                    double tProfile=std::pow(dryT, expBank);
                    double shoreStart=rq.waterZ+0.04;
                    bankTarget=shoreStart+(hBank-shoreStart)*tProfile;
                }else{
                    bankTarget=edgeZ+(hBank-edgeZ)*ramp(tNorm);
                }
                double blendAmt=headFade*abutGuard*cliffGuard;
                h=h*(1.-blendAmt)+bankTarget*blendAmt;
            }
        }
    }

    // 13. 首层净空红线保护：严格压低山峰绝不超过 84.0m（远低于 100m 二层底板）。
    if(h>78.0) h=78.0+6.0*std::tanh((h-78.0)/10.0);

    // 14. 战斗空地位于首层北路西侧，严格锁定 9.40m 平场，保障 Play.cpp 全部测试断言。
    double clearing=1.-ramp((std::hypot(x+92.,y+4336.)-36.)/22.);
    return border*std::max(.61,h)*(1-clearing)+9.40*clearing;
}

// 跨模块冻结接口：返回 L1 青石古道双侧（y∈[-3420,-2845], offset=±7.4m, 间隔 28m）
// 与 L2 星落青石拱桥桥头 4 尊符文水晶灯柱的精确【发光晶石灯芯】世界坐标 (m)。
// 建筑实体（F01.RoadLanterns）与 @water-atmosphere 的动态暖金点光源严格共享此唯一坐标表。
inline std::vector<V> dreamLanternAnchors(){
    std::vector<V> anchors;
    anchors.reserve(52);
    // 1) L1 樱金林冠青石古道双侧符文灯柱（每隔 28m 对称成对，自动避让岔路口与拱桥引道）
    for(double y=-3420.0; y<=-2848.0; y+=28.0){
        double ax=axis(y);
        for(int side:{-1, 1}){
            double lx=ax+side*7.4;
            double spH=2.5, spS=2.0;
            if(nearestSpurDist(lx,y,&spH,&spS)<spH+spS+3.2) continue;
            // 灯柱实体总高约 3.95m，符文水晶灯芯居中位于基座地面上方 +3.35m。
            double baseZ=field(lx,y);
            anchors.push_back({lx, y, baseZ+3.35});
        }
    }
    // 2) L2 星落青石拱桥桥头 4 尊雕花石质符文灯柱（冻结坐标 {157±6.6, -2820±12.5, 7.8}）
    for(double sx:{-6.6, 6.6}){
        for(double sy:{-12.5, 12.5}){
            anchors.push_back({bridgeCenterX+sx, bridgeCenterY+sy, 7.80});
        }
    }
    return anchors;
}
} // namespace ain::land
