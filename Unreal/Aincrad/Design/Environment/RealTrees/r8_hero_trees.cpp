// R8 标杆英雄树生成器（零第三方依赖 C++，生成鸡爪槭红枫 Maple 与银杏 Ginkgo）
// 设计原则（严格对应 UE 5.8–5.9 调研第 1.1–1.4、2.2 节）：
// 1. 树干与叶片物理拆离导出（SM_R8_*_Trunk + SM_R8_*_Leaves），避免未来开启 Nanite Voxels 时连续圆柱树干切面命中率不足出现破洞；
// 2. 100% 连续植物学层级：根板树基 -> 曲线主干 -> 主枝 -> 二级枝 -> 收细至 1.5~3.0mm 尖端的三级嫩梢/短枝 -> 每片叶带真实 3D 弧形叶柄严密插入枝节；
// 3. 全不透明 3D 实体叶片（BLEND_OPAQUE，零 Alpha 卡片过绘）：
//    - Maple：掌状 5/7 裂柔和曲面实体叶（拱弧 + 掌心微凹 + 脉脊 + 微波浪缘，绝无硬直尖刺）
//    - Ginkgo：双裂折扇波浪实体叶 + 长纤细弧形叶柄，按真实短枝（Short Spur）成束簇生
// 4. 分团块代理法线转移（Clump-Based Proxy Normals）：拒绝单一巨球棒棒糖，按次级叶簇拟合局部平滑椭球代理体，混合 0.65 * clumpN + 0.35 * smoothLeafN；
// 5. 严格规避 VertexColor.A（Nanite Voxels 会静默覆写 A 通道！）：
//    - R: 单叶独立老化/色偏 ID（同簇微微相关 + 个体抖动，避免彩色噪点碎斑）
//    - G: 团块内膛深度 AO（深膛 40~90 -> 外缘受光 220~255）
//    - B: 枝基/叶柄根到叶尖的风场柔性权重（枝根与树基严格为 0，防风场撕脱叶柄！）
//    - A: 固定写 255；
// 6. 归一化叶片局部 UV0 ∈ [0, 1]：叶柄基点 (0.5, 0.0)，叶尖 (0.5, 1.0)，左右边缘 u ∈ [0, 1]，供比尔-朗伯叶脉透射材质采样；
// 7. 同时导出 OBJ（保留资产可读对照）、glTF 2.0（含 POSITION/NORMAL/TANGENT/TEXCOORD_0/COLOR_0 无损进 UE 5.9 Interchange）、meta JSON，以及离线白模/微距/侧视/俯仰自审 PPM 图。

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <limits>
#include <sstream>
#include <string>
#include <sys/stat.h>
#include <vector>

namespace {

constexpr double kPi = 3.14159265358979323846;
constexpr double kGoldenAngle = 2.39996322972865332; // 黄金角 137.5077°，避免叶片沿枝重叠遮光

struct Vec2 {
    double x = 0, y = 0;
};

struct Vec3 {
    double x = 0, y = 0, z = 0;
    Vec3 operator+(const Vec3& o) const { return {x + o.x, y + o.y, z + o.z}; }
    Vec3 operator-(const Vec3& o) const { return {x - o.x, y - o.y, z - o.z}; }
    Vec3 operator-() const { return {-x, -y, -z}; }
    Vec3 operator*(double s) const { return {x * s, y * s, z * s}; }
    Vec3 operator/(double s) const { return {x / s, y / s, z / s}; }
    Vec3& operator+=(const Vec3& o) { x += o.x; y += o.y; z += o.z; return *this; }
};

struct Vec4 {
    double x = 0, y = 0, z = 0, w = 1;
};

inline double dot(const Vec3& a, const Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vec3 cross(const Vec3& a, const Vec3& b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
inline double length(const Vec3& a) { return std::sqrt(dot(a, a)); }
inline Vec3 normalize(const Vec3& a, const Vec3& fallback = {0, 0, 1}) {
    double l = length(a);
    return (l > 1e-12) ? (a / l) : fallback;
}
inline double clampd(double v, double lo, double hi) { return std::max(lo, std::min(hi, v)); }
inline double lerpd(double a, double b, double t) { return a + (b - a) * t; }
inline double smoothstep(double e0, double e1, double x) {
    double t = clampd((x - e0) / (e1 - e0), 0.0, 1.0);
    return t * t * (3.0 - 2.0 * t);
}
inline uint8_t toU8(double v) { return static_cast<uint8_t>(std::lround(clampd(v, 0.0, 1.0) * 255.0)); }

// 确定性伪随机数（SplitMix64），确保跨平台复现同一棵英雄树
struct Rng {
    uint64_t s;
    explicit Rng(uint64_t seed) : s(seed ? seed : 0x9E3779B97F4A7C15ULL) {}
    uint64_t next() {
        uint64_t z = (s += 0x9E3779B97F4A7C15ULL);
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
        return z ^ (z >> 31);
    }
    double u01() { return double(next() >> 11) * (1.0 / 9007199254740992.0); }
    double range(double a, double b) { return a + (b - a) * u01(); }
    int rangeInt(int a, int b) { return a + int(next() % uint64_t(b - a + 1)); }
};

// 从切线方向构造稳定的正交标架（平行传输时避免万向锁翻折）
inline void makeBasis(const Vec3& dir, Vec3& right, Vec3& up) {
    Vec3 d = normalize(dir);
    Vec3 ref = (std::fabs(d.z) < 0.92) ? Vec3{0, 0, 1} : Vec3{1, 0, 0};
    right = normalize(cross(ref, d));
    up = normalize(cross(d, right));
}

inline void transportBasis(const Vec3& prevT, const Vec3& nextT, Vec3& right, Vec3& up) {
    Vec3 axis = cross(prevT, nextT);
    double s = length(axis);
    double c = clampd(dot(prevT, nextT), -1.0, 1.0);
    if (s > 1e-6) {
        Vec3 k = axis / s;
        auto rot = [&](const Vec3& v) {
            return v * c + cross(k, v) * s + k * (dot(k, v) * (1.0 - c));
        };
        right = normalize(rot(right));
    }
    up = normalize(cross(nextT, right));
    right = normalize(cross(up, nextT));
}

inline double distPointToSegment(const Vec3& p, const Vec3& a, const Vec3& b) {
    Vec3 ab = b - a;
    double l2 = dot(ab, ab);
    if (l2 < 1e-14) return length(p - a);
    double t = clampd(dot(p - a, ab) / l2, 0.0, 1.0);
    return length(p - (a + ab * t));
}

// 顶点结构：统一内部 Z-up 米制表示
struct Vertex {
    Vec3 p;
    Vec3 n = {0, 0, 1};
    Vec4 t = {1, 0, 0, 1}; // 显式切线（w 为副切线手性），用于 UE Explicit Tangents 保真弯曲法线
    Vec2 uv = {0, 0};
    uint8_t r = 128, g = 255, b = 0, a = 255; // A 恒固定为 255！
};

struct Mesh {
    std::string name;
    std::vector<Vertex> verts;
    std::vector<uint32_t> indices;

    uint32_t addVert(const Vertex& v) {
        verts.push_back(v);
        return static_cast<uint32_t>(verts.size() - 1);
    }
    void addTri(uint32_t i0, uint32_t i1, uint32_t i2) {
        indices.push_back(i0);
        indices.push_back(i1);
        indices.push_back(i2);
    }
    uint32_t triCount() const { return static_cast<uint32_t>(indices.size() / 3); }

    // 重新计算平滑面积加权几何法线（用于树干管状表面或叶片原始微曲率法线）
    void computeSmoothNormals() {
        std::vector<Vec3> acc(verts.size(), {0, 0, 0});
        for (size_t i = 0; i + 2 < indices.size(); i += 3) {
            uint32_t i0 = indices[i], i1 = indices[i + 1], i2 = indices[i + 2];
            Vec3 fn = cross(verts[i1].p - verts[i0].p, verts[i2].p - verts[i0].p);
            acc[i0] += fn;
            acc[i1] += fn;
            acc[i2] += fn;
        }
        for (size_t i = 0; i < verts.size(); ++i) {
            verts[i].n = normalize(acc[i], verts[i].n);
        }
    }

    // 显式计算切线（Lengyel 方法 + Gram-Schmidt 正交化），确保导入 UE 时开启 Explicit Tangents 无接缝断层
    void computeExplicitTangents() {
        std::vector<Vec3> tan1(verts.size(), {0, 0, 0});
        std::vector<Vec3> tan2(verts.size(), {0, 0, 0});
        for (size_t i = 0; i + 2 < indices.size(); i += 3) {
            uint32_t i0 = indices[i], i1 = indices[i + 1], i2 = indices[i + 2];
            const Vec3& p0 = verts[i0].p;
            const Vec3& p1 = verts[i1].p;
            const Vec3& p2 = verts[i2].p;
            const Vec2& w0 = verts[i0].uv;
            const Vec2& w1 = verts[i1].uv;
            const Vec2& w2 = verts[i2].uv;
            Vec3 e1 = p1 - p0, e2 = p2 - p0;
            double x1 = w1.x - w0.x, x2 = w2.x - w0.x;
            double y1 = w1.y - w0.y, y2 = w2.y - w0.y;
            double det = x1 * y2 - x2 * y1;
            if (std::fabs(det) < 1e-12) continue;
            double r = 1.0 / det;
            Vec3 sdir = (e1 * y2 - e2 * y1) * r;
            Vec3 tdir = (e2 * x1 - e1 * x2) * r;
            tan1[i0] += sdir; tan1[i1] += sdir; tan1[i2] += sdir;
            tan2[i0] += tdir; tan2[i1] += tdir; tan2[i2] += tdir;
        }
        for (size_t i = 0; i < verts.size(); ++i) {
            Vec3 n = normalize(verts[i].n);
            Vec3 t = tan1[i] - n * dot(n, tan1[i]);
            if (length(t) < 1e-8) {
                Vec3 dummyU, dummyV;
                makeBasis(n, dummyU, dummyV);
                t = dummyU;
            } else {
                t = normalize(t);
            }
            double sign = (dot(cross(n, t), tan2[i]) < 0.0) ? -1.0 : 1.0;
            verts[i].t = {t.x, t.y, t.z, sign};
        }
    }
};

// 树枝样条节段记录：同时用来生成 3D 圆管网格、插叶以及几何间隙断言
struct BranchNode {
    Vec3 p;
    double r = 0.01;
    double vLen = 0.0; // 累积弧长，用于树皮纵向 UV 连续
    double windW = 0.0; // 0=主干根部锁死，越往末梢越柔性
    double ao = 0.65;
};

struct Branch {
    int order = 0; // 0=主干 1=主枝 2=二级枝 3=三级嫩梢 4=银杏短枝(Short Spur)
    int clumpId = -1; // 所属叶团 ID，用于分团块代理法线拟合
    std::vector<BranchNode> nodes;
    double maxWind = 0.0;
};

// 叶簇记录：用于将分团块法线与团块 AO 转移到同团块内部叶片
struct ClumpRecord {
    int id = 0;
    Vec3 center = {0, 0, 0};
    Vec3 radius = {0.4, 0.4, 0.3}; // 各向异性半轴，避免压成均质球
    double heightNorm = 0.5;
    std::vector<size_t> leafStartVert{};
    std::vector<size_t> leafEndVert{};
};

struct LeafAudit {
    double maxPetioleGapM = 0.0;
    double avgPetioleGapM = 0.0;
    double maxTwigTipRadiusM = 0.0;
    double minTwigTipRadiusM = 1e9;
    double avgTwigTipRadiusM = 0.0;
    uint32_t leafCount = 0;
    uint32_t petioleCount = 0;
    bool vcolAlphaAll255 = true;
    uint8_t vcolGMin = 255, vcolGMax = 0;
    double vcolGMean = 0.0;
    uint8_t vcolBTrunkBaseMax = 0;
    bool uv0InBounds = true;
    uint32_t degenCount = 0;
    Vec3 bboxMin = {1e9, 1e9, 1e9};
    Vec3 bboxMax = {-1e9, -1e9, -1e9};
    int clumpCount = 0;
};

// 沿枝条中心线按参数 u ∈ [0,1] 插值位置、切线、半径、风重、AO
inline void sampleBranch(const Branch& br, double u, Vec3& outP, Vec3& outT, double& outR, double& outWind, double& outAO) {
    if (br.nodes.size() < 2) {
        outP = br.nodes[0].p; outT = {0, 0, 1}; outR = br.nodes[0].r; outWind = br.nodes[0].windW; outAO = br.nodes[0].ao;
        return;
    }
    double f = clampd(u, 0.0, 1.0) * double(br.nodes.size() - 1);
    size_t i0 = std::min(size_t(std::floor(f)), br.nodes.size() - 2);
    double t = f - double(i0);
    const auto& a = br.nodes[i0];
    const auto& b = br.nodes[i0 + 1];
    outP = a.p + (b.p - a.p) * t;
    outT = normalize(b.p - a.p);
    outR = lerpd(a.r, b.r, t);
    outWind = lerpd(a.windW, b.windW, t);
    outAO = lerpd(a.ao, b.ao, t);
}

// 精确计算点到某条枝条全部折线段中心线的最短距离，校验零悬浮叶柄
inline double distPointToBranch(const Vec3& p, const Branch& br) {
    double best = 1e9;
    for (size_t i = 0; i + 1 < br.nodes.size(); ++i) {
        best = std::min(best, distPointToSegment(p, br.nodes[i].p, br.nodes[i + 1].p));
    }
    return best;
}

// 将一条枝条扫掠成封闭圆管网格（主干带真实根板凹凸起伏，末端收尖封口零破洞）
void emitBranchTube(Mesh& mesh, const Branch& br, int sides, bool rootFlutes, double uvScalePerM, uint8_t barkId) {
    if (br.nodes.size() < 2) return;
    std::vector<uint32_t> prevRing;
    Vec3 prevT = normalize(br.nodes[1].p - br.nodes[0].p);
    Vec3 right, up;
    makeBasis(prevT, right, up);

    for (size_t i = 0; i < br.nodes.size(); ++i) {
        const auto& nd = br.nodes[i];
        Vec3 curT;
        if (i == 0) curT = normalize(br.nodes[1].p - br.nodes[0].p);
        else if (i + 1 == br.nodes.size()) curT = normalize(br.nodes[i].p - br.nodes[i - 1].p);
        else curT = normalize(br.nodes[i + 1].p - br.nodes[i - 1].p);

        if (i > 0) transportBasis(prevT, curT, right, up);
        prevT = curT;

        double tNorm = double(i) / double(br.nodes.size() - 1);
        std::vector<uint32_t> ring;
        ring.reserve(sides + 1);

        // 主干底部加入 5~6 道苍劲有机根板（Root Buttress），向上平滑消融进圆柱躯干
        double rootEnv = rootFlutes ? std::pow(clampd(1.0 - nd.p.z / 1.15, 0.0, 1.0), 2.15) : 0.0;
        for (int s = 0; s <= sides; ++s) {
            double ang = (double(s) / double(sides)) * 2.0 * kPi;
            double rMod = 1.0;
            if (rootEnv > 1e-4) {
                double lobe = 0.5 + 0.5 * std::cos(ang * 5.0 + 0.35 * std::sin(ang * 2.0));
                double sub = 0.5 + 0.5 * std::cos(ang * 8.0 - 0.8);
                rMod += rootEnv * (0.42 * lobe + 0.14 * sub);
            }
            // 树干轻微皮棱起伏，打破机械塑料圆管
            if (br.order <= 1) {
                rMod += 0.04 * std::sin(ang * 3.0 + nd.vLen * 2.1) + 0.025 * std::cos(ang * 5.0 - nd.vLen * 3.3);
            }
            Vec3 radial = right * std::cos(ang) + up * std::sin(ang);
            double rFinal = std::max(0.0008, nd.r * rMod);
            Vec3 pos = nd.p + radial * rFinal;

            Vertex v;
            v.p = pos;
            v.n = radial;
            v.uv = {double(s) / double(sides), nd.vLen * uvScalePerM};
            // 根板凹槽稍微压暗形成自然土壤/树皮阴缝 AO
            double fluteAO = 1.0 - 0.28 * rootEnv * (1.0 - clampd((rMod - 1.0) / 0.45, 0.0, 1.0));
            double ao = clampd(nd.ao * fluteAO, 0.18, 0.96);
            // B 通道记录风场权重：主干根基与地表 0.25m 内茎基严格锁死为 0
            double windW = ((br.order == 0 && nd.p.z < 1.2) || nd.p.z < 0.25) ? 0.0 : clampd(nd.windW, 0.0, 0.85);
            v.r = barkId;
            v.g = toU8(ao);
            v.b = toU8(windW);
            v.a = 255; // 严禁占用 Alpha！
            ring.push_back(mesh.addVert(v));
        }
        if (i > 0) {
            for (int s = 0; s < sides; ++s) {
                uint32_t a0 = prevRing[s], a1 = prevRing[s + 1];
                uint32_t b0 = ring[s], b1 = ring[s + 1];
                mesh.addTri(a0, a1, b1);
                mesh.addTri(a0, b1, b0);
            }
        }
        prevRing = std::move(ring);
        (void)tNorm;
    }

    // 末梢收尖封盖，彻底杜绝任何空心断管口
    const auto& last = br.nodes.back();
    Vec3 tipDir = normalize(last.p - br.nodes[br.nodes.size() - 2].p);
    Vertex tip;
    tip.p = last.p + tipDir * (last.r * 1.15);
    tip.n = tipDir;
    tip.uv = {0.5, (last.vLen + last.r) * uvScalePerM};
    tip.r = barkId;
    tip.g = toU8(clampd(last.ao, 0.2, 0.95));
    tip.b = toU8(clampd(last.windW, 0.0, 0.85));
    tip.a = 255;
    uint32_t tipIdx = mesh.addVert(tip);
    for (int s = 0; s < sides; ++s) {
        mesh.addTri(prevRing[s], prevRing[s + 1], tipIdx);
    }
}

// 为单叶添加真实 3D 弧形叶柄（三棱圆滑柱体，2 段弯曲收细），起点严格插入枝条中心线！
void emitPetiole(Mesh& mesh, const Vec3& rootPos, const Vec3& dirInit, const Vec3& upHint,
                 double lengthM, double rBase, double rTip, double droop,
                 uint8_t leafIdR, double baseAO, double baseWind,
                 Vec3& outBladeBase, Vec3& outBladeFwd, Vec3& outBladeUp, Vec3& outBladeSide) {
    constexpr int kSegs = 2; // 2 段弯曲弧度足够刻画真实自然下垂拱弧且控制总面数
    constexpr int kSides = 3; // 极细叶柄（直径 ~1.5-2.5mm）三棱平滑法线在 0.5m 微距依然圆润立体
    Vec3 fwd0 = normalize(dirInit);
    Vec3 side = normalize(cross(fwd0, upHint), normalize(cross(fwd0, {0, 0, 1}), {1, 0, 0}));
    Vec3 up = normalize(cross(side, fwd0));

    Vec3 curP = rootPos;
    double stepLen = lengthM / double(kSegs);
    std::vector<uint32_t> prevRing;
    Vec3 prevT = fwd0;
    Vec3 ringR = side, ringU = up;

    for (int i = 0; i <= kSegs; ++i) {
        double t = double(i) / double(kSegs);
        // 自然弧形下弯：先顺叶芽向外微抬，再在叶重下柔和下垂
        Vec3 segDir = normalize(fwd0 + up * (0.12 - droop * t) - Vec3{0, 0, droop * 0.55 * t});
        if (i > 0) {
            curP += normalize(prevT + segDir) * stepLen;
            transportBasis(prevT, segDir, ringR, ringU);
        }
        prevT = segDir;
        double rad = lerpd(rBase, rTip, t);
        std::vector<uint32_t> ring;
        for (int s = 0; s < kSides; ++s) {
            double ang = double(s) * (2.0 * kPi / double(kSides));
            Vec3 radial = ringR * std::cos(ang) + ringU * std::sin(ang);
            Vertex v;
            v.p = curP + radial * rad;
            v.n = radial;
            // 叶柄 UV0 落在 (0.5, 0.00..0.055)，配合比尔-朗伯材质赋予粗实木质低透射 (~8%)
            v.uv = {0.5, 0.055 * t};
            v.r = leafIdR;
            v.g = toU8(clampd(baseAO, 0.16, 0.96));
            // 叶柄基部严格锁在所属枝条风重上（无撕裂跳脱）
            v.b = toU8(clampd(baseWind * (1.0 + 0.08 * t), 0.0, 1.0));
            v.a = 255;
            ring.push_back(mesh.addVert(v));
        }
        if (i > 0) {
            for (int s = 0; s < kSides; ++s) {
                int sn = (s + 1) % kSides;
                mesh.addTri(prevRing[s], prevRing[sn], ring[sn]);
                mesh.addTri(prevRing[s], ring[sn], ring[s]);
            }
        }
        prevRing = std::move(ring);
    }

    outBladeBase = curP;
    outBladeFwd = prevT;
    outBladeSide = normalize(ringR);
    outBladeUp = normalize(ringU);
}

// 鸡爪槭（Acer palmatum）掌状 5 裂显式峰谷 3D 曲面实体叶
// 显式在每片裂瓣放置“裂谷-叶肩-精确叶尖-叶肩-裂谷”采样点，彻底根治等角采样切平叶尖的矩形块感；
// 叠加掌心微凹、立体主脉脊与柔和下拱弧度，确保 0.5m 微距有机饱满且面数紧凑（54 tris/片，支持 ~1500 片茂密云团）
void emitMapleLeaf(Mesh& mesh, const Vec3& attachPos, const Vec3& shootDir, const Vec3& upHint,
                   double bladeSize, double petioleLen, int /*unusedLobes*/, uint8_t leafIdR,
                   double baseAO, double baseWind, Rng& rng,
                   double& outPetioleGap, const Branch& ownerBranch,
                   size_t& outStartVert, size_t& outEndVert) {
    outStartVert = mesh.verts.size();
    outPetioleGap = distPointToBranch(attachPos, ownerBranch);

    // 1. 真实 3D 弧形叶柄（直插枝节）
    Vec3 bladeBase, fwd, up, side;
    emitPetiole(mesh, attachPos, shootDir, upHint, petioleLen,
                std::max(0.0012, bladeSize * 0.0115),
                std::max(0.0008, bladeSize * 0.0078),
                rng.range(0.24, 0.48), leafIdR, baseAO, baseWind,
                bladeBase, fwd, up, side);

    // 自然俯仰/翻滚抖动，打破水平鱼骨排布感
    double pitchBias = rng.range(-0.28, 0.16);
    double rollBias = rng.range(-0.32, 0.32);
    Vec3 bFwd = normalize(fwd + up * pitchBias);
    Vec3 bSide = normalize(side * std::cos(rollBias) + up * std::sin(rollBias));
    Vec3 bUp = normalize(cross(bSide, bFwd));

    const double curlAmp = bladeSize * rng.range(0.030, 0.058);
    const double cupAmp = bladeSize * rng.range(0.032, 0.056);
    const double archAmp = bladeSize * rng.range(0.11, 0.19);
    const double asymSeed = rng.range(0.0, 6.28318);

    // 掌心枢纽（柔和微凹，消除过深折痕阴影）
    Vec3 palmCenterLocal = {0.0, 0.17 * bladeSize, -0.008 * bladeSize};
    double maxAbsX = bladeSize * 0.86;
    double maxY = bladeSize * 1.06;

    auto makeBladeVert = [&](double lx, double ly, double lz, double windFrac) -> uint32_t {
        Vertex v;
        v.p = bladeBase + bSide * lx + bFwd * ly + bUp * lz;
        v.n = bUp;
        // 严格冻结的 UV0 契约：柄基 (0.5, 0.0)，叶尖 (0.5, 1.0)，左右边缘 u ∈ [0, 1]
        v.uv = {
            clampd(0.5 + 0.48 * (lx / std::max(1e-6, maxAbsX)), 0.01, 0.99),
            clampd(0.055 + 0.935 * (ly / std::max(1e-6, maxY)), 0.055, 0.995)
        };
        v.r = leafIdR;
        double tipGlow = clampd(ly / maxY, 0.0, 1.0);
        v.g = toU8(clampd(baseAO * (0.90 + 0.18 * tipGlow), 0.16, 1.0));
        v.b = toU8(clampd(baseWind + windFrac * 0.22, 0.0, 1.0));
        v.a = 255;
        return mesh.addVert(v);
    };

    uint32_t hubIdx = makeBladeVert(palmCenterLocal.x, palmCenterLocal.y, palmCenterLocal.z, 0.08);
    uint32_t collarIdx = makeBladeVert(0.0, 0.01 * bladeSize, 0.0, 0.02);

    // 显式构建 5 裂掌状鸡爪槭（每个裂瓣：左肩 -> 精确柔和渐尖叶峰 -> 右肩 -> 深凹圆润裂谷）
    // 角度从右基 (-126°) 扫到左基 (+126°)，中央裂尖严格位于 0°
    struct LobeDef { double angDeg, len, widDeg; };
    const LobeDef lobes[5] = {
        {-104.0, 0.54 * rng.range(0.92, 1.08), 21.0},
        { -52.0, 0.84 * rng.range(0.94, 1.06), 22.0},
        {   0.0, 1.00 * rng.range(0.95, 1.05), 24.0},
        {  52.0, 0.84 * rng.range(0.94, 1.06), 22.0},
        { 104.0, 0.54 * rng.range(0.92, 1.08), 21.0},
    };
    const double sinusR[4] = {0.32, 0.34, 0.34, 0.32};

    auto polarToLocal = [&](double angDeg, double rNorm, double isVein, double edgeWave) -> Vec3 {
        double th = angDeg * kPi / 180.0;
        double rad = rNorm * bladeSize;
        double lx = std::sin(th) * rad;
        double ly = 0.14 * bladeSize + std::cos(th) * rad * 0.92;
        double arch = -archAmp * std::pow(clampd(rNorm, 0.0, 1.1), 1.6);
        double cup = cupAmp * (0.65 * std::fabs(angDeg) / 110.0 - 0.12) * clampd(rNorm, 0.0, 1.0);
        double veinRelief = 0.006 * bladeSize * isVein * clampd(rNorm, 0.0, 1.0); // 柔和微隆主脉脊，避免深沟反常高光折痕
        double wave = curlAmp * edgeWave * std::sin(th * 4.5 + asymSeed) * rNorm;
        return {lx, ly, arch + cup + veinRelief + wave};
    };

    // 内环 11 点：6 个基/裂谷 + 5 个裂瓣中脉脊
    // 外环 21 点：在每片裂瓣两侧额外插入 1 个饱满叶肩（0.64 长度、微宽），形成优雅柳叶形渐尖裂瓣！
    std::vector<uint32_t> midIdx(11);
    std::vector<uint32_t> outIdx(21);

    // 生成外环 21 点
    auto pushOut = [&](int slot, double angDeg, double rNorm, double isVein, double wave) {
        Vec3 lp = polarToLocal(angDeg, rNorm, isVein, wave);
        outIdx[slot] = makeBladeVert(lp.x, lp.y, lp.z, 0.65 + 0.35 * rNorm);
    };
    auto pushMid = [&](int slot, double angDeg, double rNorm, double isVein) {
        Vec3 lp = polarToLocal(angDeg, rNorm, isVein, 0.25);
        midIdx[slot] = makeBladeVert(lp.x, lp.y, lp.z, 0.30 + 0.22 * rNorm);
    };

    // 外环点布局：
    // [0]=右基, [1]=瓣0左肩, [2]=瓣0尖, [3]=瓣0右肩, [4]=谷0, ... [18]=瓣4尖, [19]=瓣4右肩, [20]=左基
    pushOut(0, -130.0, 0.24, 0.0, 0.3);
    pushMid(0, -124.0, 0.19, 0.0);
    for (int l = 0; l < 5; ++l) {
        double a = lobes[l].angDeg;
        double ln = lobes[l].len;
        double w = lobes[l].widDeg;
        // 饱满叶肩使鸡爪槭裂瓣呈现“中腹略宽 -> 尖端优雅收细”的真实植物轮廓，彻底消除硬直方块！
        pushOut(l * 4 + 1, a - w * 0.62, ln * 0.60, 0.25, 0.75);
        pushOut(l * 4 + 2, a,            ln,        1.00, 1.00); // 精确叶尖！
        pushOut(l * 4 + 3, a + w * 0.62, ln * 0.60, 0.25, 0.75);
        pushMid(l * 2 + 1, a,            ln * 0.50, 1.00);
        if (l < 4) {
            double sAng = 0.5 * (lobes[l].angDeg + lobes[l + 1].angDeg);
            pushOut(l * 4 + 4, sAng, sinusR[l], 0.0, 0.45);
            pushMid(l * 2 + 2, sAng, sinusR[l] * 0.72, 0.0);
        }
    }
    pushOut(20, 130.0, 0.24, 0.0, 0.3);
    pushMid(10, 124.0, 0.19, 0.0);

    // 缝合基颈与掌心扇面（共 12 个内环三角）
    mesh.addTri(collarIdx, midIdx[0], hubIdx);
    mesh.addTri(collarIdx, hubIdx, midIdx[10]);
    mesh.addTri(collarIdx, outIdx[0], midIdx[0]);
    mesh.addTri(collarIdx, midIdx[10], outIdx[20]);
    for (int i = 0; i < 10; ++i) {
        mesh.addTri(hubIdx, midIdx[i], midIdx[i + 1]);
    }
    // 缝合中外环（每半瓣 3 个三角，精确锁定肩部与尖端，共 30 个三角；必须使用全局顶点下标 midIdx/outIdx！）
    for (int l = 0; l < 5; ++l) {
        uint32_t mL = midIdx[l * 2], mTip = midIdx[l * 2 + 1], mR = midIdx[l * 2 + 2];
        uint32_t oL = outIdx[l * 4], oSL = outIdx[l * 4 + 1], oTip = outIdx[l * 4 + 2], oSR = outIdx[l * 4 + 3], oR = outIdx[l * 4 + 4];
        mesh.addTri(mL, oL, oSL);
        mesh.addTri(mL, oSL, mTip);
        mesh.addTri(mTip, oSL, oTip);
        mesh.addTri(mTip, oTip, oSR);
        mesh.addTri(mTip, oSR, mR);
        mesh.addTri(mR, oSR, oR);
    }
    // 共计：12 + 2 + 30 = 44 个叶面三角 + 12 个叶柄三角 = 56 tris/片

    outEndVert = mesh.verts.size();

    // 单叶局部平滑法线（稍后与分团块椭球代理法线融合）
    std::vector<Vec3> localN(outEndVert - outStartVert, {0, 0, 0});
    size_t vBase = outStartVert;
    for (size_t idx = mesh.indices.size(); idx >= 3; idx -= 3) {
        uint32_t i0 = mesh.indices[idx - 3], i1 = mesh.indices[idx - 2], i2 = mesh.indices[idx - 1];
        if (i0 < vBase || i1 < vBase || i2 < vBase) break;
        Vec3 fn = cross(mesh.verts[i1].p - mesh.verts[i0].p, mesh.verts[i2].p - mesh.verts[i0].p);
        localN[i0 - vBase] += fn;
        localN[i1 - vBase] += fn;
        localN[i2 - vBase] += fn;
    }
    for (size_t k = 0; k < localN.size(); ++k) {
        mesh.verts[vBase + k].n = normalize(localN[k], bUp);
    }
}

// 紧凑 3D 弧形叶柄（1 段 3 棱柱，6 tris/柄），用于新 5 树种与密银杏控制叶冠面数，起点仍直插枝条中心线！
void emitPetioleCompact(Mesh& mesh, const Vec3& rootPos, const Vec3& dirInit, const Vec3& upHint,
                        double lengthM, double rBase, double rTip, double droop,
                        uint8_t leafIdR, double baseAO, double baseWind,
                        Vec3& outBladeBase, Vec3& outBladeFwd, Vec3& outBladeUp, Vec3& outBladeSide) {
    constexpr int kSides = 3;
    Vec3 fwd0 = normalize(dirInit);
    Vec3 side = normalize(cross(fwd0, upHint), normalize(cross(fwd0, {0, 0, 1}), {1, 0, 0}));
    Vec3 up = normalize(cross(side, fwd0));
    Vec3 segDir = normalize(fwd0 - Vec3{0, 0, droop * 0.42});
    Vec3 endP = rootPos + segDir * lengthM;

    uint32_t baseRing[kSides], tipRing[kSides];
    for (int s = 0; s < kSides; ++s) {
        double ang = double(s) * (2.0 * kPi / double(kSides));
        Vec3 radial = side * std::cos(ang) + up * std::sin(ang);
        Vertex vb;
        vb.p = rootPos + radial * rBase;
        vb.n = radial;
        vb.uv = {0.5, 0.0};
        vb.r = leafIdR;
        vb.g = toU8(clampd(baseAO, 0.16, 0.96));
        vb.b = toU8(clampd(baseWind, 0.0, 1.0));
        vb.a = 255;
        baseRing[s] = mesh.addVert(vb);

        Vertex vt;
        vt.p = endP + radial * rTip;
        vt.n = radial;
        vt.uv = {0.5, 0.055};
        vt.r = leafIdR;
        vt.g = toU8(clampd(baseAO, 0.16, 0.96));
        vt.b = toU8(clampd(baseWind * 1.08, 0.0, 1.0));
        vt.a = 255;
        tipRing[s] = mesh.addVert(vt);
    }
    for (int s = 0; s < kSides; ++s) {
        int sn = (s + 1) % kSides;
        mesh.addTri(baseRing[s], baseRing[sn], tipRing[sn]);
        mesh.addTri(baseRing[s], tipRing[sn], tipRing[s]);
    }
    outBladeBase = endP;
    outBladeFwd = segDir;
    outBladeSide = side;
    outBladeUp = normalize(cross(side, segDir));
}

// 计算刚追加单片叶子/花簇的局部平滑法线
inline void computeLocalNormals(Mesh& mesh, size_t vBase, const Vec3& fallbackN) {
    size_t cnt = mesh.verts.size() - vBase;
    if (cnt == 0) return;
    std::vector<Vec3> localN(cnt, {0, 0, 0});
    for (size_t idx = mesh.indices.size(); idx >= 3; idx -= 3) {
        uint32_t i0 = mesh.indices[idx - 3], i1 = mesh.indices[idx - 2], i2 = mesh.indices[idx - 1];
        if (i0 < vBase || i1 < vBase || i2 < vBase) break;
        Vec3 fn = cross(mesh.verts[i1].p - mesh.verts[i0].p, mesh.verts[i2].p - mesh.verts[i0].p);
        localN[i0 - vBase] += fn;
        localN[i1 - vBase] += fn;
        localN[i2 - vBase] += fn;
    }
    for (size_t k = 0; k < cnt; ++k) {
        mesh.verts[vBase + k].n = normalize(localN[k], fallbackN);
    }
}

// 银杏（Ginkgo biloba）双裂波浪折扇 3D 实体叶 + 长纤细弧形叶柄
void emitGinkgoLeaf(Mesh& mesh, const Vec3& attachPos, const Vec3& shootDir, const Vec3& upHint,
                    double bladeWidth, double petioleLen, uint8_t leafIdR,
                    double baseAO, double baseWind, Rng& rng,
                    double& outPetioleGap, const Branch& ownerBranch,
                    size_t& outStartVert, size_t& outEndVert) {
    outStartVert = mesh.verts.size();
    outPetioleGap = distPointToBranch(attachPos, ownerBranch);

    // 银杏标志性的长纤细弧形叶柄（3.5~7.5cm）——使用紧凑 3 棱弧柄（6 tris），让密冠 ×2.1 仍保持高效面数
    Vec3 bladeBase, fwd, up, side;
    emitPetioleCompact(mesh, attachPos, shootDir, upHint, petioleLen,
                       std::max(0.00095, bladeWidth * 0.011),
                       std::max(0.00065, bladeWidth * 0.0075),
                       rng.range(0.24, 0.48), leafIdR, baseAO, baseWind,
                       bladeBase, fwd, up, side);

    double pitchBias = rng.range(-0.16, 0.16);
    double rollBias = rng.range(-0.24, 0.24);
    Vec3 bFwd = normalize(fwd + up * pitchBias);
    Vec3 bSide = normalize(side * std::cos(rollBias) + up * std::sin(rollBias));
    Vec3 bUp = normalize(cross(bSide, bFwd));

    const double fanHalfAngle = rng.range(0.92, 1.18); // ~105°–135° 扇面张角
    const double bladeLen = bladeWidth * rng.range(0.68, 0.80);
    const double notchDepth = rng.range(0.14, 0.23); // 银杏经典双裂中凹缺口
    const double wavePhase = rng.range(0.0, 6.28318);
    const double pleatAmp = bladeWidth * rng.range(0.018, 0.034); // 柔和折扇起伏，避免白模过硬折痕
    const double archAmp = bladeLen * rng.range(0.08, 0.14);

    const int kRays = 7; // 奇数射线使正中恰好落在双裂缺口谷底（18 叶片三角 + 6 叶柄 = 24 tris/片）
    const int kRings = 2; // 领口 -> 中扇 -> 扇外波浪缘

    auto makeFanVert = [&](double lx, double ly, double lz, double u, double vCoord, double windFrac) -> uint32_t {
        Vertex v;
        v.p = bladeBase + bSide * lx + bFwd * ly + bUp * lz;
        v.n = bUp;
        v.uv = {clampd(u, 0.01, 0.99), clampd(vCoord, 0.055, 0.995)};
        v.r = leafIdR;
        v.g = toU8(clampd(baseAO * (0.88 + 0.20 * vCoord), 0.16, 1.0));
        v.b = toU8(clampd(baseWind + windFrac * 0.24, 0.0, 1.0));
        v.a = 255;
        return mesh.addVert(v);
    };

    uint32_t collarIdx = makeFanVert(0.0, 0.0, 0.0, 0.5, 0.055, 0.02);
    std::array<std::vector<uint32_t>, kRings> rings;

    for (int r = 0; r < kRings; ++r) {
        double rv = double(r + 1) / double(kRings); // 0.333, 0.666, 1.0
        rings[r].resize(kRays);
        for (int i = 0; i < kRays; ++i) {
            double s = (double(i) / double(kRays - 1)) * 2.0 - 1.0; // [-1, 1]
            double theta = s * fanHalfAngle;
            // 经典双裂中凹缺口 + 外缘温柔波浪齿
            double notch = notchDepth * std::exp(-(s * s) / 0.032);
            double scallop = 0.038 * std::cos(s * 5.0 * kPi + wavePhase * 0.3);
            double shoulder = 1.0 - 0.08 * std::pow(std::fabs(s), 2.4);
            double maxRad = bladeLen * (shoulder - notch + scallop * rv);
            double rad = maxRad * rv;
            // 扇侧略带优雅弧形内收
            double angBend = theta * (0.94 + 0.06 * rv);
            double lx = std::sin(angBend) * rad;
            double ly = std::cos(angBend) * rad;
            // 放射折扇微褶皱 + 优雅拱弧 + 微波浪翻边
            double pleat = pleatAmp * rv * std::sin(s * 3.5 * kPi + wavePhase * 0.25);
            double cup = bladeLen * 0.065 * rv * (s * s - 0.35);
            double arch = -archAmp * (rv * rv);
            double edgeCurl = bladeWidth * 0.032 * std::pow(rv, 2.5) * std::sin(s * 4.5 * kPi + wavePhase);
            double lz = pleat + cup + arch + edgeCurl;

            double uCoord = 0.5 + 0.47 * s * (0.28 + 0.72 * rv);
            double vCoord = 0.06 + 0.92 * rv * (1.0 - 0.55 * notch);
            rings[r][i] = makeFanVert(lx, ly, lz, uCoord, vCoord, 0.18 + 0.82 * rv);
        }
    }

    // 领口扇三角
    for (int i = 0; i + 1 < kRays; ++i) {
        mesh.addTri(collarIdx, rings[0][i], rings[0][i + 1]);
    }
    // 扇环条带
    for (int r = 0; r + 1 < kRings; ++r) {
        for (int i = 0; i + 1 < kRays; ++i) {
            mesh.addTri(rings[r][i], rings[r + 1][i], rings[r + 1][i + 1]);
            mesh.addTri(rings[r][i], rings[r + 1][i + 1], rings[r][i + 1]);
        }
    }

    outEndVert = mesh.verts.size();

    // 单叶局部平滑法线
    std::vector<Vec3> localN(outEndVert - outStartVert, {0, 0, 0});
    size_t vBase = outStartVert;
    for (size_t idx = mesh.indices.size(); idx >= 3; idx -= 3) {
        uint32_t i0 = mesh.indices[idx - 3], i1 = mesh.indices[idx - 2], i2 = mesh.indices[idx - 1];
        if (i0 < vBase || i1 < vBase || i2 < vBase) break;
        Vec3 fn = cross(mesh.verts[i1].p - mesh.verts[i0].p, mesh.verts[i2].p - mesh.verts[i0].p);
        localN[i0 - vBase] += fn;
        localN[i1 - vBase] += fn;
        localN[i2 - vBase] += fn;
    }
    for (size_t k = 0; k < localN.size(); ++k) {
        mesh.verts[vBase + k].n = normalize(localN[k], bUp);
    }
}

// 依据各叶簇真实顶点包围统计拟合各向异性椭球代理体，执行分团块代理法线转移（0.65*clumpN + 0.35*leafN）
// 绝不使用单一巨球包裹整棵树，杜绝缺乏体积层次的“棒棒糖”假阴影！
void applyClumpProxyNormalsAndAO(Mesh& leaves, std::vector<ClumpRecord>& clumps, double treeHeight) {
    for (auto& cl : clumps) {
        if (cl.leafStartVert.empty()) continue;
        Vec3 sum = {0, 0, 0};
        size_t cnt = 0;
        for (size_t k = 0; k < cl.leafStartVert.size(); ++k) {
            for (size_t v = cl.leafStartVert[k]; v < cl.leafEndVert[k]; ++v) {
                sum += leaves.verts[v].p;
                ++cnt;
            }
        }
        if (cnt == 0) continue;
        cl.center = sum / double(cnt);

        Vec3 var = {0, 0, 0};
        for (size_t k = 0; k < cl.leafStartVert.size(); ++k) {
            for (size_t v = cl.leafStartVert[k]; v < cl.leafEndVert[k]; ++v) {
                Vec3 d = leaves.verts[v].p - cl.center;
                var.x += d.x * d.x;
                var.y += d.y * d.y;
                var.z += d.z * d.z;
            }
        }
        // 标准差 × 1.65 作为平滑椭球半轴，兼顾扁平分层云团与纵向高耸感
        cl.radius = {
            std::max(0.18, std::sqrt(var.x / double(cnt)) * 1.65),
            std::max(0.18, std::sqrt(var.y / double(cnt)) * 1.65),
            std::max(0.16, std::sqrt(var.z / double(cnt)) * 1.65)
        };
        cl.heightNorm = clampd(cl.center.z / std::max(1.0, treeHeight), 0.0, 1.0);

        for (size_t k = 0; k < cl.leafStartVert.size(); ++k) {
            for (size_t v = cl.leafStartVert[k]; v < cl.leafEndVert[k]; ++v) {
                Vec3 d = leaves.verts[v].p - cl.center;
                Vec3 scaled = {d.x / cl.radius.x, d.y / cl.radius.y, d.z / cl.radius.z};
                double ellR = length(scaled);
                // 椭球梯度法线 = d / r^2，轻微抬高天光分量使内膛受光更柔润
                Vec3 clumpN = normalize({
                    d.x / (cl.radius.x * cl.radius.x),
                    d.y / (cl.radius.y * cl.radius.y),
                    d.z / (cl.radius.z * cl.radius.z) + 0.18 / cl.radius.z
                }, {0, 0, 1});
                Vec3 leafN = normalize(leaves.verts[v].n, clumpN);
                // 若叶片法线背离代理体太远（双面反转），保持单叶朝向不压死，但取同半球方向融合
                if (dot(leafN, clumpN) < 0.0) leafN = -leafN;
                leaves.verts[v].n = normalize(clumpN * 0.65 + leafN * 0.35, clumpN);

                // 分团块内膛深度 AO：核心 40..90（~0.16..0.35），外缘受光 220..255（~0.86..1.00）
                double radialAO = smoothstep(0.12, 0.96, ellR);
                double skyAO = smoothstep(-0.85, 0.78, scaled.z);
                double heightAO = 0.76 + 0.24 * cl.heightNorm;
                double ao = clampd(lerpd(0.17, 1.0, radialAO * 0.68 + skyAO * 0.32) * heightAO, 0.15, 1.0);
                // 与叶内微渐变叠加，保持内膛明显暗、外冠通透明亮
                double oldG = double(leaves.verts[v].g) / 255.0;
                double finalAO = clampd(lerpd(ao, ao * (0.85 + 0.15 * oldG), 0.55), 0.16, 1.0);
                leaves.verts[v].g = toU8(finalAO);
                leaves.verts[v].a = 255;
            }
        }
    }
}

// 生成一条平滑生长的有机曲线枝条，半径按幂律自然收细至指定尖端半径
Branch growCurvedBranch(const Vec3& start, const Vec3& dirInit, double totalLen, int segs,
                        double rStart, double rEnd, double upBias, double droopLate,
                        double wiggleAmp, double windStart, double windEnd,
                        double aoStart, double aoEnd, int order, int clumpId, Rng& rng) {
    Branch br;
    br.order = order;
    br.clumpId = clumpId;
    br.maxWind = windEnd;
    br.nodes.reserve(segs + 1);

    Vec3 curP = start;
    Vec3 curD = normalize(dirInit);
    Vec3 side, up;
    makeBasis(curD, side, up);
    double vAcc = 0.0;
    double stepLen = totalLen / double(segs);
    double ph1 = rng.range(0.0, 6.28318);
    double ph2 = rng.range(0.0, 6.28318);

    for (int i = 0; i <= segs; ++i) {
        double t = double(i) / double(segs);
        // 有机微弯：正弦漂移 + 随机扰动 + 初期重力微垂 + 梢部向光上扬
        if (i > 0) {
            Vec3 lateral = side * (std::sin(t * 4.2 + ph1) * wiggleAmp)
                         + up * (std::cos(t * 3.5 + ph2) * wiggleAmp * 0.72);
            Vec3 tropism = Vec3{0, 0, upBias * smoothstep(0.15, 1.0, t) - droopLate * (1.0 - t * 0.6)};
            Vec3 nextD = normalize(curD + lateral + tropism * (stepLen / std::max(0.25, totalLen)));
            curP += normalize(curD + nextD) * stepLen;
            vAcc += stepLen;
            curD = nextD;
        }
        double rad = lerpd(rStart, rEnd, std::pow(t, 0.88));
        BranchNode nd;
        nd.p = curP;
        nd.r = rad;
        nd.vLen = vAcc;
        nd.windW = lerpd(windStart, windEnd, t * t);
        nd.ao = lerpd(aoStart, aoEnd, t);
        br.nodes.push_back(nd);
    }
    return br;
}

// ============================================================
// 构建英雄鸡爪槭红枫（Acer palmatum）
// ============================================================
void buildHeroMaple(Mesh& trunkMesh, Mesh& leafMesh, LeafAudit& audit) {
    Rng rng(2026122301ULL);
    trunkMesh.name = "SM_R8_Maple_Trunk";
    leafMesh.name = "SM_R8_Maple_Leaves";

    std::vector<Branch> branches;
    std::vector<ClumpRecord> clumps;
    double treeH = 6.8;

    // 1. 根板曲线主干（轻微 S 形优雅倾斜，绝非电线杆直棍）
    Branch trunk;
    trunk.order = 0;
    trunk.clumpId = -1;
    const int kTrunkSegs = 16;
    Vec3 tp = {0, 0, -0.10}; // 略埋入地面 10cm，防坡地悬根
    double vAcc = 0.0;
    for (int i = 0; i <= kTrunkSegs; ++i) {
        double t = double(i) / double(kTrunkSegs);
        double z = -0.10 + t * 2.55;
        double sx = 0.24 * std::sin(t * 2.35) + 0.08 * t;
        double sy = 0.16 * std::sin(t * 3.1 + 0.8) - 0.06 * t;
        Vec3 p = {sx, sy, z};
        if (i > 0) vAcc += length(p - tp);
        tp = p;
        // 根部迅速 Flare 收束至优雅主干粗细，顶端顺滑融入主冠枝避免秃头尖刺
        double flare = 0.095 * std::pow(1.0 - t, 4.2);
        double r = lerpd(0.205, 0.072, std::pow(t, 0.78)) + flare;
        trunk.nodes.push_back({p, r, vAcc, (z < 1.0) ? 0.0 : 0.02 * smoothstep(1.0, 2.45, z), lerpd(0.45, 0.62, t)});
    }
    branches.push_back(trunk);

    // 2. 五条苍劲主枝（紧凑舒展，云团饱满层叠且中下部留出清晰“透气窗”！）
    struct LimbSpec {
        double uOnTrunk, yawDeg, pitchDeg, len, rStart, rEnd;
    };
    const std::vector<LimbSpec> primarySpecs = {
        {0.58,   18.0, 28.0, 1.95, 0.080, 0.020}, // 较低的优雅横伸云层枝
        {0.72,  140.0, 38.0, 2.08, 0.086, 0.022}, // 宽展后左主枝
        {0.82,  255.0, 34.0, 2.02, 0.082, 0.020}, // 宽展前右主枝
        {0.96,  330.0, 52.0, 1.95, 0.070, 0.018}, // 顺接主干顶端的上仰顶冠主枝
        {0.92,   88.0, 56.0, 1.78, 0.064, 0.017}, // 顶冠副主枝（留中央天空窗）
    };

    for (size_t li = 0; li < primarySpecs.size(); ++li) {
        const auto& sp = primarySpecs[li];
        Vec3 spP, spT; double spR, spW, spAO;
        sampleBranch(trunk, sp.uOnTrunk, spP, spT, spR, spW, spAO);
        double yaw = sp.yawDeg * kPi / 180.0;
        double pitch = sp.pitchDeg * kPi / 180.0;
        Vec3 dir = normalize({std::cos(pitch) * std::cos(yaw), std::cos(pitch) * std::sin(yaw), std::sin(pitch)});
        Branch pBr = growCurvedBranch(spP - Vec3{0, 0, 0.05}, dir, sp.len, 10, sp.rStart, sp.rEnd,
                                      0.18, 0.32, 0.14, 0.02, 0.10, 0.56, 0.72, 1, -1, rng);
        int pIdx = static_cast<int>(branches.size());
        branches.push_back(pBr);

        // 3. 每条主枝衍生 4 条二级枝（紧凑聚拢形成圆润层叠云团 Clump！）
        const int nSec = 4;
        for (int si = 0; si < nSec; ++si) {
            double su = lerpd(0.32, 0.98, double(si) / double(nSec - 1));
            Vec3 sP, sT; double sR, sW, sAO;
            sampleBranch(branches[pIdx], su, sP, sT, sR, sW, sAO);

            double sideSign = (si % 2 == 0) ? 1.0 : -1.0;
            Vec3 perp = normalize(cross(sT, {0, 0, 1}), {1, 0, 0});
            double spreadYaw = (si == nSec - 1) ? rng.range(-0.18, 0.18) : sideSign * rng.range(0.55, 0.96);
            Vec3 sDir = normalize(sT * std::cos(spreadYaw) + perp * std::sin(spreadYaw) + Vec3{0, 0, rng.range(0.02, 0.24)});
            double sLen = rng.range(0.76, 1.12) * (si == nSec - 1 ? 0.85 : 1.0);
            double rS = std::max(0.012, sR * 0.72);
            double rE = rng.range(0.0040, 0.0056);

            int clumpId = static_cast<int>(clumps.size());
            clumps.push_back(ClumpRecord{clumpId});
            Branch sBr = growCurvedBranch(sP, sDir, sLen, 7, rS, rE,
                                          0.12, 0.26, 0.12, sW, 0.22, 0.58, 0.78, 2, clumpId, rng);
            int sIdx = static_cast<int>(branches.size());
            branches.push_back(sBr);

            // 4. 二级枝衍生 5 条紧凑三级嫩梢（尖端严格收细至 1.7~2.8mm，叶片层叠成丰茂伞状云片！）
            const int nTert = 5;
            for (int ti = 0; ti < nTert; ++ti) {
                double tu = lerpd(0.24, 1.0, double(ti) / double(nTert - 1));
                Vec3 tP, tT; double tR, tW, tAO;
                sampleBranch(branches[sIdx], tu, tP, tT, tR, tW, tAO);
                Vec3 tPerp = normalize(cross(tT, {0, 0, 1}), {1, 0, 0});
                double sideS = (ti == nTert - 1) ? rng.range(-0.26, 0.26) : ((ti % 2 == 0 ? 1.0 : -1.0) * rng.range(0.62, 1.12));
                Vec3 tDir = normalize(tT * std::cos(sideS) + tPerp * std::sin(sideS) + Vec3{0, 0, rng.range(-0.08, 0.22)});
                double tLen = rng.range(0.32, 0.56);
                double trS = std::max(0.0042, tR * 0.68);
                double trE = rng.range(0.0017, 0.0028);
                Branch tBr = growCurvedBranch(tP, tDir, tLen, 5, trS, trE,
                                              0.04, 0.24, 0.12, tW, 0.36, 0.62, 0.85, 3, clumpId, rng);
                branches.push_back(tBr);
            }
        }
    }

    // 5. 先统计三级嫩梢真实末端半径并把所有枝干输出为 SM_R8_Maple_Trunk
    double sumTipR = 0.0; int tipCnt = 0;
    for (const auto& br : branches) {
        int sides = 5;
        bool rootFlutes = false;
        if (br.order == 0) { sides = 12; rootFlutes = true; }
        else if (br.order == 1) sides = 8;
        else if (br.order == 2) sides = 6;
        else sides = 4; // 极细三级嫩梢 4 边圆滑法线，节省面数给叶片！
        emitBranchTube(trunkMesh, br, sides, rootFlutes, 1.35, toU8(rng.range(0.35, 0.65)));

        if (br.order == 3) {
            double rTip = br.nodes.back().r;
            audit.maxTwigTipRadiusM = std::max(audit.maxTwigTipRadiusM, rTip);
            audit.minTwigTipRadiusM = std::min(audit.minTwigTipRadiusM, rTip);
            sumTipR += rTip;
            ++tipCnt;
        }
    }
    audit.avgTwigTipRadiusM = tipCnt ? (sumTipR / double(tipCnt)) : 0.0;

    // 6. 沿每条三级嫩梢（含少量二级末梢）以对生/簇生叶序生长 3D 掌状红枫实体叶（每片必带弧形叶柄！）
    double gapSum = 0.0;
    for (const auto& br : branches) {
        if (br.order != 3) continue;
        // 簇基色 ID（同一小枝偏暖或偏绯红，避免单叶红绿电视雪花碎斑）
        double shootHue = rng.range(0.10, 0.88);
        // 沿嫩梢 0.18..0.98 生长 6~7 对丰富错落对生叶 + 梢顶簇叶 ≈ 14~16 片/嫩梢（总计 ~1450 片饱满云团）
        const int nNodes = rng.rangeInt(6, 7);
        for (int ni = 0; ni < nNodes; ++ni) {
            double u = lerpd(0.18, 0.96, double(ni) / double(std::max(1, nNodes - 1)));
            Vec3 p, t; double r, w, ao;
            sampleBranch(br, u, p, t, r, w, ao);
            Vec3 perp = normalize(cross(t, {0, 0, 1}), {1, 0, 0});
            Vec3 up = normalize(cross(perp, t));
            int pairCnt = (ni == nNodes - 1) ? 3 : 2;
            for (int k = 0; k < pairCnt; ++k) {
                double sideS = (pairCnt == 3) ? (k == 0 ? 0.0 : (k == 1 ? 1.0 : -1.0)) : (k == 0 ? 1.0 : -1.0);
                double twist = (ni % 2 == 0) ? 0.16 : -0.18;
                Vec3 outDir = (sideS == 0.0)
                    ? normalize(t + Vec3{0, 0, rng.range(-0.14, 0.12)})
                    : normalize(t * rng.range(0.24, 0.58) + perp * (sideS * rng.range(0.74, 0.98)) + up * (twist + rng.range(-0.42, 0.20)));
                // 饱满英雄叶片（14~20cm），远景呈现层次厚润红枫云团且微距叶柄与五裂细节分明
                double bladeSz = rng.range(0.142, 0.202) * lerpd(1.08, 0.80, u);
                double petLen = bladeSz * rng.range(0.32, 0.48);
                uint8_t leafIdR = toU8(clampd(shootHue + rng.range(-0.12, 0.12), 0.02, 0.98));

                double gap = 0.0;
                size_t sV = 0, eV = 0;
                emitMapleLeaf(leafMesh, p, outDir, {0, 0, 1}, bladeSz, petLen, 5,
                              leafIdR, ao, w, rng, gap, br, sV, eV);
                if (br.clumpId >= 0) {
                    clumps[br.clumpId].leafStartVert.push_back(sV);
                    clumps[br.clumpId].leafEndVert.push_back(eV);
                }
                audit.maxPetioleGapM = std::max(audit.maxPetioleGapM, gap);
                gapSum += gap;
                ++audit.leafCount;
                ++audit.petioleCount;
            }
        }
    }

    // 7. 树干平滑法线 + 叶片分团块代理椭球法线转移 + 显式切线
    trunkMesh.computeSmoothNormals();
    trunkMesh.computeExplicitTangents();
    applyClumpProxyNormalsAndAO(leafMesh, clumps, treeH);
    leafMesh.computeExplicitTangents();
    audit.avgPetioleGapM = audit.leafCount ? (gapSum / double(audit.leafCount)) : 0.0;
    audit.clumpCount = static_cast<int>(clumps.size());
}

// ============================================================
// 构建英雄银杏（Ginkgo biloba）
// ============================================================
void buildHeroGinkgo(Mesh& trunkMesh, Mesh& leafMesh, LeafAudit& audit) {
    Rng rng(2026122302ULL);
    trunkMesh.name = "SM_R8_Ginkgo_Trunk";
    leafMesh.name = "SM_R8_Ginkgo_Leaves";

    std::vector<Branch> branches;
    std::vector<ClumpRecord> clumps;
    double treeH = 7.4;

    // 1. 挺拔却带自然有机微弯的主干（根板宽厚扎实，顶端顺滑收尖并带顶梢短枝簇叶）
    Branch trunk;
    trunk.order = 0;
    trunk.clumpId = -1;
    const int kTrunkSegs = 20;
    Vec3 tp = {0, 0, -0.10};
    double vAcc = 0.0;
    for (int i = 0; i <= kTrunkSegs; ++i) {
        double t = double(i) / double(kTrunkSegs);
        double z = -0.10 + t * 6.95;
        double sx = 0.12 * std::sin(t * 2.8) + 0.04 * t;
        double sy = 0.09 * std::cos(t * 2.1 + 0.5) - 0.08;
        Vec3 p = {sx, sy, z};
        if (i > 0) vAcc += length(p - tp);
        tp = p;
        double flare = 0.085 * std::pow(1.0 - t, 4.5);
        double r = lerpd(0.215, 0.005, std::pow(t, 0.88)) + flare;
        trunk.nodes.push_back({p, r, vAcc, (z < 1.5) ? 0.0 : 0.08 * smoothstep(1.5, 6.8, z), lerpd(0.46, 0.72, t)});
    }
    branches.push_back(trunk);

    // 2. 分层轮生斜上主枝（典型银杏塔形紧凑饱满，层间保留清晰水平透气窗露出金棕树干！）
    const std::vector<double> tierU = {0.26, 0.37, 0.48, 0.59, 0.70, 0.81, 0.92};
    const std::vector<int> tierCount = {3, 3, 3, 3, 3, 2, 2};
    double yawBase = 0.25;

    for (size_t ti = 0; ti < tierU.size(); ++ti) {
        double u = tierU[ti];
        double heightFrac = double(ti) / double(tierU.size() - 1);
        int cnt = tierCount[ti];
        yawBase += kGoldenAngle * 1.15;

        for (int k = 0; k < cnt; ++k) {
            double yaw = yawBase + double(k) * (2.0 * kPi / double(cnt)) + rng.range(-0.18, 0.18);
            double pitchDeg = lerpd(24.0, 52.0, heightFrac) + rng.range(-5.0, 5.0);
            double pitch = pitchDeg * kPi / 180.0;
            Vec3 p, t; double r, w, ao;
            sampleBranch(trunk, u + rng.range(-0.02, 0.02), p, t, r, w, ao);
            Vec3 dir = normalize({std::cos(pitch) * std::cos(yaw), std::cos(pitch) * std::sin(yaw), std::sin(pitch)});
            double pLen = lerpd(1.98, 0.70, heightFrac) * rng.range(0.90, 1.10);
            double rS = std::max(0.016, r * 0.56);
            double rE = rng.range(0.0040, 0.0068);

            int clumpId = static_cast<int>(clumps.size());
            clumps.push_back(ClumpRecord{clumpId});

            Branch pBr = growCurvedBranch(p, dir, pLen, 8, rS, rE,
                                          0.22, 0.24, 0.09, w, lerpd(0.14, 0.28, heightFrac), 0.56, 0.78, 1, clumpId, rng);
            int pIdx = static_cast<int>(branches.size());
            branches.push_back(pBr);

            // 3. 二级分枝（外展并微微上翘）
            int nSec = (ti < 4) ? 2 : 1;
            for (int si = 0; si < nSec; ++si) {
                double su = (nSec == 1) ? 0.52 : lerpd(0.36, 0.72, double(si) / double(nSec - 1));
                Vec3 sP, sT; double sR, sW, sAO;
                sampleBranch(branches[pIdx], su, sP, sT, sR, sW, sAO);
                Vec3 perp = normalize(cross(sT, {0, 0, 1}), {1, 0, 0});
                double sideS = (si % 2 == 0) ? 1.0 : -1.0;
                Vec3 sDir = normalize(sT * 0.65 + perp * (sideS * 0.65) + Vec3{0, 0, 0.24});
                double sLen = lerpd(0.92, 0.42, heightFrac) * rng.range(0.88, 1.12);
                Branch sBr = growCurvedBranch(sP, sDir, sLen, 6, std::max(0.0085, sR * 0.68), rng.range(0.0020, 0.0031),
                                              0.16, 0.16, 0.08, sW, sW + 0.16, 0.62, 0.84, 2, clumpId, rng);
                int sIdx = static_cast<int>(branches.size());
                branches.push_back(sBr);

                // 二级枝上的银杏标志性短枝（Short Spur，加密版：2.8~6.0cm，尖端 1.8~2.9mm）
                int nSpurs = (ti < 4) ? 9 : 7;
                for (int sp = 0; sp < nSpurs; ++sp) {
                    double spu = lerpd(0.18, 0.99, double(sp) / double(std::max(1, nSpurs - 1)));
                    Vec3 spP, spT; double spR, spW, spAO;
                    sampleBranch(branches[sIdx], spu, spP, spT, spR, spW, spAO);
                    Vec3 spPerp = normalize(cross(spT, {0, 0, 1}), {1, 0, 0});
                    Vec3 spUp = normalize(cross(spPerp, spT));
                    double az = double(sp) * kGoldenAngle;
                    Vec3 spDir = normalize(spT * 0.35 + spPerp * (std::cos(az) * 0.72) + spUp * (0.48 + 0.28 * std::sin(az)));
                    double spLen = rng.range(0.028, 0.062);
                    double spTipR = rng.range(0.0018, 0.0029);
                    Branch spur = growCurvedBranch(spP, spDir, spLen, 2, std::max(0.0032, spR * 0.48), spTipR,
                                                   0.25, 0.0, 0.02, spW, spW + 0.04, 0.66, 0.86, 4, clumpId, rng);
                    branches.push_back(spur);
                }
            }

            // 主枝末段直接衍生短枝 + 纤细三级长梢（加密版，尖端 <= 2.9mm）
            int nEndSpurs = 8;
            for (int sp = 0; sp < nEndSpurs; ++sp) {
                double spu = lerpd(0.36, 0.98, double(sp) / double(nEndSpurs - 1));
                Vec3 spP, spT; double spR, spW, spAO;
                sampleBranch(branches[pIdx], spu, spP, spT, spR, spW, spAO);
                Vec3 spPerp = normalize(cross(spT, {0, 0, 1}), {1, 0, 0});
                Vec3 spUp = normalize(cross(spPerp, spT));
                double az = double(sp) * kGoldenAngle + 1.1;
                Vec3 spDir = normalize(spT * 0.40 + spPerp * (std::cos(az) * 0.66) + spUp * (0.50 + 0.25 * std::sin(az)));
                double spLen = rng.range(0.035, 0.072);
                double spTipR = rng.range(0.0018, 0.0029);
                Branch spur = growCurvedBranch(spP, spDir, spLen, 2, std::max(0.0034, spR * 0.46), spTipR,
                                               0.22, 0.0, 0.02, spW, spW + 0.04, 0.66, 0.86, 4, clumpId, rng);
                branches.push_back(spur);
            }
        }
    }

    // 3. 输出树干与短枝几何（统计全部末端短枝半径）
    double sumTipR = 0.0; int tipCnt = 0;
    for (const auto& br : branches) {
        int sides = 4;
        bool rootFlutes = false;
        if (br.order == 0) { sides = 12; rootFlutes = true; }
        else if (br.order == 1) sides = 7;
        else if (br.order == 2) sides = 5;
        else sides = 3; // 短枝极细，3 棱平滑法线控制树干总面数
        emitBranchTube(trunkMesh, br, sides, rootFlutes, 1.4, toU8(rng.range(0.32, 0.62)));

        if (br.order == 4 || br.order == 2) {
            double rTip = br.nodes.back().r;
            audit.maxTwigTipRadiusM = std::max(audit.maxTwigTipRadiusM, rTip);
            audit.minTwigTipRadiusM = std::min(audit.minTwigTipRadiusM, rTip);
            sumTipR += rTip;
            ++tipCnt;
        }
    }
    audit.avgTwigTipRadiusM = tipCnt ? (sumTipR / double(tipCnt)) : 0.0;

    // 4. 在每个短枝顶端成束簇生 7 片带长纤细弧形叶柄的双裂波浪折扇银杏叶（总体密度 ~2.1x 原版）
    double gapSum = 0.0;
    for (const auto& br : branches) {
        if (br.order != 4) continue;
        Vec3 tipP, tipT; double tipR, tipW, tipAO;
        sampleBranch(br, 0.96, tipP, tipT, tipR, tipW, tipAO);
        double spurHue = rng.range(0.14, 0.92);
        int rosetteCount = rng.rangeInt(7, 7); // 每短枝 7 片折扇叶簇，结合短枝加密达成 ~2.1x 饱满金云
        Vec3 rSide, rUp;
        makeBasis(tipT, rSide, rUp);

        for (int k = 0; k < rosetteCount; ++k) {
            double az = double(k) * (2.0 * kPi / double(rosetteCount)) + rng.range(-0.35, 0.35);
            double cone = rng.range(0.62, 1.15);
            Vec3 outDir = normalize(tipT * std::cos(cone) + (rSide * std::cos(az) + rUp * std::sin(az)) * std::sin(cone));
            double bladeW = rng.range(0.118, 0.168); // 饱满银杏折扇，远看金灿成团、近看双裂褶皱分明
            double petLen = rng.range(0.048, 0.082); // 银杏真实长叶柄
            uint8_t leafIdR = toU8(clampd(spurHue + rng.range(-0.10, 0.10), 0.02, 0.98));

            double gap = 0.0;
            size_t sV = 0, eV = 0;
            emitGinkgoLeaf(leafMesh, tipP, outDir, {0, 0, 1}, bladeW, petLen,
                           leafIdR, tipAO, tipW, rng, gap, br, sV, eV);
            if (br.clumpId >= 0) {
                clumps[br.clumpId].leafStartVert.push_back(sV);
                clumps[br.clumpId].leafEndVert.push_back(eV);
            }
            audit.maxPetioleGapM = std::max(audit.maxPetioleGapM, gap);
            gapSum += gap;
            ++audit.leafCount;
            ++audit.petioleCount;
        }
    }

    // 5. 树干平滑法线 + 叶片分团块代理椭球法线转移 + 显式切线
    trunkMesh.computeSmoothNormals();
    trunkMesh.computeExplicitTangents();
    applyClumpProxyNormalsAndAO(leafMesh, clumps, treeH);
    leafMesh.computeExplicitTangents();
    audit.avgPetioleGapM = audit.leafCount ? (gapSum / double(audit.leafCount)) : 0.0;
    audit.clumpCount = static_cast<int>(clumps.size());
}

// ============================================================
// 新增 5 树种专用实体叶/花/针簇生成器（紧凑饱满、零退化、UV0 契约严格匹配）
// ============================================================

// 阔叶/金叶/灌木通用 3D 拱弧卵心形实体叶（10 叶面三角 + 6 叶柄三角 = 16 tris/片）
void emitOvateLeaf(Mesh& mesh, const Vec3& attachPos, const Vec3& shootDir, const Vec3& upHint,
                   double bladeLen, double bladeWid, double petioleLen, double heartBase,
                   uint8_t leafIdR, double baseAO, double baseWind, Rng& rng,
                   double& outPetioleGap, const Branch& ownerBranch,
                   size_t& outStartVert, size_t& outEndVert) {
    outStartVert = mesh.verts.size();
    outPetioleGap = distPointToBranch(attachPos, ownerBranch);

    Vec3 bladeBase, fwd, up, side;
    emitPetioleCompact(mesh, attachPos, shootDir, upHint, petioleLen,
                       std::max(0.0011, bladeWid * 0.014),
                       std::max(0.0007, bladeWid * 0.009),
                       rng.range(0.20, 0.45), leafIdR, baseAO, baseWind,
                       bladeBase, fwd, up, side);

    double pitch = rng.range(-0.24, 0.18);
    double roll = rng.range(-0.30, 0.30);
    Vec3 bFwd = normalize(fwd + up * pitch);
    Vec3 bSide = normalize(side * std::cos(roll) + up * std::sin(roll));
    Vec3 bUp = normalize(cross(bSide, bFwd));

    double arch = bladeLen * rng.range(0.09, 0.18);
    double cup = bladeWid * rng.range(0.05, 0.11);
    double wave = bladeWid * rng.range(-0.04, 0.04);

    auto vAt = [&](double lx, double ly, double lz, double u, double vC, double wf) -> uint32_t {
        Vertex v;
        v.p = bladeBase + bSide * lx + bFwd * ly + bUp * lz;
        v.n = bUp;
        v.uv = {clampd(u, 0.01, 0.99), clampd(vC, 0.055, 0.995)};
        v.r = leafIdR;
        v.g = toU8(clampd(baseAO * (0.90 + 0.18 * vC), 0.16, 1.0));
        v.b = toU8(clampd(baseWind + wf * 0.24, 0.0, 1.0));
        v.a = 255;
        return mesh.addVert(v);
    };

    // 4 排纵向轮廓：基点 -> 下腹(宽) -> 上腹 -> 叶尖；每横排左/中脉/右 3 点
    uint32_t base = vAt(0.0, 0.0, 0.0, 0.5, 0.055, 0.04);
    double y1 = bladeLen * (0.28 - 0.06 * heartBase);
    double y2 = bladeLen * 0.66;
    double w1 = bladeWid * (0.50 + 0.08 * heartBase);
    double w2 = bladeWid * 0.36;

    uint32_t r1L = vAt(-w1, y1, cup - arch * 0.22 + wave, 0.06, 0.34, 0.30);
    uint32_t r1M = vAt(0.0, y1, -arch * 0.18, 0.50, 0.34, 0.24);
    uint32_t r1R = vAt(w1, y1, cup - arch * 0.22 - wave, 0.94, 0.34, 0.30);

    uint32_t r2L = vAt(-w2, y2, cup * 0.72 - arch * 0.62 - wave * 0.6, 0.16, 0.68, 0.68);
    uint32_t r2M = vAt(0.0, y2, -arch * 0.56, 0.50, 0.68, 0.60);
    uint32_t r2R = vAt(w2, y2, cup * 0.72 - arch * 0.62 + wave * 0.6, 0.84, 0.68, 0.68);

    uint32_t tip = vAt(0.0, bladeLen, -arch, 0.50, 0.99, 1.00);

    // 10 个叶片三角（零退化）
    mesh.addTri(base, r1L, r1M);
    mesh.addTri(base, r1M, r1R);
    mesh.addTri(r1L, r2L, r2M);
    mesh.addTri(r1L, r2M, r1M);
    mesh.addTri(r1M, r2M, r2R);
    mesh.addTri(r1M, r2R, r1R);
    mesh.addTri(r2L, tip, r2M);
    mesh.addTri(r2M, tip, r2R);

    outEndVert = mesh.verts.size();
    computeLocalNormals(mesh, outStartVert, bUp);
}

// 山樱花 5 瓣微凹实体花簇（15 花瓣三角 + 6 花梗三角 = 21 tris/朵）
void emitSakuraBlossom(Mesh& mesh, const Vec3& attachPos, const Vec3& shootDir, const Vec3& upHint,
                       double flowerRadius, double pedicelLen,
                       uint8_t leafIdR, double baseAO, double baseWind, Rng& rng,
                       double& outPetioleGap, const Branch& ownerBranch,
                       size_t& outStartVert, size_t& outEndVert) {
    outStartVert = mesh.verts.size();
    outPetioleGap = distPointToBranch(attachPos, ownerBranch);

    Vec3 center, fwd, up, side;
    emitPetioleCompact(mesh, attachPos, shootDir, upHint, pedicelLen,
                       std::max(0.0009, flowerRadius * 0.025),
                       std::max(0.0007, flowerRadius * 0.018),
                       rng.range(0.18, 0.42), leafIdR, baseAO, baseWind,
                       center, fwd, up, side);

    Vec3 nAxis = normalize(fwd + Vec3{rng.range(-0.25, 0.25), rng.range(-0.25, 0.25), rng.range(-0.15, 0.35)});
    Vec3 pU, pV;
    makeBasis(nAxis, pU, pV);
    double rot0 = rng.range(0.0, 2.0 * kPi);

    auto addV = [&](const Vec3& p, double u, double vC, double wf) -> uint32_t {
        Vertex v;
        v.p = p;
        v.n = nAxis;
        v.uv = {clampd(u, 0.01, 0.99), clampd(vC, 0.055, 0.995)};
        v.r = leafIdR;
        v.g = toU8(clampd(baseAO * (0.90 + 0.16 * vC), 0.20, 1.0));
        v.b = toU8(clampd(baseWind + wf * 0.25, 0.0, 1.0));
        v.a = 255;
        return mesh.addVert(v);
    };

    // 花心凹点
    uint32_t hub = addV(center - nAxis * (flowerRadius * 0.10), 0.5, 0.06, 0.06);
    for (int k = 0; k < 5; ++k) {
        double a = rot0 + double(k) * (2.0 * kPi / 5.0);
        Vec3 dir = pU * std::cos(a) + pV * std::sin(a);
        Vec3 perp = -pU * std::sin(a) + pV * std::cos(a);
        double lift = flowerRadius * rng.range(0.18, 0.34);
        double w = flowerRadius * 0.38;
        uint32_t left = addV(center + dir * (flowerRadius * 0.58) - perp * w + nAxis * (lift * 0.65), 0.18, 0.56, 0.55);
        uint32_t tipL = addV(center + dir * (flowerRadius * 0.98) - perp * (w * 0.38) + nAxis * lift, 0.36, 0.94, 0.96);
        uint32_t tipR = addV(center + dir * (flowerRadius * 0.98) + perp * (w * 0.38) + nAxis * lift, 0.64, 0.94, 0.96);
        uint32_t right = addV(center + dir * (flowerRadius * 0.58) + perp * w + nAxis * (lift * 0.65), 0.82, 0.56, 0.55);
        // 每瓣 3 个三角：微凹樱花缺口瓣轮廓
        mesh.addTri(hub, left, tipL);
        mesh.addTri(hub, tipL, tipR);
        mesh.addTri(hub, tipR, right);
    }

    outEndVert = mesh.verts.size();
    computeLocalNormals(mesh, outStartVert, nAxis);
}

// 针叶松杉立体放射针束扇簇（4 片立体窄菱形针簇 + 6 柄三角 = 14 tris/簇）
void emitConiferNeedleSpray(Mesh& mesh, const Vec3& attachPos, const Vec3& shootDir, const Vec3& upHint,
                            double sprayLen, double sprayWid,
                            uint8_t leafIdR, double baseAO, double baseWind, Rng& rng,
                            double& outPetioleGap, const Branch& ownerBranch,
                            size_t& outStartVert, size_t& outEndVert) {
    outStartVert = mesh.verts.size();
    outPetioleGap = distPointToBranch(attachPos, ownerBranch);

    Vec3 baseP, fwd, up, side;
    emitPetioleCompact(mesh, attachPos, shootDir, upHint, sprayLen * 0.16,
                       0.0018, 0.0011, 0.10, leafIdR, baseAO, baseWind,
                       baseP, fwd, up, side);

    auto addV = [&](const Vec3& p, double u, double vC, double wf) -> uint32_t {
        Vertex v;
        v.p = p;
        v.n = up;
        v.uv = {clampd(u, 0.01, 0.99), clampd(vC, 0.055, 0.995)};
        v.r = leafIdR;
        v.g = toU8(clampd(baseAO * (0.86 + 0.22 * vC), 0.16, 1.0));
        v.b = toU8(clampd(baseWind + wf * 0.22, 0.0, 1.0));
        v.a = 255;
        return mesh.addVert(v);
    };

    // 4 片立体交错斜扇松针束（绝非单个十字平板）
    const double yawDegs[4] = {-42.0, -14.0, 14.0, 42.0};
    const double pitchDegs[4] = {16.0, 32.0, 26.0, 14.0};
    for (int i = 0; i < 4; ++i) {
        double yaw = yawDegs[i] * kPi / 180.0 + rng.range(-0.10, 0.10);
        double pitch = pitchDegs[i] * kPi / 180.0 + rng.range(-0.08, 0.08);
        Vec3 dir = normalize(fwd * (std::cos(yaw) * std::cos(pitch)) + side * (std::sin(yaw) * std::cos(pitch)) + up * std::sin(pitch));
        Vec3 s = normalize(cross(dir, up), side);
        Vec3 u = normalize(cross(s, dir));
        double len = sprayLen * rng.range(0.84, 1.12);
        double w = sprayWid * rng.range(0.45, 0.62);

        uint32_t b = addV(baseP, 0.5, 0.06, 0.05);
        uint32_t mL = addV(baseP + dir * (len * 0.48) - s * w + u * (w * 0.18), 0.14, 0.50, 0.48);
        uint32_t mR = addV(baseP + dir * (len * 0.48) + s * w + u * (w * 0.18), 0.86, 0.50, 0.48);
        uint32_t tip = addV(baseP + dir * len - u * (len * 0.06), 0.50, 0.99, 1.00);
        mesh.addTri(b, mL, tip);
        mesh.addTri(b, tip, mR);
    }

    outEndVert = mesh.verts.size();
    computeLocalNormals(mesh, outStartVert, up);
}

// 通用树干+分枝管状导出与统计辅助
double emitTreeBranches(Mesh& trunkMesh, const std::vector<Branch>& branches, Rng& rng, LeafAudit& audit,
                        int tipOrder, double uvScalePerM, int pSides = 6, int sSides = 5) {
    double sumTipR = 0.0; int tipCnt = 0;
    for (const auto& br : branches) {
        int sides = 4;
        bool rootFlutes = false;
        if (br.order == 0) { sides = 10; rootFlutes = true; }
        else if (br.order == 1) sides = pSides;
        else if (br.order == 2) sides = sSides;
        else sides = 3;
        emitBranchTube(trunkMesh, br, sides, rootFlutes, uvScalePerM, toU8(rng.range(0.32, 0.65)));
        if (br.order == tipOrder) {
            double rTip = br.nodes.back().r;
            audit.maxTwigTipRadiusM = std::max(audit.maxTwigTipRadiusM, rTip);
            audit.minTwigTipRadiusM = std::min(audit.minTwigTipRadiusM, rTip);
            sumTipR += rTip;
            ++tipCnt;
        }
    }
    audit.avgTwigTipRadiusM = tipCnt ? (sumTipR / double(tipCnt)) : 0.0;
    return audit.avgTwigTipRadiusM;
}

// ============================================================
// 构建阔叶乔木 Broadleaf（榉/橡类，圆拱伞冠）
// ============================================================
void buildHeroBroadleaf(Mesh& trunkMesh, Mesh& leafMesh, LeafAudit& audit) {
    Rng rng(2026122303ULL);
    trunkMesh.name = "SM_R8_Broadleaf_Trunk";
    leafMesh.name = "SM_R8_Broadleaf_Leaves";
    std::vector<Branch> branches;
    std::vector<ClumpRecord> clumps;
    double treeH = 7.2;

    Branch trunk; trunk.order = 0; trunk.clumpId = -1;
    Vec3 tp = {0, 0, -0.10}; double vAcc = 0.0;
    for (int i = 0; i <= 14; ++i) {
        double t = double(i) / 14.0;
        double z = -0.10 + t * 3.10;
        Vec3 p = {0.16 * std::sin(t * 2.5), 0.14 * std::cos(t * 2.2) - 0.14, z};
        if (i > 0) vAcc += length(p - tp);
        tp = p;
        double r = lerpd(0.24, 0.085, std::pow(t, 0.80)) + 0.09 * std::pow(1.0 - t, 4.0);
        trunk.nodes.push_back({p, r, vAcc, (z < 1.2) ? 0.0 : 0.03 * smoothstep(1.2, 3.0, z), lerpd(0.42, 0.64, t)});
    }
    branches.push_back(trunk);

    const std::vector<std::array<double, 6>> prim = {
        {0.56,   15.0, 34.0, 2.35, 0.095, 0.024},
        {0.68,  105.0, 42.0, 2.25, 0.092, 0.022},
        {0.76,  198.0, 36.0, 2.38, 0.094, 0.024},
        {0.84,  288.0, 46.0, 2.15, 0.085, 0.021},
        {0.96,   55.0, 62.0, 2.10, 0.078, 0.020},
    };
    for (const auto& sp : prim) {
        Vec3 p, t; double r, w, ao;
        sampleBranch(trunk, sp[0], p, t, r, w, ao);
        double yaw = sp[1] * kPi / 180.0, pitch = sp[2] * kPi / 180.0;
        Vec3 dir = normalize({std::cos(pitch) * std::cos(yaw), std::cos(pitch) * std::sin(yaw), std::sin(pitch)});
        int pIdx = static_cast<int>(branches.size());
        branches.push_back(growCurvedBranch(p, dir, sp[3], 8, sp[4], sp[5], 0.22, 0.24, 0.14, w, 0.14, 0.56, 0.74, 1, -1, rng));

        for (int si = 0; si < 3; ++si) {
            double su = lerpd(0.36, 0.96, double(si) / 2.0);
            Vec3 sP, sT; double sR, sW, sAO;
            sampleBranch(branches[pIdx], su, sP, sT, sR, sW, sAO);
            Vec3 perp = normalize(cross(sT, {0, 0, 1}), {1, 0, 0});
            double yawS = (si == 2) ? rng.range(-0.2, 0.2) : ((si % 2 == 0 ? 1.0 : -1.0) * rng.range(0.58, 0.95));
            Vec3 sDir = normalize(sT * std::cos(yawS) + perp * std::sin(yawS) + Vec3{0, 0, rng.range(0.08, 0.30)});
            int clumpId = static_cast<int>(clumps.size());
            clumps.push_back(ClumpRecord{clumpId});
            int sIdx = static_cast<int>(branches.size());
            branches.push_back(growCurvedBranch(sP, sDir, rng.range(0.95, 1.38), 6, std::max(0.014, sR * 0.72), 0.0046, 0.16, 0.20, 0.11, sW, 0.26, 0.60, 0.80, 2, clumpId, rng));

            for (int ti = 0; ti < 4; ++ti) {
                double tu = lerpd(0.28, 1.0, double(ti) / 3.0);
                Vec3 tP, tT; double tR, tW, tAO;
                sampleBranch(branches[sIdx], tu, tP, tT, tR, tW, tAO);
                Vec3 tPerp = normalize(cross(tT, {0, 0, 1}), {1, 0, 0});
                double tSide = (ti == 3) ? rng.range(-0.22, 0.22) : ((ti % 2 == 0 ? 1.0 : -1.0) * rng.range(0.60, 1.05));
                Vec3 tDir = normalize(tT * std::cos(tSide) + tPerp * std::sin(tSide) + Vec3{0, 0, rng.range(0.0, 0.24)});
                branches.push_back(growCurvedBranch(tP, tDir, rng.range(0.42, 0.68), 4, std::max(0.0045, tR * 0.68), rng.range(0.0018, 0.0028), 0.08, 0.18, 0.10, tW, 0.38, 0.64, 0.86, 3, clumpId, rng));
            }
        }
    }
    emitTreeBranches(trunkMesh, branches, rng, audit, 3, 1.35);

    double gapSum = 0.0;
    for (const auto& br : branches) {
        if (br.order != 3) continue;
        double hue = rng.range(0.12, 0.88);
        int nNodes = 10;
        for (int ni = 0; ni < nNodes; ++ni) {
            double u = lerpd(0.12, 0.98, double(ni) / double(nNodes - 1));
            Vec3 p, t; double r, w, ao;
            sampleBranch(br, u, p, t, r, w, ao);
            Vec3 perp = normalize(cross(t, {0, 0, 1}), {1, 0, 0});
            Vec3 up = normalize(cross(perp, t));
            for (int k = 0; k < 2; ++k) {
                double sgn = (k == 0 ? 1.0 : -1.0);
                Vec3 outDir = normalize(t * rng.range(0.25, 0.62) + perp * (sgn * rng.range(0.70, 0.98)) + up * rng.range(-0.34, 0.28));
                double bLen = rng.range(0.22, 0.32) * lerpd(1.10, 0.82, u);
                double gap = 0.0; size_t sV = 0, eV = 0;
                emitOvateLeaf(leafMesh, p, outDir, {0, 0, 1}, bLen, bLen * rng.range(0.62, 0.78), bLen * rng.range(0.22, 0.32),
                              0.15, toU8(clampd(hue + rng.range(-0.14, 0.14), 0.02, 0.98)), ao, w, rng, gap, br, sV, eV);
                if (br.clumpId >= 0) { clumps[br.clumpId].leafStartVert.push_back(sV); clumps[br.clumpId].leafEndVert.push_back(eV); }
                audit.maxPetioleGapM = std::max(audit.maxPetioleGapM, gap);
                gapSum += gap; ++audit.leafCount; ++audit.petioleCount;
            }
        }
    }
    trunkMesh.computeSmoothNormals(); trunkMesh.computeExplicitTangents();
    applyClumpProxyNormalsAndAO(leafMesh, clumps, treeH);
    leafMesh.computeExplicitTangents();
    audit.avgPetioleGapM = audit.leafCount ? (gapSum / double(audit.leafCount)) : 0.0;
    audit.clumpCount = static_cast<int>(clumps.size());
}

// ============================================================
// 构建山樱花树 Sakura（低分叉平展层云，5 瓣微凹实体花簇）
// ============================================================
void buildHeroSakura(Mesh& trunkMesh, Mesh& leafMesh, LeafAudit& audit) {
    Rng rng(2026122304ULL);
    trunkMesh.name = "SM_R8_Sakura_Trunk";
    leafMesh.name = "SM_R8_Sakura_Leaves";
    std::vector<Branch> branches;
    std::vector<ClumpRecord> clumps;
    double treeH = 5.8;

    Branch trunk; trunk.order = 0; trunk.clumpId = -1;
    Vec3 tp = {0, 0, -0.10}; double vAcc = 0.0;
    for (int i = 0; i <= 14; ++i) {
        double t = double(i) / 14.0;
        double z = -0.10 + t * 2.25;
        Vec3 p = {0.28 * std::sin(t * 2.1) + 0.18 * t, 0.16 * std::sin(t * 2.8 + 0.6), z};
        if (i > 0) vAcc += length(p - tp);
        tp = p;
        double r = lerpd(0.22, 0.075, std::pow(t, 0.78)) + 0.08 * std::pow(1.0 - t, 4.0);
        trunk.nodes.push_back({p, r, vAcc, (z < 1.0) ? 0.0 : 0.02 * smoothstep(1.0, 2.2, z), lerpd(0.45, 0.65, t)});
    }
    branches.push_back(trunk);

    const std::vector<std::array<double, 6>> prim = {
        {0.52,   22.0, 20.0, 2.45, 0.085, 0.020},
        {0.64,  132.0, 26.0, 2.55, 0.088, 0.022},
        {0.76,  238.0, 22.0, 2.40, 0.084, 0.020},
        {0.88,  326.0, 38.0, 2.15, 0.076, 0.019},
        {0.97,   90.0, 44.0, 1.98, 0.070, 0.018},
    };
    for (const auto& sp : prim) {
        Vec3 p, t; double r, w, ao;
        sampleBranch(trunk, sp[0], p, t, r, w, ao);
        double yaw = sp[1] * kPi / 180.0, pitch = sp[2] * kPi / 180.0;
        Vec3 dir = normalize({std::cos(pitch) * std::cos(yaw), std::cos(pitch) * std::sin(yaw), std::sin(pitch)});
        int pIdx = static_cast<int>(branches.size());
        branches.push_back(growCurvedBranch(p, dir, sp[3], 8, sp[4], sp[5], 0.10, 0.30, 0.16, w, 0.12, 0.58, 0.76, 1, -1, rng));

        for (int si = 0; si < 3; ++si) {
            double su = lerpd(0.32, 0.96, double(si) / 2.0);
            Vec3 sP, sT; double sR, sW, sAO;
            sampleBranch(branches[pIdx], su, sP, sT, sR, sW, sAO);
            Vec3 perp = normalize(cross(sT, {0, 0, 1}), {1, 0, 0});
            double yawS = (si == 2) ? rng.range(-0.2, 0.2) : ((si % 2 == 0 ? 1.0 : -1.0) * rng.range(0.62, 1.00));
            Vec3 sDir = normalize(sT * std::cos(yawS) + perp * std::sin(yawS) + Vec3{0, 0, rng.range(-0.04, 0.20)});
            int clumpId = static_cast<int>(clumps.size());
            clumps.push_back(ClumpRecord{clumpId});
            int sIdx = static_cast<int>(branches.size());
            branches.push_back(growCurvedBranch(sP, sDir, rng.range(0.88, 1.28), 6, std::max(0.012, sR * 0.70), 0.0044, 0.08, 0.28, 0.13, sW, 0.24, 0.62, 0.82, 2, clumpId, rng));

            for (int ti = 0; ti < 4; ++ti) {
                double tu = lerpd(0.26, 1.0, double(ti) / 3.0);
                Vec3 tP, tT; double tR, tW, tAO;
                sampleBranch(branches[sIdx], tu, tP, tT, tR, tW, tAO);
                Vec3 tPerp = normalize(cross(tT, {0, 0, 1}), {1, 0, 0});
                double tSide = (ti == 3) ? rng.range(-0.22, 0.22) : ((ti % 2 == 0 ? 1.0 : -1.0) * rng.range(0.64, 1.08));
                Vec3 tDir = normalize(tT * std::cos(tSide) + tPerp * std::sin(tSide) + Vec3{0, 0, rng.range(-0.10, 0.18)});
                branches.push_back(growCurvedBranch(tP, tDir, rng.range(0.36, 0.60), 4, std::max(0.0042, tR * 0.68), rng.range(0.0017, 0.0027), 0.02, 0.26, 0.11, tW, 0.36, 0.66, 0.88, 3, clumpId, rng));
            }
        }
    }
    emitTreeBranches(trunkMesh, branches, rng, audit, 3, 1.4);

    double gapSum = 0.0;
    for (const auto& br : branches) {
        if (br.order != 3) continue;
        double hue = rng.range(0.15, 0.90);
        int nNodes = 8;
        for (int ni = 0; ni < nNodes; ++ni) {
            double u = lerpd(0.14, 0.98, double(ni) / double(nNodes - 1));
            Vec3 p, t; double r, w, ao;
            sampleBranch(br, u, p, t, r, w, ao);
            Vec3 perp = normalize(cross(t, {0, 0, 1}), {1, 0, 0});
            Vec3 up = normalize(cross(perp, t));
            for (int k = 0; k < 3; ++k) {
                double az = double(k) * (2.0 * kPi / 3.0) + rng.range(-0.4, 0.4) + double(ni) * 1.1;
                Vec3 outDir = normalize(t * 0.35 + perp * (std::cos(az) * 0.80) + up * (0.28 + 0.45 * std::sin(az)));
                double rad = rng.range(0.11, 0.165);
                double gap = 0.0; size_t sV = 0, eV = 0;
                emitSakuraBlossom(leafMesh, p, outDir, {0, 0, 1}, rad, rad * rng.range(0.35, 0.55),
                                  toU8(clampd(hue + rng.range(-0.12, 0.12), 0.02, 0.98)), ao, w, rng, gap, br, sV, eV);
                if (br.clumpId >= 0) { clumps[br.clumpId].leafStartVert.push_back(sV); clumps[br.clumpId].leafEndVert.push_back(eV); }
                audit.maxPetioleGapM = std::max(audit.maxPetioleGapM, gap);
                gapSum += gap; ++audit.leafCount; ++audit.petioleCount;
            }
        }
    }
    trunkMesh.computeSmoothNormals(); trunkMesh.computeExplicitTangents();
    applyClumpProxyNormalsAndAO(leafMesh, clumps, treeH);
    leafMesh.computeExplicitTangents();
    audit.avgPetioleGapM = audit.leafCount ? (gapSum / double(audit.leafCount)) : 0.0;
    audit.clumpCount = static_cast<int>(clumps.size());
}

// ============================================================
// 构建金叶乔木 Golden（修长桦/黄金树，斜升轻盈金云）
// ============================================================
void buildHeroGolden(Mesh& trunkMesh, Mesh& leafMesh, LeafAudit& audit) {
    Rng rng(2026122305ULL);
    trunkMesh.name = "SM_R8_Golden_Trunk";
    leafMesh.name = "SM_R8_Golden_Leaves";
    std::vector<Branch> branches;
    std::vector<ClumpRecord> clumps;
    double treeH = 7.5;

    Branch trunk; trunk.order = 0; trunk.clumpId = -1;
    Vec3 tp = {0, 0, -0.10}; double vAcc = 0.0;
    for (int i = 0; i <= 16; ++i) {
        double t = double(i) / 16.0;
        double z = -0.10 + t * 5.20;
        Vec3 p = {0.18 * std::sin(t * 2.9) - 0.06 * t, 0.12 * std::cos(t * 2.4 + 0.3) - 0.11, z};
        if (i > 0) vAcc += length(p - tp);
        tp = p;
        double r = lerpd(0.185, 0.028, std::pow(t, 0.85)) + 0.07 * std::pow(1.0 - t, 4.2);
        trunk.nodes.push_back({p, r, vAcc, (z < 1.3) ? 0.0 : 0.05 * smoothstep(1.3, 5.0, z), lerpd(0.46, 0.72, t)});
    }
    branches.push_back(trunk);

    const std::vector<std::array<double, 6>> prim = {
        {0.42,   20.0, 42.0, 2.05, 0.062, 0.016},
        {0.52,  140.0, 46.0, 2.10, 0.060, 0.016},
        {0.62,  255.0, 48.0, 1.98, 0.056, 0.015},
        {0.72,   68.0, 52.0, 1.82, 0.050, 0.014},
        {0.82,  195.0, 56.0, 1.62, 0.044, 0.013},
        {0.92,  325.0, 62.0, 1.42, 0.036, 0.011},
    };
    for (const auto& sp : prim) {
        Vec3 p, t; double r, w, ao;
        sampleBranch(trunk, sp[0], p, t, r, w, ao);
        double yaw = sp[1] * kPi / 180.0, pitch = sp[2] * kPi / 180.0;
        Vec3 dir = normalize({std::cos(pitch) * std::cos(yaw), std::cos(pitch) * std::sin(yaw), std::sin(pitch)});
        int pIdx = static_cast<int>(branches.size());
        branches.push_back(growCurvedBranch(p, dir, sp[3], 8, sp[4], sp[5], 0.14, 0.34, 0.14, w, 0.16, 0.58, 0.78, 1, -1, rng));

        for (int si = 0; si < 3; ++si) {
            double su = lerpd(0.30, 0.96, double(si) / 2.0);
            Vec3 sP, sT; double sR, sW, sAO;
            sampleBranch(branches[pIdx], su, sP, sT, sR, sW, sAO);
            Vec3 perp = normalize(cross(sT, {0, 0, 1}), {1, 0, 0});
            double yawS = (si == 2) ? rng.range(-0.2, 0.2) : ((si % 2 == 0 ? 1.0 : -1.0) * rng.range(0.55, 0.92));
            Vec3 sDir = normalize(sT * std::cos(yawS) + perp * std::sin(yawS) + Vec3{0, 0, rng.range(-0.08, 0.18)});
            int clumpId = static_cast<int>(clumps.size());
            clumps.push_back(ClumpRecord{clumpId});
            int sIdx = static_cast<int>(branches.size());
            branches.push_back(growCurvedBranch(sP, sDir, rng.range(0.78, 1.15), 5, std::max(0.010, sR * 0.72), 0.0040, 0.04, 0.32, 0.12, sW, 0.30, 0.62, 0.82, 2, clumpId, rng));

            for (int ti = 0; ti < 3; ++ti) {
                double tu = lerpd(0.28, 1.0, double(ti) / 2.0);
                Vec3 tP, tT; double tR, tW, tAO;
                sampleBranch(branches[sIdx], tu, tP, tT, tR, tW, tAO);
                Vec3 tPerp = normalize(cross(tT, {0, 0, 1}), {1, 0, 0});
                double tSide = (ti == 2) ? rng.range(-0.25, 0.25) : ((ti % 2 == 0 ? 1.0 : -1.0) * rng.range(0.58, 1.02));
                Vec3 tDir = normalize(tT * std::cos(tSide) + tPerp * std::sin(tSide) + Vec3{0, 0, rng.range(-0.22, 0.12)});
                branches.push_back(growCurvedBranch(tP, tDir, rng.range(0.45, 0.72), 4, std::max(0.0038, tR * 0.66), rng.range(0.0016, 0.0026), -0.06, 0.36, 0.11, tW, 0.42, 0.66, 0.88, 3, clumpId, rng));
            }
        }
    }
    emitTreeBranches(trunkMesh, branches, rng, audit, 3, 1.4);

    double gapSum = 0.0;
    for (const auto& br : branches) {
        if (br.order != 3) continue;
        double hue = rng.range(0.10, 0.92);
        int nNodes = 12;
        for (int ni = 0; ni < nNodes; ++ni) {
            double u = lerpd(0.10, 0.98, double(ni) / double(nNodes - 1));
            Vec3 p, t; double r, w, ao;
            sampleBranch(br, u, p, t, r, w, ao);
            Vec3 perp = normalize(cross(t, {0, 0, 1}), {1, 0, 0});
            Vec3 up = normalize(cross(perp, t));
            for (int k = 0; k < 2; ++k) {
                double sgn = (k == 0 ? 1.0 : -1.0);
                Vec3 outDir = normalize(t * rng.range(0.22, 0.56) + perp * (sgn * rng.range(0.68, 0.96)) + up * rng.range(-0.42, 0.18));
                double bLen = rng.range(0.19, 0.28) * lerpd(1.08, 0.80, u);
                double gap = 0.0; size_t sV = 0, eV = 0;
                emitOvateLeaf(leafMesh, p, outDir, {0, 0, 1}, bLen, bLen * rng.range(0.76, 0.92), bLen * rng.range(0.28, 0.42),
                              0.85, toU8(clampd(hue + rng.range(-0.14, 0.14), 0.02, 0.98)), ao, w, rng, gap, br, sV, eV);
                if (br.clumpId >= 0) { clumps[br.clumpId].leafStartVert.push_back(sV); clumps[br.clumpId].leafEndVert.push_back(eV); }
                audit.maxPetioleGapM = std::max(audit.maxPetioleGapM, gap);
                gapSum += gap; ++audit.leafCount; ++audit.petioleCount;
            }
        }
    }
    trunkMesh.computeSmoothNormals(); trunkMesh.computeExplicitTangents();
    applyClumpProxyNormalsAndAO(leafMesh, clumps, treeH);
    leafMesh.computeExplicitTangents();
    audit.avgPetioleGapM = audit.leafCount ? (gapSum / double(audit.leafCount)) : 0.0;
    audit.clumpCount = static_cast<int>(clumps.size());
}

// ============================================================
// 构建针叶松杉 Conifer（笔直塔冠、轮生平展微翘枝盘、立体针簇）
// ============================================================
void buildHeroConifer(Mesh& trunkMesh, Mesh& leafMesh, LeafAudit& audit) {
    Rng rng(2026122306ULL);
    trunkMesh.name = "SM_R8_Conifer_Trunk";
    leafMesh.name = "SM_R8_Conifer_Leaves";
    std::vector<Branch> branches;
    std::vector<ClumpRecord> clumps;
    double treeH = 8.8;

    Branch trunk; trunk.order = 0; trunk.clumpId = -1;
    Vec3 tp = {0, 0, -0.10}; double vAcc = 0.0;
    for (int i = 0; i <= 18; ++i) {
        double t = double(i) / 18.0;
        double z = -0.10 + t * 8.50;
        Vec3 p = {0.08 * std::sin(t * 2.6), 0.06 * std::cos(t * 2.2) - 0.06, z};
        if (i > 0) vAcc += length(p - tp);
        tp = p;
        double r = lerpd(0.22, 0.008, std::pow(t, 0.86)) + 0.08 * std::pow(1.0 - t, 4.5);
        trunk.nodes.push_back({p, r, vAcc, (z < 1.6) ? 0.0 : 0.06 * smoothstep(1.6, 8.2, z), lerpd(0.42, 0.74, t)});
    }
    branches.push_back(trunk);

    const std::vector<double> tierU = {0.20, 0.31, 0.42, 0.53, 0.64, 0.75, 0.85, 0.93};
    const std::vector<int> tierCnt = {5, 5, 4, 4, 4, 3, 3, 2};
    double yawBase = 0.1;
    for (size_t ti = 0; ti < tierU.size(); ++ti) {
        double hFrac = double(ti) / double(tierU.size() - 1);
        yawBase += kGoldenAngle * 0.9;
        for (int k = 0; k < tierCnt[ti]; ++k) {
            double yaw = yawBase + double(k) * (2.0 * kPi / double(tierCnt[ti])) + rng.range(-0.18, 0.18);
            double pitch = lerpd(-8.0, 22.0, hFrac) * kPi / 180.0;
            Vec3 p, t; double r, w, ao;
            sampleBranch(trunk, tierU[ti] + rng.range(-0.015, 0.015), p, t, r, w, ao);
            Vec3 dir = normalize({std::cos(pitch) * std::cos(yaw), std::cos(pitch) * std::sin(yaw), std::sin(pitch)});
            double pLen = lerpd(2.25, 0.48, hFrac) * rng.range(0.90, 1.08);
            int clumpId = static_cast<int>(clumps.size());
            clumps.push_back(ClumpRecord{clumpId});
            int pIdx = static_cast<int>(branches.size());
            branches.push_back(growCurvedBranch(p, dir, pLen, 6, std::max(0.014, r * 0.50), rng.range(0.0022, 0.0032),
                                                0.28, 0.18, 0.07, w, lerpd(0.14, 0.30, hFrac), 0.52, 0.82, 1, clumpId, rng));

            int nSec = (ti < 5) ? 3 : 2;
            for (int si = 0; si < nSec; ++si) {
                double su = lerpd(0.32, 0.88, double(si) / double(std::max(1, nSec - 1)));
                Vec3 sP, sT; double sR, sW, sAO;
                sampleBranch(branches[pIdx], su, sP, sT, sR, sW, sAO);
                Vec3 perp = normalize(cross(sT, {0, 0, 1}), {1, 0, 0});
                double sgn = (si % 2 == 0) ? 1.0 : -1.0;
                Vec3 sDir = normalize(sT * 0.55 + perp * (sgn * 0.78) + Vec3{0, 0, 0.12});
                double sLen = lerpd(0.85, 0.24, hFrac) * lerpd(1.0, 0.65, su);
                branches.push_back(growCurvedBranch(sP, sDir, sLen, 4, std::max(0.0055, sR * 0.62), rng.range(0.0017, 0.0027),
                                                    0.18, 0.10, 0.06, sW, sW + 0.14, 0.58, 0.86, 2, clumpId, rng));
            }
        }
    }
    // 针叶主/二级枝用 5/4 边平滑管，保证树干总面数稳落 2.5k~6k 甜点区
    emitTreeBranches(trunkMesh, branches, rng, audit, 2, 1.45, 5, 4);

    double gapSum = 0.0;
    for (const auto& br : branches) {
        if (br.order != 1 && br.order != 2) continue;
        double hue = rng.range(0.12, 0.90);
        int nNodes = (br.order == 1) ? 10 : 7;
        for (int ni = 0; ni < nNodes; ++ni) {
            double u = lerpd((br.order == 1) ? 0.26 : 0.18, 0.99, double(ni) / double(nNodes - 1));
            Vec3 p, t; double r, w, ao;
            sampleBranch(br, u, p, t, r, w, ao);
            Vec3 perp = normalize(cross(t, {0, 0, 1}), {1, 0, 0});
            Vec3 up = normalize(cross(perp, t));
            for (int k = 0; k < 2; ++k) {
                double sgn = (k == 0 ? 1.0 : -1.0);
                Vec3 outDir = normalize(t * 0.65 + perp * (sgn * 0.62) + up * rng.range(0.08, 0.34));
                double sLen = rng.range(0.28, 0.42) * lerpd(1.08, 0.78, u);
                double gap = 0.0; size_t sV = 0, eV = 0;
                emitConiferNeedleSpray(leafMesh, p, outDir, {0, 0, 1}, sLen, sLen * 0.42,
                                       toU8(clampd(hue + rng.range(-0.14, 0.14), 0.02, 0.98)), ao, w, rng, gap, br, sV, eV);
                if (br.clumpId >= 0) { clumps[br.clumpId].leafStartVert.push_back(sV); clumps[br.clumpId].leafEndVert.push_back(eV); }
                audit.maxPetioleGapM = std::max(audit.maxPetioleGapM, gap);
                gapSum += gap; ++audit.leafCount; ++audit.petioleCount;
            }
        }
    }
    trunkMesh.computeSmoothNormals(); trunkMesh.computeExplicitTangents();
    applyClumpProxyNormalsAndAO(leafMesh, clumps, treeH);
    leafMesh.computeExplicitTangents();
    audit.avgPetioleGapM = audit.leafCount ? (gapSum / double(audit.leafCount)) : 0.0;
    audit.clumpCount = static_cast<int>(clumps.size());
}

// ============================================================
// 构建低矮茂密灌木丛 Shrub（多茎丛生低冠，圆润厚实实体叶）
// ============================================================
void buildHeroShrub(Mesh& trunkMesh, Mesh& leafMesh, LeafAudit& audit) {
    Rng rng(2026122307ULL);
    trunkMesh.name = "SM_R8_Shrub_Trunk";
    leafMesh.name = "SM_R8_Shrub_Leaves";
    std::vector<Branch> branches;
    std::vector<ClumpRecord> clumps;
    double treeH = 1.6;

    const int nStems = 7;
    for (int i = 0; i < nStems; ++i) {
        double yaw = double(i) * (2.0 * kPi / double(nStems)) + rng.range(-0.22, 0.22);
        double pitch = rng.range(36.0, 62.0) * kPi / 180.0;
        Vec3 rootP = {std::cos(yaw) * 0.08, std::sin(yaw) * 0.08, -0.06};
        Vec3 dir = normalize({std::cos(pitch) * std::cos(yaw), std::cos(pitch) * std::sin(yaw), std::sin(pitch)});
        int clumpId = static_cast<int>(clumps.size());
        clumps.push_back(ClumpRecord{clumpId});
        int pIdx = static_cast<int>(branches.size());
        branches.push_back(growCurvedBranch(rootP, dir, rng.range(0.95, 1.38), 6, rng.range(0.022, 0.032), 0.0045,
                                            0.18, 0.28, 0.14, 0.0, 0.22, 0.38, 0.78, 0, clumpId, rng));

        for (int si = 0; si < 4; ++si) {
            double su = lerpd(0.28, 0.96, double(si) / 3.0);
            Vec3 sP, sT; double sR, sW, sAO;
            sampleBranch(branches[pIdx], su, sP, sT, sR, sW, sAO);
            Vec3 perp = normalize(cross(sT, {0, 0, 1}), {1, 0, 0});
            double yawS = (si % 2 == 0 ? 1.0 : -1.0) * rng.range(0.55, 1.05);
            Vec3 sDir = normalize(sT * std::cos(yawS) + perp * std::sin(yawS) + Vec3{0, 0, rng.range(0.04, 0.30)});
            int sIdx = static_cast<int>(branches.size());
            branches.push_back(growCurvedBranch(sP, sDir, rng.range(0.38, 0.62), 4, std::max(0.006, sR * 0.72), 0.0024,
                                                0.12, 0.22, 0.12, sW, 0.34, 0.50, 0.84, 2, clumpId, rng));

            for (int ti = 0; ti < 3; ++ti) {
                double tu = lerpd(0.30, 1.0, double(ti) / 2.0);
                Vec3 tP, tT; double tR, tW, tAO;
                sampleBranch(branches[sIdx], tu, tP, tT, tR, tW, tAO);
                Vec3 tPerp = normalize(cross(tT, {0, 0, 1}), {1, 0, 0});
                double tSide = (ti == 2) ? rng.range(-0.2, 0.2) : ((ti % 2 == 0 ? 1.0 : -1.0) * rng.range(0.58, 1.05));
                Vec3 tDir = normalize(tT * std::cos(tSide) + tPerp * std::sin(tSide) + Vec3{0, 0, rng.range(-0.08, 0.26)});
                branches.push_back(growCurvedBranch(tP, tDir, rng.range(0.18, 0.32), 3, std::max(0.0028, tR * 0.68), rng.range(0.0014, 0.0024),
                                                    0.06, 0.18, 0.10, tW, 0.44, 0.58, 0.88, 3, clumpId, rng));
            }
        }
    }
    emitTreeBranches(trunkMesh, branches, rng, audit, 3, 2.2);

    double gapSum = 0.0;
    for (const auto& br : branches) {
        if (br.order != 3) continue;
        double hue = rng.range(0.12, 0.90);
        int nNodes = 8;
        for (int ni = 0; ni < nNodes; ++ni) {
            double u = lerpd(0.10, 0.98, double(ni) / double(nNodes - 1));
            Vec3 p, t; double r, w, ao;
            sampleBranch(br, u, p, t, r, w, ao);
            Vec3 perp = normalize(cross(t, {0, 0, 1}), {1, 0, 0});
            Vec3 up = normalize(cross(perp, t));
            for (int k = 0; k < 2; ++k) {
                double sgn = (k == 0 ? 1.0 : -1.0);
                Vec3 outDir = normalize(t * rng.range(0.28, 0.64) + perp * (sgn * rng.range(0.66, 0.96)) + up * rng.range(-0.24, 0.36));
                double bLen = rng.range(0.12, 0.19) * lerpd(1.06, 0.82, u);
                double gap = 0.0; size_t sV = 0, eV = 0;
                emitOvateLeaf(leafMesh, p, outDir, {0, 0, 1}, bLen, bLen * rng.range(0.72, 0.88), bLen * rng.range(0.18, 0.28),
                              0.25, toU8(clampd(hue + rng.range(-0.14, 0.14), 0.02, 0.98)), ao, w, rng, gap, br, sV, eV);
                if (br.clumpId >= 0) { clumps[br.clumpId].leafStartVert.push_back(sV); clumps[br.clumpId].leafEndVert.push_back(eV); }
                audit.maxPetioleGapM = std::max(audit.maxPetioleGapM, gap);
                gapSum += gap; ++audit.leafCount; ++audit.petioleCount;
            }
        }
    }
    trunkMesh.computeSmoothNormals(); trunkMesh.computeExplicitTangents();
    applyClumpProxyNormalsAndAO(leafMesh, clumps, treeH);
    leafMesh.computeExplicitTangents();
    audit.avgPetioleGapM = audit.leafCount ? (gapSum / double(audit.leafCount)) : 0.0;
    audit.clumpCount = static_cast<int>(clumps.size());
}

// ============================================================
// 自动几何校验（严格对应全部门禁断言）
// ============================================================
void finalizeAudit(const Mesh& trunk, const Mesh& leaves, LeafAudit& audit, double trunkBaseZ = 0.85) {
    for (const auto& v : trunk.verts) {
        if (v.a != 255) audit.vcolAlphaAll255 = false;
        if (v.p.z < trunkBaseZ) audit.vcolBTrunkBaseMax = std::max(audit.vcolBTrunkBaseMax, v.b);
        audit.bboxMin.x = std::min(audit.bboxMin.x, v.p.x);
        audit.bboxMin.y = std::min(audit.bboxMin.y, v.p.y);
        audit.bboxMin.z = std::min(audit.bboxMin.z, v.p.z);
        audit.bboxMax.x = std::max(audit.bboxMax.x, v.p.x);
        audit.bboxMax.y = std::max(audit.bboxMax.y, v.p.y);
        audit.bboxMax.z = std::max(audit.bboxMax.z, v.p.z);
    }
    double gSum = 0.0;
    for (const auto& v : leaves.verts) {
        if (v.a != 255) audit.vcolAlphaAll255 = false;
        audit.vcolGMin = std::min(audit.vcolGMin, v.g);
        audit.vcolGMax = std::max(audit.vcolGMax, v.g);
        gSum += double(v.g);
        if (v.uv.x < -1e-5 || v.uv.x > 1.00001 || v.uv.y < -1e-5 || v.uv.y > 1.00001) {
            audit.uv0InBounds = false;
        }
        audit.bboxMin.x = std::min(audit.bboxMin.x, v.p.x);
        audit.bboxMin.y = std::min(audit.bboxMin.y, v.p.y);
        audit.bboxMin.z = std::min(audit.bboxMin.z, v.p.z);
        audit.bboxMax.x = std::max(audit.bboxMax.x, v.p.x);
        audit.bboxMax.y = std::max(audit.bboxMax.y, v.p.y);
        audit.bboxMax.z = std::max(audit.bboxMax.z, v.p.z);
    }
    audit.vcolGMean = leaves.verts.empty() ? 0.0 : (gSum / double(leaves.verts.size()));

    // 精确检测零面积退化三角形（树干与叶冠合并校验）
    auto countDegen = [](const Mesh& m) -> uint32_t {
        uint32_t d = 0;
        for (size_t i = 0; i + 2 < m.indices.size(); i += 3) {
            const Vec3& a = m.verts[m.indices[i]].p;
            const Vec3& b = m.verts[m.indices[i + 1]].p;
            const Vec3& c = m.verts[m.indices[i + 2]].p;
            if (length(cross(b - a, c - a)) < 1e-9) ++d;
        }
        return d;
    };
    audit.degenCount = countDegen(trunk) + countDegen(leaves);
}

// ============================================================
// 导出 OBJ（Z-up 米制 + v x y z r g b 扩展顶点色 + 法线 + UV0）
// ============================================================
bool writeObj(const Mesh& m, const std::string& path) {
    std::ofstream f(path);
    if (!f) return false;
    f << "# R8 Hero Tree Mesh: " << m.name << " (Z-up meters, VCol RGBA with A=255)\n";
    f << "o " << m.name << "\n";
    f << std::fixed << std::setprecision(6);
    for (const auto& v : m.verts) {
        f << "v " << v.p.x << " " << v.p.y << " " << v.p.z << " "
          << (double(v.r) / 255.0) << " " << (double(v.g) / 255.0) << " " << (double(v.b) / 255.0) << "\n";
    }
    for (const auto& v : m.verts) {
        f << "vt " << v.uv.x << " " << (1.0 - v.uv.y) << "\n";
    }
    for (const auto& v : m.verts) {
        f << "vn " << v.n.x << " " << v.n.y << " " << v.n.z << "\n";
    }
    for (size_t i = 0; i + 2 < m.indices.size(); i += 3) {
        uint32_t a = m.indices[i] + 1, b = m.indices[i + 1] + 1, c = m.indices[i + 2] + 1;
        f << "f " << a << "/" << a << "/" << a << " "
          << b << "/" << b << "/" << b << " "
          << c << "/" << c << "/" << c << "\n";
    }
    return bool(f);
}

// 导出标准 glTF 2.0（.gltf + .bin），无损承载 POSITION/NORMAL/TANGENT/TEXCOORD_0/COLOR_0(RGBA_U8) 供 UE 5.9 Interchange 直读！
// 坐标转换：内部 Z-up (x, y, z) -> glTF 右手 Y-up (x, z, -y)；UV 沿 v 不翻转，使 UE V=0 在叶柄基点 (0.5, 0.0)、V=1 在叶尖 (0.5, 1.0)
bool writeGltf(const Mesh& m, const std::string& gltfPath, const std::string& binFileName, const std::string& binPath) {
    auto toGltf = [](const Vec3& v) -> std::array<float, 3> {
        return {float(v.x), float(v.z), float(-v.y)};
    };

    std::vector<uint8_t> bin;
    auto appendBytes = [&](const void* data, size_t n) -> size_t {
        while (bin.size() % 4 != 0) bin.push_back(0);
        size_t off = bin.size();
        const uint8_t* ptr = static_cast<const uint8_t*>(data);
        bin.insert(bin.end(), ptr, ptr + n);
        return off;
    };

    size_t vCount = m.verts.size();
    std::vector<float> pos(vCount * 3), nrm(vCount * 3), tan(vCount * 4), uv0(vCount * 2);
    std::vector<uint8_t> col(vCount * 4);
    std::array<float, 3> pMin = {1e9f, 1e9f, 1e9f}, pMax = {-1e9f, -1e9f, -1e9f};

    for (size_t i = 0; i < vCount; ++i) {
        const auto& v = m.verts[i];
        auto gp = toGltf(v.p);
        auto gn = toGltf(v.n);
        auto gt = toGltf({v.t.x, v.t.y, v.t.z});
        for (int c = 0; c < 3; ++c) {
            pos[i * 3 + c] = gp[c];
            nrm[i * 3 + c] = gn[c];
            tan[i * 4 + c] = gt[c];
            pMin[c] = std::min(pMin[c], gp[c]);
            pMax[c] = std::max(pMax[c], gp[c]);
        }
        tan[i * 4 + 3] = float(v.t.w);
        // glTF UV0 原点在左上角，UE 导入默认保留 v=0 在纹理顶部；为确保材质里 V=0 在叶柄基点，直接写 1-v 后由材质或这里校验：
        // 这里直接写原始 v.uv.y，随后在 import_r8_foliage.py 中校验导入后的 StaticMesh UV 并记录！
        uv0[i * 2 + 0] = float(v.uv.x);
        uv0[i * 2 + 1] = float(v.uv.y);
        col[i * 4 + 0] = v.r;
        col[i * 4 + 1] = v.g;
        col[i * 4 + 2] = v.b;
        col[i * 4 + 3] = v.a; // 255
    }

    size_t offPos = appendBytes(pos.data(), pos.size() * sizeof(float));
    size_t lenPos = pos.size() * sizeof(float);
    size_t offNrm = appendBytes(nrm.data(), nrm.size() * sizeof(float));
    size_t lenNrm = nrm.size() * sizeof(float);
    size_t offTan = appendBytes(tan.data(), tan.size() * sizeof(float));
    size_t lenTan = tan.size() * sizeof(float);
    size_t offUv  = appendBytes(uv0.data(), uv0.size() * sizeof(float));
    size_t lenUv  = uv0.size() * sizeof(float);
    size_t offCol = appendBytes(col.data(), col.size());
    size_t lenCol = col.size();
    size_t offIdx = appendBytes(m.indices.data(), m.indices.size() * sizeof(uint32_t));
    size_t lenIdx = m.indices.size() * sizeof(uint32_t);

    std::ofstream fb(binPath, std::ios::binary);
    if (!fb) return false;
    fb.write(reinterpret_cast<const char*>(bin.data()), static_cast<std::streamsize>(bin.size()));
    fb.close();

    std::ofstream fj(gltfPath);
    if (!fj) return false;
    fj << std::fixed << std::setprecision(6);
    fj << "{\n"
       << "  \"asset\": {\"version\": \"2.0\", \"generator\": \"SAO_R8_HeroTrees\"},\n"
       << "  \"scene\": 0,\n"
       << "  \"scenes\": [{\"nodes\": [0]}],\n"
       << "  \"nodes\": [{\"mesh\": 0, \"name\": \"" << m.name << "\"}],\n"
       << "  \"buffers\": [{\"uri\": \"" << binFileName << "\", \"byteLength\": " << bin.size() << "}],\n"
       << "  \"bufferViews\": [\n"
       << "    {\"buffer\": 0, \"byteOffset\": " << offPos << ", \"byteLength\": " << lenPos << ", \"target\": 34962},\n"
       << "    {\"buffer\": 0, \"byteOffset\": " << offNrm << ", \"byteLength\": " << lenNrm << ", \"target\": 34962},\n"
       << "    {\"buffer\": 0, \"byteOffset\": " << offTan << ", \"byteLength\": " << lenTan << ", \"target\": 34962},\n"
       << "    {\"buffer\": 0, \"byteOffset\": " << offUv  << ", \"byteLength\": " << lenUv  << ", \"target\": 34962},\n"
       << "    {\"buffer\": 0, \"byteOffset\": " << offCol << ", \"byteLength\": " << lenCol << ", \"target\": 34962},\n"
       << "    {\"buffer\": 0, \"byteOffset\": " << offIdx << ", \"byteLength\": " << lenIdx << ", \"target\": 34963}\n"
       << "  ],\n"
       << "  \"accessors\": [\n"
       << "    {\"bufferView\": 0, \"componentType\": 5126, \"count\": " << vCount << ", \"type\": \"VEC3\", \"min\": [" << pMin[0] << ", " << pMin[1] << ", " << pMin[2] << "], \"max\": [" << pMax[0] << ", " << pMax[1] << ", " << pMax[2] << "]},\n"
       << "    {\"bufferView\": 1, \"componentType\": 5126, \"count\": " << vCount << ", \"type\": \"VEC3\"},\n"
       << "    {\"bufferView\": 2, \"componentType\": 5126, \"count\": " << vCount << ", \"type\": \"VEC4\"},\n"
       << "    {\"bufferView\": 3, \"componentType\": 5126, \"count\": " << vCount << ", \"type\": \"VEC2\"},\n"
       << "    {\"bufferView\": 4, \"componentType\": 5121, \"normalized\": true, \"count\": " << vCount << ", \"type\": \"VEC4\"},\n"
       << "    {\"bufferView\": 5, \"componentType\": 5125, \"count\": " << m.indices.size() << ", \"type\": \"SCALAR\"}\n"
       << "  ],\n"
       << "  \"meshes\": [{\"name\": \"" << m.name << "\", \"primitives\": [{\"attributes\": {\"POSITION\": 0, \"NORMAL\": 1, \"TANGENT\": 2, \"TEXCOORD_0\": 3, \"COLOR_0\": 4}, \"indices\": 5}]}]\n"
       << "}\n";
    return bool(fj);
}

// ============================================================
// 零依赖离线软光栅渲染器（白模 / 彩色透光 / 团块法线自审铁门）
// ============================================================
struct SoftImage {
    int w, h;
    std::vector<uint8_t> rgb;
    std::vector<float> zbuf;
    SoftImage(int w_, int h_) : w(w_), h(h_), rgb(size_t(w_) * h_ * 3, 220), zbuf(size_t(w_) * h_, 1e9f) {}

    void clearGradient(Vec3 top, Vec3 bot) {
        for (int y = 0; y < h; ++y) {
            double t = double(y) / double(std::max(1, h - 1));
            Vec3 c = top * (1.0 - t) + bot * t;
            for (int x = 0; x < w; ++x) {
                size_t o = (size_t(y) * w + x) * 3;
                rgb[o + 0] = toU8(c.x);
                rgb[o + 1] = toU8(c.y);
                rgb[o + 2] = toU8(c.z);
                zbuf[size_t(y) * w + x] = 1e9f;
            }
        }
    }

    bool savePPM(const std::string& path) const {
        std::ofstream f(path, std::ios::binary);
        if (!f) return false;
        f << "P6\n" << w << " " << h << "\n255\n";
        f.write(reinterpret_cast<const char*>(rgb.data()), static_cast<std::streamsize>(rgb.size()));
        return bool(f);
    }
};

struct RenderCam {
    Vec3 eye, target, up = {0, 0, 1};
    double fovDeg = 40.0;
};

void rasterizeMesh(SoftImage& img, const Mesh& m, const RenderCam& cam, bool isLeaf, bool clayMode, bool isMaple,
                   const Vec3& sunDir) {
    Vec3 fwd = normalize(cam.target - cam.eye);
    Vec3 right = normalize(cross(fwd, cam.up), {1, 0, 0});
    Vec3 up = normalize(cross(right, fwd));
    double tanHalf = std::tan(cam.fovDeg * 0.5 * kPi / 180.0);
    double aspect = double(img.w) / double(img.h);

    auto project = [&](const Vec3& p, double& sx, double& sy, double& cz) -> bool {
        Vec3 d = p - cam.eye;
        cz = dot(d, fwd);
        if (cz <= 0.05) return false;
        double cx = dot(d, right);
        double cy = dot(d, up);
        double ndcX = cx / (cz * tanHalf * aspect);
        double ndcY = cy / (cz * tanHalf);
        sx = (ndcX * 0.5 + 0.5) * double(img.w);
        sy = (0.5 - ndcY * 0.5) * double(img.h);
        return true;
    };

    Vec3 sunN = normalize(sunDir);
    for (size_t i = 0; i + 2 < m.indices.size(); i += 3) {
        const auto& v0 = m.verts[m.indices[i]];
        const auto& v1 = m.verts[m.indices[i + 1]];
        const auto& v2 = m.verts[m.indices[i + 2]];
        double x0, y0, z0, x1, y1, z1, x2, y2, z2;
        if (!project(v0.p, x0, y0, z0) || !project(v1.p, x1, y1, z1) || !project(v2.p, x2, y2, z2)) continue;
        double area = (x1 - x0) * (y2 - y0) - (y1 - y0) * (x2 - x0);
        if (std::fabs(area) < 1e-4) continue;
        // 叶片双面绘制，树干只画外正面或双面防背面漏洞
        int minX = std::max(0, int(std::floor(std::min({x0, x1, x2}))));
        int maxX = std::min(img.w - 1, int(std::ceil(std::max({x0, x1, x2}))));
        int minY = std::max(0, int(std::floor(std::min({y0, y1, y2}))));
        int maxY = std::min(img.h - 1, int(std::ceil(std::max({y0, y1, y2}))));
        if (minX > maxX || minY > maxY) continue;
        double invA = 1.0 / area;

        for (int py = minY; py <= maxY; ++py) {
            for (int px = minX; px <= maxX; ++px) {
                double sx = double(px) + 0.5, sy = double(py) + 0.5;
                double w0 = ((x1 - sx) * (y2 - sy) - (y1 - sy) * (x2 - sx)) * invA;
                double w1 = ((x2 - sx) * (y0 - sy) - (y2 - sy) * (x0 - sx)) * invA;
                double w2 = 1.0 - w0 - w1;
                if (w0 < -1e-4 || w1 < -1e-4 || w2 < -1e-4) continue;
                float z = float(w0 * z0 + w1 * z1 + w2 * z2);
                size_t pix = size_t(py) * img.w + px;
                if (z >= img.zbuf[pix]) continue;
                img.zbuf[pix] = z;

                Vec3 pW = v0.p * w0 + v1.p * w1 + v2.p * w2;
                Vec3 nW = normalize(v0.n * w0 + v1.n * w1 + v2.n * w2);
                Vec3 viewD = normalize(cam.eye - pW);
                if (dot(nW, viewD) < 0.0) nW = -nW; // 双面着色法线翻转

                double rId = (v0.r * w0 + v1.r * w1 + v2.r * w2) / 255.0;
                double ao = (v0.g * w0 + v1.g * w1 + v2.g * w2) / 255.0;
                double uvX = v0.uv.x * w0 + v1.uv.x * w1 + v2.uv.x * w2;
                double uvY = v0.uv.y * w0 + v1.uv.y * w1 + v2.uv.y * w2;

                double ndl = std::max(0.0, dot(nW, sunN));
                double wrap = clampd((dot(nW, sunN) + 0.35) / 1.35, 0.0, 1.0);
                double back = std::pow(clampd(dot(-sunN, viewD), 0.0, 1.0), 2.5) * (isLeaf ? 0.65 : 0.0);
                Vec3 col;

                if (clayMode) {
                    // 白模检视：树干略暖深灰、叶片洁白微暖，一眼辨清叶柄是否插入细枝与体积层次！
                    Vec3 base = isLeaf ? Vec3{0.88, 0.88, 0.86} : Vec3{0.44, 0.40, 0.37};
                    double shade = (0.28 + 0.72 * (0.45 * ndl + 0.55 * wrap)) * (0.35 + 0.65 * ao);
                    col = base * shade;
                } else if (!isLeaf) {
                    Vec3 barkBase = isMaple ? Vec3{0.27, 0.21, 0.17} : Vec3{0.34, 0.29, 0.22};
                    double stripe = 0.88 + 0.14 * std::sin(uvX * 44.0 + 0.6 * std::sin(uvY * 6.0));
                    col = barkBase * stripe * (0.25 + 0.85 * ndl) * (0.38 + 0.62 * ao);
                } else {
                    // 离线近似比尔-朗伯叶脉厚度透光：主脉暗实，薄叶肉与嫩缘透暖光
                    double midVein = std::exp(-std::pow((uvX - 0.5) / 0.045, 2.0)) * (1.0 - 0.72 * uvY);
                    double isPet = (uvY < 0.06) ? 1.0 : 0.0;
                    double trans = lerpd(0.68, 0.10, clampd(midVein + isPet, 0.0, 1.0));
                    Vec3 base;
                    if (isMaple) {
                        Vec3 deepRed = {0.42, 0.08, 0.05};
                        Vec3 brightRed = {0.78, 0.16, 0.06};
                        Vec3 amber = {0.88, 0.42, 0.08};
                        base = (rId < 0.55) ? (deepRed * (1.0 - rId / 0.55) + brightRed * (rId / 0.55))
                                            : (brightRed * (1.0 - (rId - 0.55) / 0.45) + amber * ((rId - 0.55) / 0.45));
                        base = base * (1.0 - 0.48 * isPet) + Vec3{0.32, 0.14, 0.10} * (0.48 * isPet);
                    } else {
                        Vec3 gold = {0.84, 0.66, 0.12};
                        Vec3 brightGold = {0.96, 0.79, 0.18};
                        Vec3 warmLime = {0.68, 0.72, 0.18};
                        base = (rId < 0.4) ? (warmLime * (1.0 - rId / 0.4) + gold * (rId / 0.4))
                                           : (gold * (1.0 - (rId - 0.4) / 0.6) + brightGold * ((rId - 0.4) / 0.6));
                        base = base * (1.0 - 0.50 * isPet) + Vec3{0.42, 0.40, 0.16} * (0.50 * isPet);
                    }
                    double rim = std::pow(1.0 - std::max(0.0, dot(nW, viewD)), 2.6) * 0.12;
                    Vec3 sunTint = isMaple ? Vec3{1.05, 0.48, 0.12} : Vec3{1.08, 0.92, 0.25};
                    double light = (0.26 + 0.86 * wrap) * (0.30 + 0.70 * ao);
                    col = base * light + sunTint * (back * trans * (0.32 + 0.68 * ao)) + Vec3{0.9, 0.9, 0.95} * rim;
                }
                // 简易 ACES 近似映射，避免高光爆死
                auto tone = [](double x) {
                    x = std::max(0.0, x);
                    return std::pow(clampd((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14), 0.0, 1.0), 1.0 / 2.2);
                };
                size_t o = pix * 3;
                img.rgb[o + 0] = toU8(tone(col.x));
                img.rgb[o + 1] = toU8(tone(col.y));
                img.rgb[o + 2] = toU8(tone(col.z));
            }
        }
    }
}

// 查找距树冠外侧最近、叶片密集且靠近相机水平面的微距取景点
Vec3 findGoodMacroTarget(const Mesh& trunk, const Mesh& leaves, double minZ, double maxZ) {
    Vec3 best = {1.0, 0.0, (minZ + maxZ) * 0.5};
    double bestScore = -1e9;
    for (size_t i = 0; i < leaves.verts.size(); i += 173) {
        const Vec3& p = leaves.verts[i].p;
        if (p.z < minZ || p.z > maxZ) continue;
        // 挑外缘 (+X, -Y) 前侧受光枝梢，方便 0.5m 微距直接看清细枝→叶柄→立体叶片！
        double rHor = std::hypot(p.x, p.y);
        double score = rHor * 1.4 + p.x * 0.6 - std::fabs(p.y) * 0.25;
        if (score > bestScore) {
            bestScore = score;
            best = p;
        }
    }
    (void)trunk;
    return best;
}

void renderAuditViews(const std::string& outDir, const std::string& prefix,
                      const Mesh& trunk, const Mesh& leaves, const LeafAudit& audit, bool isMaple) {
    Vec3 center = (audit.bboxMin + audit.bboxMax) * 0.5;
    double h = audit.bboxMax.z - audit.bboxMin.z;
    Vec3 sunDir = normalize({0.75, 0.55, 0.62});
    Vec3 backSun = normalize({-0.65, -0.70, 0.45});
    Vec3 skyTop = {0.42, 0.62, 0.88}, skyBot = {0.86, 0.89, 0.92};
    Vec3 clayTop = {0.26, 0.28, 0.31}, clayBot = {0.16, 0.17, 0.19};

    auto saveView = [&](const std::string& name, const RenderCam& cam, bool clay, const Vec3& sun) {
        SoftImage img(960, 540);
        if (clay) img.clearGradient(clayTop, clayBot);
        else img.clearGradient(skyTop, skyBot);
        rasterizeMesh(img, trunk, cam, false, clay, isMaple, sun);
        rasterizeMesh(img, leaves, cam, true, clay, isMaple, sun);
        img.savePPM(outDir + "/" + prefix + "_" + name + ".ppm");
    };

    // 1. 全树无材质白模（检验树干分叉、云团层次、透气窗）
    double fullDist = h * 1.62;
    saveView("clay_full", {{fullDist, -fullDist * 0.35, center.z * 0.95}, center, {0, 0, 1}, 38.0}, true, sunDir);
    // 2. 全树彩色正侧
    saveView("color_full", {{fullDist, -fullDist * 0.35, center.z * 0.95}, center, {0, 0, 1}, 38.0}, false, sunDir);
    // 3. 0.5m 微距（彩图 + 白模），死死盯住细枝→叶柄→实体叶片衔接！
    Vec3 mTgt = findGoodMacroTarget(trunk, leaves, audit.bboxMin.z + h * 0.45, audit.bboxMin.z + h * 0.78);
    Vec3 mOut = normalize({mTgt.x, mTgt.y, 0.18});
    Vec3 mEye = mTgt + mOut * 0.52 + Vec3{0.0, 0.0, 0.08};
    saveView("macro_05m_clay", {mEye, mTgt, {0, 0, 1}, 42.0}, true, sunDir);
    saveView("macro_05m_color", {mEye, mTgt, {0, 0, 1}, 42.0}, false, backSun);
    // 4. 90° 侧看厚度与弧度 + 逆光叶脉透射
    Vec3 sideDir = normalize({-mOut.y, mOut.x, 0.0});
    saveView("side_90", {mTgt + sideDir * 0.48 + Vec3{0, 0, 0.02}, mTgt, {0, 0, 1}, 40.0}, false, backSun);
    // 5. 俯视 360 剪影（确认无十字星四分体，保留透气窗露出主枝）
    saveView("topdown", {{0.2, -0.35, audit.bboxMax.z + h * 1.35}, {0, 0, center.z * 1.05}, {0, 1, 0}, 42.0}, false, sunDir);
    // 6. 树底仰视（确认内膛 AO 层次与苍劲分叉剪影）
    saveView("underlook", {{1.15, -0.85, 0.95}, {0, 0, audit.bboxMin.z + h * 0.72}, {0, 0, 1}, 62.0}, false, backSun);
}

void writeAuditJson(std::ofstream& fj, const std::string& name, const Mesh& trunk, const Mesh& leaves,
                    const LeafAudit& a, bool isLast) {
    fj << std::fixed << std::setprecision(6);
    fj << "    \"" << name << "\": {\n"
       << "      \"trunkMesh\": \"" << trunk.name << "\",\n"
       << "      \"leafMesh\": \"" << leaves.name << "\",\n"
       << "      \"trunkVerts\": " << trunk.verts.size() << ",\n"
       << "      \"trunkTris\": " << trunk.triCount() << ",\n"
       << "      \"leafVerts\": " << leaves.verts.size() << ",\n"
       << "      \"leafTris\": " << leaves.triCount() << ",\n"
       << "      \"leafCount\": " << a.leafCount << ",\n"
       << "      \"petioleCount\": " << a.petioleCount << ",\n"
       << "      \"clumpCount\": " << a.clumpCount << ",\n"
       << "      \"maxPetioleGapM\": " << a.maxPetioleGapM << ",\n"
       << "      \"avgPetioleGapM\": " << a.avgPetioleGapM << ",\n"
       << "      \"minTwigTipRadiusM\": " << a.minTwigTipRadiusM << ",\n"
       << "      \"maxTwigTipRadiusM\": " << a.maxTwigTipRadiusM << ",\n"
       << "      \"avgTwigTipRadiusM\": " << a.avgTwigTipRadiusM << ",\n"
       << "      \"vcolAlphaAll255\": " << (a.vcolAlphaAll255 ? "true" : "false") << ",\n"
       << "      \"vcolGMin\": " << int(a.vcolGMin) << ",\n"
       << "      \"vcolGMax\": " << int(a.vcolGMax) << ",\n"
       << "      \"vcolGMean\": " << a.vcolGMean << ",\n"
       << "      \"vcolBTrunkBaseMax\": " << int(a.vcolBTrunkBaseMax) << ",\n"
       << "      \"uv0InBounds\": " << (a.uv0InBounds ? "true" : "false") << ",\n"
       << "      \"degenCount\": " << a.degenCount << ",\n"
       << "      \"meshBoundsHeightM\": " << (a.bboxMax.z - a.bboxMin.z) << ",\n"
       << "      \"bboxMinM\": [" << a.bboxMin.x << ", " << a.bboxMin.y << ", " << a.bboxMin.z << "],\n"
       << "      \"bboxMaxM\": [" << a.bboxMax.x << ", " << a.bboxMax.y << ", " << a.bboxMax.z << "]\n"
       << "    }" << (isLast ? "\n" : ",\n");
}

} // namespace

int main(int argc, char** argv) {
    std::string outDir = (argc > 1) ? argv[1] : "/Users/muniao/Code/SAO/Unreal/Aincrad/Art/People/RealTrees_R8";
    std::string prevDir = (argc > 2) ? argv[2] : (outDir + "/preview");
    mkdir(outDir.c_str(), 0755);
    mkdir(prevDir.c_str(), 0755);

    struct SpeciesEntry {
        const char* name;
        void (*builder)(Mesh&, Mesh&, LeafAudit&);
        Mesh trunk;
        Mesh leaves;
        LeafAudit audit;
    };
    std::vector<SpeciesEntry> entries;
    entries.reserve(7);
    auto addSpecies = [&](const char* n, void (*fn)(Mesh&, Mesh&, LeafAudit&)) {
        SpeciesEntry e;
        e.name = n;
        e.builder = fn;
        entries.push_back(std::move(e));
    };
    addSpecies("Maple",     buildHeroMaple);
    addSpecies("Ginkgo",    buildHeroGinkgo);
    addSpecies("Broadleaf", buildHeroBroadleaf);
    addSpecies("Sakura",    buildHeroSakura);
    addSpecies("Golden",    buildHeroGolden);
    addSpecies("Conifer",   buildHeroConifer);
    addSpecies("Shrub",     buildHeroShrub);

    // 导出 OBJ（对照阅读）+ glTF 2.0（无损进 UE 5.9 Interchange）
    auto exportPair = [&](const Mesh& tr, const Mesh& lf) {
        writeObj(tr, outDir + "/" + tr.name + ".obj");
        writeObj(lf, outDir + "/" + lf.name + ".obj");
        writeGltf(tr, outDir + "/" + tr.name + ".gltf", tr.name + ".bin", outDir + "/" + tr.name + ".bin");
        writeGltf(lf, outDir + "/" + lf.name + ".gltf", lf.name + ".bin", outDir + "/" + lf.name + ".bin");
    };

    for (auto& e : entries) {
        e.builder(e.trunk, e.leaves, e.audit);
        // 低矮灌木总高约 1.5m，根基锁死检查阈值取 0.22m；乔木保持 0.85m
        double baseZ = (std::strcmp(e.name, "Shrub") == 0) ? 0.22 : 0.85;
        finalizeAudit(e.trunk, e.leaves, e.audit, baseZ);
        exportPair(e.trunk, e.leaves);
    }

    // 写量化审计报告 JSON
    std::ofstream fj(outDir + "/R8_HeroTrees_meta.json");
    fj << "{\n"
       << "  \"format\": \"SAO_R8_HERO_TREES_V2\",\n"
       << "  \"coordinateSpace\": \"OBJ=Z-up meters; glTF=Y-up meters (right-handed)\",\n"
       << "  \"vertexColorContract\": {\"R\": \"leaf_id\", \"G\": \"clump_ao\", \"B\": \"wind_weight_root_locked\", \"A\": \"constant_255_reserved_for_nanite_voxels\"},\n"
       << "  \"uv0Contract\": {\"petioleBase\": [0.5, 0.0], \"leafTip\": [0.5, 1.0], \"edgesU\": [0.0, 1.0]},\n"
       << "  \"trees\": {\n";
    for (size_t i = 0; i < entries.size(); ++i) {
        writeAuditJson(fj, entries[i].name, entries[i].trunk, entries[i].leaves, entries[i].audit, i + 1 == entries.size());
    }
    fj << "  }\n}\n";
    fj.close();

    // 离线自审渲染（仅保留 Maple/Ginkgo 快速校验，节省耗时）
    renderAuditViews(prevDir, "maple", entries[0].trunk, entries[0].leaves, entries[0].audit, true);
    renderAuditViews(prevDir, "ginkgo", entries[1].trunk, entries[1].leaves, entries[1].audit, false);

    // 打印断言结果
    auto printAndAssert = [](const char* label, const Mesh& tr, const Mesh& lf, const LeafAudit& a) -> bool {
        bool ok = true;
        double hM = a.bboxMax.z - a.bboxMin.z;
        std::printf("[R8 %s] trunkTris=%u, leafTris=%u, leaves=%u, clumps=%d, heightM=%.4f, degen=%u\n",
                    label, tr.triCount(), lf.triCount(), a.leafCount, a.clumpCount, hM, a.degenCount);
        std::printf("  maxPetioleGap=%.5fm, avgPetioleGap=%.5fm | twigTipR=[%.5f..%.5f] avg=%.5f\n",
                    a.maxPetioleGapM, a.avgPetioleGapM, a.minTwigTipRadiusM, a.maxTwigTipRadiusM, a.avgTwigTipRadiusM);
        std::printf("  vcolA==255:%s | vcolG=[%u..%u] mean=%.1f | trunkBaseBMax=%u | uv0InBounds:%s\n",
                    a.vcolAlphaAll255 ? "PASS" : "FAIL", a.vcolGMin, a.vcolGMax, a.vcolGMean,
                    a.vcolBTrunkBaseMax, a.uv0InBounds ? "PASS" : "FAIL");
        if (a.maxPetioleGapM > 0.008) { std::printf("  FAIL: maxPetioleGapM > 0.008\n"); ok = false; }
        if (a.maxTwigTipRadiusM > 0.004) { std::printf("  FAIL: maxTwigTipRadiusM > 0.004\n"); ok = false; }
        if (!a.vcolAlphaAll255) { std::printf("  FAIL: vcolA != 255\n"); ok = false; }
        if (a.vcolBTrunkBaseMax > 0) { std::printf("  FAIL: trunkBaseBMax > 0\n"); ok = false; }
        if (!a.uv0InBounds) { std::printf("  FAIL: uv0 out of bounds\n"); ok = false; }
        if (a.degenCount > 0) { std::printf("  FAIL: degenCount=%u > 0\n", a.degenCount); ok = false; }
        return ok;
    };

    bool allOk = true;
    for (const auto& e : entries) {
        allOk = printAndAssert(e.name, e.trunk, e.leaves, e.audit) && allOk;
    }
    return allOk ? 0 : 1;
}
