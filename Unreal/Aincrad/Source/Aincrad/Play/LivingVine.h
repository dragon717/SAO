#pragma once
// 3D 贴岩藤蔓、力学攀附爬山虎与生长魔法核心头文件（纯 C++17，零 UE 与外部依赖）。
// 之所以保持纯头文件并兼容 RealTrees.bin 的 36B "RTR1" 顶点契约，是为了让离线烘焙器
// （Vines.bin / Vines_R8）、无头单元测试、Mac 与 VisionOS 运行时及 WorldMagicPlay
// 共享同一套生物力学模型与 3D 实体叶几何，杜绝双端表现分叉或 VisionOS 头文件污染。
//
// R8 核心升级（落实 Goriely & Neukirch 2006 / Luft-Hedera / 悬链线 / 全不透明 3D 实体叶）：
// 1) Goriely & Neukirch 临界直径定律：粗柱（D >> D_max）抑制等距螺旋，改沿纵槽/棱角垂直蜿蜒；
//    细铁架/细杆（D <= D_max）允许按 cos(alpha) = D / D_max 陡直螺旋缠绕。
// 2) Luft/Hedera 四力合成 + 11 点高斯核 {1,2,4,7,9,10,9,7,4,2,1} 平滑，杜绝折角与悬空飞刺；
//    防 Z-Fighting 全部在几何生成期按半径分级沿外法线偏置（严禁材质 PDO）。
// 3) 双曲余弦悬链线藤桥求解器 y = a * cosh(x / a) - a，配合 2.20m 门洞净空约束。
// 4) 废弃扁圆贴片卡片，全面升级为全不透明 3D 实体心形/三裂爬山虎叶（拱弧 + 微波浪缘 +
//    立体中脉脊 + 真实 3D 弧形叶柄直插母茎节点）。
// 5) VineVertexR8 支持归一化局部 UV0∈[0,1] 与 VertexColor.RGB 编码（A 恒为 255，严禁占 Alpha！）。

#include "../Spatial/Space.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <vector>

namespace ain::flora {

// 与 RealTrees.bin ("RTR1") 严格一致的 36 字节顶点结构，确保可直接挂入 M_RealTree 零新增材质。
struct VineVertex {
    float x, y, z;       // 局部米制坐标（Z 向上）
    float nx, ny, nz;    // 单位法线（藤茎=平滑 Bishop 圆管外法线；叶片=微弧中脉拱面法线）
    float u, v;          // T_RealCanopy 4x2 图集安全 UV（严格落在各自合法子格内）
    uint32_t flags;      // 严格 0 = 木质藤茎（采样 (3,0)），1 = 3D 实体爬山虎叶（采样 (2,1)/(3,1)）
};
static_assert(sizeof(VineVertex) == 36, "VineVertex 必须与 RTR1 契约严格对齐 36 字节");

// R8 英雄实体藤蔓顶点结构（Stem 与 Leaves 物理拆离导出，兼容 Mac HISM 与未来 Nanite Voxels）。
// 之所以把 Alpha 固定写 255、仅使用 RGB 编码语义，是因为 UE 5.7+ Nanite Voxels 会静默覆写
// VertexColor.A 存储体素法线分布；提前守住契约可避免未来迁移时风权/色偏数据被无声破坏。
struct VineVertexR8 {
    float x, y, z;       // 米制坐标（Z 向上）
    float nx, ny, nz;    // 单位法线
    float u, v;          // 叶片：归一化局部 UV0 ∈ [0,1]（柄基 (0.5,0.0)，叶尖 (0.5,1.0)）；藤茎：柱面 UV
    uint8_t r, g, b, a;  // R=成簇老化/秋绯 ID，G=贴壁/内层叠压 AO，B=风场柔性权重（贴壁老茎=0），A=恒 255
    uint8_t isLeaf;      // 0 = 木质藤茎/嫩须，1 = 3D 实体爬山虎叶/叶柄
};

// T_RealCanopy (4096x2048, 4x2 网格) 冻结安全 UV 子格边界。
// 之所以留出 0.002/0.004 内缩，是为了防止双线性滤波和 Mipmap 跨格渗出黑边或邻格杂色。
struct VineUVRect {
    float u0, v0, u1, v1;
};

inline constexpr VineUVRect kVineBarkUV{0.752f, 0.008f, 0.998f, 0.492f};      // (3,0) 无缝纵裂老树皮
inline constexpr VineUVRect kVineIvyGreenUV{0.503f, 0.506f, 0.747f, 0.992f};  // (2,1) 翠绿爬山虎叶簇
inline constexpr VineUVRect kVineIvyAutumnUV{0.753f, 0.506f, 0.997f, 0.992f}; // (3,1) 秋绯爬山虎叶簇

inline bool isInVineUVRect(float u, float v, const VineUVRect& r, float eps = 1e-5f) {
    return std::isfinite(u) && std::isfinite(v) &&
           u >= r.u0 - eps && u <= r.u1 + eps &&
           v >= r.v0 - eps && v <= r.v1 + eps;
}

inline bool isLegalVineUV(float u, float v, uint32_t flags) {
    if (flags == 0u) return isInVineUVRect(u, v, kVineBarkUV);
    if (flags == 1u) {
        return isInVineUVRect(u, v, kVineIvyGreenUV) || isInVineUVRect(u, v, kVineIvyAutumnUV);
    }
    return false;
}

// ============================================================================
// R8 三大生物力学定律纯数学工具（零 UE 依赖，供运行期/烘焙器/单测统一调用）
// ============================================================================

// Goriely & Neukirch (2006) 弹性杆缠绕临界直径判定：
// 当支撑圆柱直径 D <= D_max 时，主动缠绕藤可借固有曲率产生稳定螺旋上升角 cos(alpha) = D / D_max；
// 一旦 D > D_max（如粗石柱 D=30~50cm 或大树干），法向摩擦力不足以克服自重，缠绕失稳，必须切换为不定根纵槽吸附。
inline bool canTwineAroundDiameter(double supportDiameterM, double maxTwineDiameterM = 0.08) {
    return supportDiameterM > 1e-4 && supportDiameterM <= maxTwineDiameterM;
}

inline double twiningElevationAngleRad(double supportDiameterM, double maxTwineDiameterM = 0.08) {
    if (maxTwineDiameterM <= 1e-6) return ain::pi * 0.5;
    const double ratio = std::clamp(supportDiameterM / maxTwineDiameterM, 0.0, 1.0);
    return std::acos(ratio);
}

// 对应螺旋螺距 P = 2 * pi * R * tan(alpha)
inline double twiningPitchM(double supportDiameterM, double maxTwineDiameterM = 0.08) {
    if (!canTwineAroundDiameter(supportDiameterM, maxTwineDiameterM)) return 1e9;
    const double alpha = twiningElevationAngleRad(supportDiameterM, maxTwineDiameterM);
    const double R = supportDiameterM * 0.5;
    return 2.0 * ain::pi * R * std::tan(std::min(alpha, 1.48));
}

// Thomas Luft IvyGen / Hedera 11 点高斯平滑核：{1, 2, 4, 7, 9, 10, 9, 7, 4, 2, 1}（权重总和 = 56）。
inline constexpr std::array<double, 11> kHederaGaussKernel11{
    1.0, 2.0, 4.0, 7.0, 9.0, 10.0, 9.0, 7.0, 4.0, 2.0, 1.0
};

// 对 3D 折线做 11 点高斯平滑（首尾端点锚定不动，防止根部与末梢脱离锚点）。
inline void smoothPolylineHedera11(std::vector<ain::V>& pts, int passes = 1) {
    const size_t n = pts.size();
    if (n < 3) return;
    std::vector<ain::V> tmp(n);
    for (int pass = 0; pass < passes; ++pass) {
        tmp[0] = pts[0];
        tmp[n - 1] = pts[n - 1];
        for (size_t i = 1; i + 1 < n; ++i) {
            ain::V acc{0.0, 0.0, 0.0};
            double wsum = 0.0;
            for (int k = -5; k <= 5; ++k) {
                const int idx = std::clamp(int(i) + k, 0, int(n) - 1);
                const double w = kHederaGaussKernel11[size_t(k + 5)];
                acc = acc + pts[size_t(idx)] * w;
                wsum += w;
            }
            tmp[i] = acc * (1.0 / wsum);
        }
        pts.swap(tmp);
    }
}

// 悬链线求解结果：y(x) = a * cosh(x / a) - a，跨度 W、松弛比 r = L / W > 1。
struct CatenaryParams {
    double a = 1.0;        // 悬链线参数（决定曲率与端头张力倾角）
    double sag = 0.0;      // 跨中垂度 s = a * (cosh(W / (2a)) - 1)
    double arcLength = 0.0;// 真实曲线弧长 L = 2a * sinh(W / (2a))
};

// 通过二分法求解 sinh(u)/u = slackRatio（u = W / (2a)），保证双支撑点间自然重力垂曲物理精确。
inline CatenaryParams solveCatenary(double spanW, double slackRatio) {
    CatenaryParams out;
    const double W = std::max(1e-4, spanW);
    const double r = std::max(1.0005, slackRatio);
    double lo = 1e-4, hi = 12.0;
    while (std::sinh(hi) / hi < r && hi < 24.0) hi *= 1.5;
    for (int it = 0; it < 64; ++it) {
        const double mid = 0.5 * (lo + hi);
        const double val = std::sinh(mid) / mid;
        if (val < r) lo = mid;
        else hi = mid;
    }
    const double u = 0.5 * (lo + hi);
    out.a = W / (2.0 * u);
    out.sag = out.a * (std::cosh(u) - 1.0);
    out.arcLength = 2.0 * out.a * std::sinh(u);
    return out;
}

// 采样双锚点间支持不等高落差的悬链线桥接点（局部在端点水平基线下方沿 -Z 下垂，含极微横向侧风偏摆）。
inline std::vector<ain::V> sampleCatenaryBridge(
    const ain::V& pA,
    const ain::V& pB,
    double slackRatio,
    int segments,
    double lateralBow = 0.0) {
    const int segs = std::max(4, segments);
    std::vector<ain::V> pts;
    pts.reserve(size_t(segs) + 1);
    const ain::V diff = pB - pA;
    const double horizW = std::max(0.05, std::hypot(diff.x, diff.y));
    const CatenaryParams cp = solveCatenary(horizW, slackRatio);
    const ain::V lat = ain::unit(ain::cross({diff.x, diff.y, 0.0}, {0.0, 0.0, 1.0}));
    const double halfW = horizW * 0.5;
    const double u = halfW / cp.a;
    const double endDrop = cp.a * (std::cosh(u) - 1.0);

    for (int i = 0; i <= segs; ++i) {
        const double t = double(i) / double(segs);
        const double x = (t - 0.5) * horizW;
        // 以两端点为 y=0 基准：跨中下垂 s，两端严格回到 0，避免悬链线与端锚错位！
        const double localY = (cp.a * std::cosh(x / cp.a) - cp.a) - endDrop;
        ain::V base = pA * (1.0 - t) + pB * t;
        base.z += localY; // localY <= 0，在跨中最低
        base = base + lat * (lateralBow * std::sin(t * ain::pi));
        pts.push_back(base);
    }
    return pts;
}

// 藤蔓基因参数：落实四力合成权重、临界直径、分级几何偏置与叶序参数。
struct VineGenome {
    uint64_t seed = 1001u;
    double ageYears = 12.0;          // 自然藤龄（年），与 magicGrowth 共同驱动藤长/分叉/叶片展开
    double magicGrowth = 0.0;        // 生长魔法注入势能（>=0），1 点势能等效额外 3 年生长力
    double goldenAngle = 2.3999632;  // 137.5077° 黄金角叶序，打破僵硬左右对称
    double gravDroop = 0.65;         // 重力垂悬强度 [0,1]
    double leafScale = 1.0;          // 爬山虎实体叶缩放倍率
    double autumnMix = 0.25;         // 秋绯叶 (3,1) 成簇混排占比 [0,1]
    double clingDist = 0.025;        // 主藤贴面微抬净距（米），几何期分级偏置防 Z-Fighting（严禁 PDO）

    // Luft / Hedera 四力合成权重（V_growth = wP*V_primary + wR*V_random + wA*V_adhesion + wG*V_gravity）
    double wPrimary = 0.72;
    double wRandom = 0.24;
    double wAdhesion = 0.85;
    double wGravity = 0.22;
    double maxFloatLength = 0.70;    // 超过此悬空自由长度后重力压制主方向触发自然脱附
    double maxTwineDiameter = 0.08;  // Goriely & Neukirch 临界缠绕直径（米）：粗柱严禁螺旋！

    // 可调生态扩展参数，赋予默认值以保持简洁构造与跨模块兼容。
    double maxLength = 12.0;         // 单株成熟主藤最大攀爬总长（米）
    double stemRadius = 0.032;       // 主藤成熟基部截面半径（米）
    double droopLength = 4.5;        // 悬挑或到达边缘后的最大垂帘长度（米）
    double leafSpacing = 0.22;       // 沿藤茎叶节点基础间距（米）
    double branchSpacing = 1.05;     // 主藤侧枝萌发间隔（米）
    double clingBias = 0.62;         // 贴面攀爬横向蜿蜒曲折度（粗柱下自动收束防等距螺旋）
    double lightBiasWeight = 0.28;   // 向光/向施法点偏转权重
    double maxAttachDist = 0.55;     // 超过此表面距离即判定脱离岩体，转入重力垂悬
    double stepSize = 0.22;          // 攀爬积分步长（米）
    int maxBranchDepth = 2;          // 分叉深度：0=主藤，1=二级侧藤，2=三级细藤
    int maxTotalBranches = 28;       // 单株总侧藤上限
    int barkRadialSegs = 6;          // 主藤圆管截面边数（二级/三级自动递减）
    bool allowEdgeHang = true;       // 遇到悬挑边缘或离开表面时自动转入垂藤帘
    bool leafBaseAtHighV = true;     // RTR1 图集叶柄默认在底端 v1、叶尖在顶端 v0
    bool forceHangAfterCling = false;// 若为 true，主藤到达 clingStopRatio 后主动脱离垂悬
    double clingStopRatio = 0.75;    // 主动垂悬起始比例（例如拱腹垂帘）
    bool useSolid3DLeaf = true;      // 启用全不透明 3D 实体心形/三裂爬山虎叶 + 真实叶柄
};

// 运行期轻量藤蔓状态：全 POD 风格零指针，便于 Session::history 直接值拷贝实现 8 键时溯完美复原。
struct VineState {
    uint32_t vineId = 0u;
    VineGenome genome{};
    ain::V rootPos{};
    ain::V initialDir{0.0, 0.0, 1.0};
    ain::V lightBias{0.0, 0.0, 1.0};
    double currentLengthM = 0.0;
    double vitality = 1.0;
};

// 表面查询返回值：支持任意地形高度场、石拱桥、巨石拱门、瀑布绝壁、浮空岛底缘与八角石柱。
struct SurfaceSample {
    ain::V pos{};
    ain::V normal{0.0, 0.0, 1.0};
    bool valid = false;
    bool overhang = false; // 为 true 时藤蔓立即脱离表面进入优雅重力垂悬
    double dist = 0.0;     // 查询点到表面的距离（米）
};

using SurfaceQuery = std::function<SurfaceSample(const ain::V& p)>;

// 生成结果网格与自检统计信息。
struct VineMesh {
    std::vector<VineVertex> verts;
    std::vector<uint32_t> indices;

    struct Stats {
        double mainStemLength = 0.0;
        double totalStemLength = 0.0;
        uint32_t branchCount = 0;        // 不含主藤的二级/三级侧藤数量
        uint32_t leafClusterCount = 0;   // 实体爬山虎叶片总数
        uint32_t greenLeafCount = 0;
        uint32_t autumnLeafCount = 0;
        uint32_t clingingVertCount = 0;  // 贴岩段藤茎顶点数
        uint32_t hangingVertCount = 0;   // 垂悬段藤茎顶点数
        double maxClingError = 0.0;      // 贴岩藤茎顶点相对表面附着点的最大法向贴合误差（米）
        double maxCenterClingError = 0.0;// 贴岩藤茎中心点相对表面的最大距离误差（米）
        double maxPetioleGap = 0.0;      // 叶片叶柄基点到母茎中心线的最大间隙（米）
        uint32_t degenerateTriCount = 0;
    } stats{};

    void append(const VineMesh& other) {
        const uint32_t base = uint32_t(verts.size());
        verts.insert(verts.end(), other.verts.begin(), other.verts.end());
        indices.reserve(indices.size() + other.indices.size());
        for (uint32_t idx : other.indices) indices.push_back(base + idx);
        stats.mainStemLength += other.stats.mainStemLength;
        stats.totalStemLength += other.stats.totalStemLength;
        stats.branchCount += other.stats.branchCount;
        stats.leafClusterCount += other.stats.leafClusterCount;
        stats.greenLeafCount += other.stats.greenLeafCount;
        stats.autumnLeafCount += other.stats.autumnLeafCount;
        stats.clingingVertCount += other.stats.clingingVertCount;
        stats.hangingVertCount += other.stats.hangingVertCount;
        stats.maxClingError = std::max(stats.maxClingError, other.stats.maxClingError);
        stats.maxCenterClingError = std::max(stats.maxCenterClingError, other.stats.maxCenterClingError);
        stats.maxPetioleGap = std::max(stats.maxPetioleGap, other.stats.maxPetioleGap);
        stats.degenerateTriCount += other.stats.degenerateTriCount;
    }
};

// R8 拆离双网格容器（Stem / Leaves 物理独立，适配 Mac HISM 与未来 Nanite Voxels）。
struct VineMeshR8 {
    std::vector<VineVertexR8> stemVerts;
    std::vector<uint32_t> stemIndices;
    std::vector<VineVertexR8> leafVerts;
    std::vector<uint32_t> leafIndices;

    struct Stats {
        uint32_t stemCount = 0;
        uint32_t leafCount = 0;
        uint32_t petioleCount = 0;
        uint32_t degenerateTriCount = 0;
        double maxStemGap = 0.0;     // 贴附主藤中心到石面的最大偏置（排除桥接与悬垂）
        double maxPetioleGap = 0.0;  // 叶柄基点到母茎节点的距离上限（必须 <= 0.008m）
    } stats{};
};

// 内部确定性伪随机数（SplitMix64），确保跨端、多帧与生长前缀完全稳定可复现。
namespace vine_detail {

struct Rng {
    uint64_t s;
    explicit Rng(uint64_t seed) : s(seed ? seed : 0x9E3779B97F4A7C15ULL) {}
    uint64_t nextU64() {
        uint64_t z = (s += 0x9E3779B97F4A7C15ULL);
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
        return z ^ (z >> 31);
    }
    double u01() { return double(nextU64() >> 11) * (1.0 / 9007199254740992.0); }
    double range(double a, double b) { return a + (b - a) * u01(); }
};

inline uint64_t mixSeed(uint64_t a, uint64_t b, uint64_t c = 0u) {
    uint64_t x = a ^ (b * 0x9E3779B97F4A7C15ULL) ^ (c * 0xBF58476D1CE4E5B9ULL);
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ULL;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBULL;
    return x ^ (x >> 31);
}

inline double smoothstep01(double t) {
    t = std::clamp(t, 0.0, 1.0);
    return t * t * (3.0 - 2.0 * t);
}

inline uint8_t toU8(double v) {
    return uint8_t(std::clamp(int(std::lround(v * 255.0)), 0, 255));
}

inline ain::V projectOntoPlane(const ain::V& v, const ain::V& n) {
    return v - n * ain::dot(v, n);
}

// 将弧长折返到合法树皮子格 UV 区间内，避免 shader 侧使用 frac()/ddx() 触发锯齿。
inline float wrapUV(double s, double period, float lo, float hi) {
    double p = std::fmod(s / std::max(1e-4, period), 2.0);
    if (p < 0.0) p += 2.0;
    double tri = (p <= 1.0) ? p : (2.0 - p);
    return float(double(lo) + (double(hi) - double(lo)) * tri);
}

// 通用非退化三角校验写入（支持任意顶点数组与索引数组）。
template <typename VertT>
inline bool pushTriCheckedGeneric(
    const std::vector<VertT>& verts,
    std::vector<uint32_t>& indices,
    uint32_t& degCount,
    uint32_t i0, uint32_t i1, uint32_t i2,
    double minArea2 = 1e-9) {
    const auto& a = verts[i0];
    const auto& b = verts[i1];
    const auto& c = verts[i2];
    const ain::V ab{double(b.x - a.x), double(b.y - a.y), double(b.z - a.z)};
    const ain::V ac{double(c.x - a.x), double(c.y - a.y), double(c.z - a.z)};
    const double area2 = ain::length(ain::cross(ab, ac));
    if (!std::isfinite(area2) || area2 <= minArea2) {
        degCount++;
        return false;
    }
    indices.push_back(i0);
    indices.push_back(i1);
    indices.push_back(i2);
    return true;
}

inline bool pushTriChecked(VineMesh& mesh, uint32_t i0, uint32_t i1, uint32_t i2) {
    return pushTriCheckedGeneric(mesh.verts, mesh.indices, mesh.stats.degenerateTriCount,
                                 i0, i1, i2, 1e-8);
}

inline VineVertex makeVert(const ain::V& pos, const ain::V& norm, float u, float v, uint32_t flags) {
    ain::V n = ain::unit(norm);
    if (ain::length(n) < 0.5) n = {0.0, 0.0, 1.0};
    return {float(pos.x), float(pos.y), float(pos.z),
            float(n.x), float(n.y), float(n.z),
            u, v, flags};
}

inline VineVertexR8 makeVertR8(
    const ain::V& pos, const ain::V& norm, float u, float v,
    double colR, double colG, double colB, uint8_t isLeaf) {
    ain::V n = ain::unit(norm);
    if (ain::length(n) < 0.5) n = {0.0, 0.0, 1.0};
    // 严格锁定 A = 255，防止 UE 5.7+ Nanite Voxels 覆写 Alpha 丢失数据！
    return {float(pos.x), float(pos.y), float(pos.z),
            float(n.x), float(n.y), float(n.z),
            u, v,
            toU8(colR), toU8(colG), toU8(colB), 255u,
            isLeaf};
}

// 爬山虎（Parthenocissus tricuspidata / Hedera helix）经典饱满心形三裂轮廓函数：
// 输入归一化叶轴进度 vNorm ∈ [0, 1]（0=叶柄基凹，1=顶裂尖），返回左右半宽比例（0..0.62）。
// 之所以采用宽阔圆润的心形基耳 + 三处饱满掌裂峰（左右侧裂 + 顶裂）而非尖瘦菱形，
// 是为了让 0.5m~0.8m 微距特写下的叶片轮廓一眼可辨为真实爬山虎叶。
inline double ivyLeafHalfWidth(double vNorm, double lobeSharpness = 0.0) {
    const double t = std::clamp(vNorm, 0.0, 1.0);
    // 心形宽肩基础包络：基部迅速展开至饱满圆耳，中段宽厚，前段柔和收尖
    const double rise = std::pow(std::sin(std::min(1.0, t / 0.34) * ain::pi * 0.5), 0.48);
    const double fall = std::pow(std::max(0.0, 1.0 - std::pow(std::max(0.0, (t - 0.24) / 0.76), 1.35)), 0.78);
    const double baseHeart = 0.56 * rise * fall;
    // 左右主侧裂圆肩（位于 t=0.40 附近，避免凹腰掐成领结形！）
    const double latLobe = 0.14 * std::exp(-std::pow((t - 0.39) / 0.15, 2.0)) * (0.92 + 0.35 * lobeSharpness);
    // 顶裂处轻柔弧过渡（无深锯齿死腰）
    const double shoulderNotch = -0.045 * std::exp(-std::pow((t - 0.62) / 0.08, 2.0));
    const double gentleWave = 0.022 * std::sin(t * 15.0 + lobeSharpness * 2.8) * std::sin(t * ain::pi);
    return std::max(0.018, (baseHeart + latLobe + shoulderNotch + gentleWave));
}

struct Node {
    ain::V pos{};       // 已包含分级法向偏移的中心位置
    ain::V surfPos{};   // 原始表面附着点（仅 hanging == false 时有效）
    ain::V normal{};    // 表面外法线（垂悬段为朝外的参考横向法线）
    ain::V tangent{};   // 前进切向
    double arc = 0.0;   // 本枝累计弧长（米）
    double radius = 0.01;
    bool hanging = false;
};

// 沿着真实 3D 表面以 Luft/Hedera 四力合成 + 11 点高斯平滑追踪藤枝。
// 之所以先收集原始步进再做切向平滑并重新投影贴面，是为了既彻底消除生硬折角，
// 又不因平滑缩径而穿入凸石棱角或悬空脱离凹槽。
inline std::vector<Node> traceBranch(
    const VineGenome& g,
    const SurfaceQuery& query,
    const ain::V& startPos,
    const ain::V& startDir,
    const ain::V& startNormal,
    const ain::V& lightBias,
    double targetLen,
    double baseRadius,
    int depth,
    uint64_t branchSeed,
    bool startHanging,
    double clingLimitLen) {
    std::vector<Node> nodes;
    if (targetLen <= 0.02) return nodes;

    const double ds = std::clamp(g.stepSize * (depth == 0 ? 1.0 : 0.88), 0.06, 0.45);
    const int maxSteps = std::max(1, int(std::ceil(targetLen / ds)));
    nodes.reserve(size_t(maxSteps) + 2);

    // 确定性双频相位：不用逐步随机游走，确保藤蔓随生长魔法拉长时旧段坐标 100% 稳定零抖动！
    Rng rng(branchSeed);
    const double ph1 = rng.range(0.0, 2.0 * ain::pi);
    const double ph2 = rng.range(0.0, 2.0 * ain::pi);
    const double freq1 = rng.range(0.55, 1.05);
    const double freq2 = rng.range(1.65, 2.75);
    const double windYaw = rng.range(0.0, 2.0 * ain::pi);
    const ain::V hangSwayDir = ain::unit({std::cos(windYaw), std::sin(windYaw), 0.0});
    const ain::V lightDir = (ain::length(lightBias) > 1e-6) ? ain::unit(lightBias) : ain::V{0.0, 0.0, 1.0};

    Node cur;
    cur.hanging = startHanging;
    if (!startHanging && query) {
        SurfaceSample s0 = query(startPos);
        const double d0 = (s0.dist > 0.0) ? s0.dist : ain::length(startPos - s0.pos);
        if (s0.valid && !s0.overhang && d0 <= std::max(g.maxAttachDist, g.clingDist * 6.0)) {
            cur.surfPos = s0.pos;
            cur.normal = ain::unit(s0.normal);
            if (ain::length(cur.normal) < 0.5) cur.normal = {0.0, 0.0, 1.0};
            cur.pos = s0.pos + cur.normal * g.clingDist;
        } else {
            cur.hanging = true;
            cur.pos = startPos;
            cur.surfPos = startPos;
            cur.normal = (ain::length(startNormal) > 0.5) ? ain::unit(startNormal) : ain::V{1.0, 0.0, 0.0};
        }
    } else {
        cur.pos = startPos;
        cur.surfPos = startPos;
        cur.normal = (ain::length(startNormal) > 0.5) ? ain::unit(startNormal) : ain::V{1.0, 0.0, 0.0};
    }

    ain::V initT = startDir;
    if (!cur.hanging) {
        initT = projectOntoPlane(initT, cur.normal);
        if (ain::length(initT) < 1e-4) {
            initT = projectOntoPlane({0.0, 0.0, 1.0}, cur.normal);
            if (ain::length(initT) < 1e-4) initT = projectOntoPlane({1.0, 0.0, 0.0}, cur.normal);
        }
    }
    cur.tangent = ain::unit(initT);
    cur.arc = 0.0;
    cur.radius = baseRadius;
    nodes.push_back(cur);

    double arc = 0.0;
    double hangArc = startHanging ? 0.0 : -1.0;
    double floatArc = 0.0;
    const double hangBudget = std::max(0.15, g.droopLength * (depth == 0 ? 1.0 : (depth == 1 ? 0.72 : 0.45)));

    for (int step = 0; step < maxSteps && arc < targetLen - 1e-5; ++step) {
        const double segLen = std::min(ds, targetLen - arc);
        Node next;
        next.arc = arc + segLen;

        bool doHang = cur.hanging;
        if (!doHang && g.forceHangAfterCling && arc >= clingLimitLen) doHang = true;

        if (!doHang && query) {
            // 四力合成预测下一步：主方向 + 确定性有机扰动 + 表面吸附 + 重力
            const ain::V side0 = ain::unit(ain::cross(cur.normal, cur.tangent));
            const double randWave = (std::sin(next.arc * freq1 + ph1) * 0.65 +
                                     std::sin(next.arc * freq2 + ph2) * 0.35) * g.clingBias;
            const ain::V vPrimary = cur.tangent;
            const ain::V vRandom = side0 * randWave;
            const ain::V vAdhesion = cur.normal * (-0.35);
            const ain::V vGravity{0.0, 0.0, -1.0};
            const ain::V vGrowth = ain::unit(
                vPrimary * g.wPrimary +
                vRandom * g.wRandom +
                vAdhesion * (g.wAdhesion * 0.25) +
                vGravity * (g.wGravity * 0.10) +
                projectOntoPlane(lightDir, cur.normal) * (g.lightBiasWeight * 0.14));
            const ain::V tryPos = cur.pos + vGrowth * segLen;
            SurfaceSample s = query(tryPos);
            const double dSurf = (s.dist > 0.0) ? s.dist : ain::length(tryPos - s.pos);
            const bool canCling = s.valid && !s.overhang && dSurf <= g.maxAttachDist;

            if (canCling) {
                floatArc = 0.0;
                ain::V n = ain::unit(s.normal);
                if (ain::length(n) < 0.5) n = cur.normal;
                next.hanging = false;
                next.surfPos = s.pos;
                next.normal = n;
                next.pos = s.pos + n * g.clingDist;

                ain::V move = next.pos - cur.pos;
                if (ain::length(move) < 1e-5) move = projectOntoPlane(cur.tangent, n);
                ain::V dirT = ain::unit(projectOntoPlane(move, n));
                if (ain::length(dirT) < 1e-4) dirT = ain::unit(projectOntoPlane(cur.tangent, n));
                if (ain::length(dirT) < 1e-4) dirT = cur.tangent;

                // 保持与初始主方向连续，避免无端折返
                ain::V steered = projectOntoPlane(dirT * 0.72 + cur.tangent * 0.28 + vRandom * (0.28 * g.wRandom), n);
                next.tangent = (ain::length(steered) > 1e-4) ? ain::unit(steered) : dirT;
            } else if (g.allowEdgeHang) {
                floatArc += segLen;
                if (floatArc >= std::max(0.05, g.maxFloatLength * 0.25)) doHang = true;
                else doHang = true; // 离开表面即平滑转入悬垂曲线
            } else {
                break;
            }
        } else if (!query && g.allowEdgeHang) {
            doHang = true;
        }

        if (doHang) {
            if (hangArc < 0.0) hangArc = 0.0;
            if (hangArc >= hangBudget) break;
            next.hanging = true;
            // 从脱附点平滑转入重力方向，消除生硬 90° 死折。
            const double blend = smoothstep01(hangArc / 0.85);
            const double dropWeight = (0.45 + 0.55 * std::clamp(g.gravDroop, 0.0, 1.0)) * (0.35 + 0.65 * blend);
            const double sway = (std::sin(next.arc * 1.15 + ph1) * 0.70 +
                                 std::sin(next.arc * 2.35 + ph2) * 0.30) * 0.10;
            const ain::V down{0.0, 0.0, -1.0};
            const ain::V desired = ain::unit(cur.tangent * (1.0 - dropWeight * 0.55) +
                                             down * (dropWeight * 1.65) +
                                             hangSwayDir * sway);
            next.pos = cur.pos + desired * segLen;
            next.surfPos = next.pos;
            next.tangent = desired;
            ain::V refN = projectOntoPlane(cur.normal, desired);
            next.normal = (ain::length(refN) > 1e-4) ? ain::unit(refN) : hangSwayDir;
            hangArc += segLen;
        }

        const double remain = std::max(0.0, targetLen - next.arc);
        const double tipTaper = smoothstep01(remain / std::max(0.35, targetLen * 0.42));
        const double lenScale = std::pow(std::clamp(targetLen / std::max(0.5, g.maxLength), 0.18, 1.25), 0.32);
        next.radius = std::max(0.0035, baseRadius * lenScale * (0.20 + 0.80 * tipTaper));

        nodes.push_back(next);
        cur = next;
        arc = next.arc;
    }

    // 11 点 Hedera 高斯核平滑（仅对非挂起点且有表面查询时重贴附，保持零浮点偏移误差）
    if (nodes.size() >= 4) {
        std::vector<ain::V> pts(nodes.size());
        for (size_t i = 0; i < nodes.size(); ++i) pts[i] = nodes[i].pos;
        smoothPolylineHedera11(pts, 1);
        for (size_t i = 1; i + 1 < nodes.size(); ++i) {
            if (!nodes[i].hanging && query) {
                SurfaceSample sp = query(pts[i]);
                if (sp.valid && !sp.overhang && sp.dist <= g.maxAttachDist) {
                    nodes[i].surfPos = sp.pos;
                    nodes[i].normal = ain::unit(sp.normal);
                    nodes[i].pos = sp.pos + nodes[i].normal * g.clingDist;
                }
            } else if (nodes[i].hanging) {
                nodes[i].pos = pts[i];
                nodes[i].surfPos = pts[i];
            }
        }
        // 更新平滑后弧长与切向
        double sAcc = 0.0;
        nodes[0].arc = 0.0;
        for (size_t i = 1; i < nodes.size(); ++i) {
            const ain::V d = nodes[i].pos - nodes[i - 1].pos;
            const double len = ain::length(d);
            sAcc += len;
            nodes[i].arc = sAcc;
            if (len > 1e-6) {
                ain::V tg = d * (1.0 / len);
                if (!nodes[i].hanging) {
                    ain::V p = projectOntoPlane(tg, nodes[i].normal);
                    if (ain::length(p) > 1e-4) tg = ain::unit(p);
                }
                nodes[i].tangent = tg;
            }
        }
        nodes[0].tangent = nodes[1].tangent;
    }

    if (!nodes.empty()) {
        const double lenScale = std::pow(std::clamp(targetLen / std::max(0.5, g.maxLength), 0.18, 1.25), 0.32);
        nodes[0].radius = std::max(0.005, baseRadius * lenScale * 1.15);
    }
    return nodes;
}

// 网格化藤茎圆管（Bishop 平行传输框架 + 贴面扁椭圆防穿模 + (3,0) 无缝折返树皮 UV）。
inline void buildStemTube(
    VineMesh& mesh,
    const std::vector<Node>& nodes,
    int radialSegs,
    double barkPeriodM,
    double clingDist) {
    if (nodes.size() < 2) return;
    radialSegs = std::clamp(radialSegs, 4, 10);
    const int ringCols = radialSegs + 1;
    const uint32_t baseV = uint32_t(mesh.verts.size());

    ain::V prevRight{};
    for (size_t i = 0; i < nodes.size(); ++i) {
        const auto& nd = nodes[i];
        ain::V tang = ain::unit(nd.tangent);
        if (ain::length(tang) < 0.5) tang = {0.0, 0.0, 1.0};

        ain::V right, upRef;
        if (!nd.hanging) {
            upRef = ain::unit(projectOntoPlane(nd.normal, tang));
            if (ain::length(upRef) < 0.5) upRef = ain::unit(nd.normal);
            right = ain::unit(ain::cross(tang, upRef));
            if (ain::length(right) < 0.5) right = {1.0, 0.0, 0.0};
            upRef = ain::unit(ain::cross(right, tang));
        } else {
            if (i == 0) {
                ain::V ref = (std::abs(tang.z) < 0.9) ? ain::V{0.0, 0.0, 1.0} : ain::V{1.0, 0.0, 0.0};
                right = ain::unit(ain::cross(ref, tang));
            } else {
                ain::V proj = projectOntoPlane(prevRight, tang);
                right = (ain::length(proj) > 1e-4) ? ain::unit(proj) : prevRight;
            }
            upRef = ain::unit(ain::cross(right, tang));
        }
        prevRight = right;

        // 贴岩段将圆管中心相对附着面抬起，使木质老茎背面微咬石缝不穿模、不悬空。
        const double maxRadClamped = nd.hanging ? nd.radius : std::min(nd.radius, 0.048);
        const double centerLift = nd.hanging ? 0.0 : std::max(0.0, maxRadClamped * 0.58 - clingDist * 0.20);
        const ain::V tubeCenter = nd.hanging ? nd.pos : (nd.pos + nd.normal * centerLift);
        const float vv = wrapUV(nd.arc, barkPeriodM, kVineBarkUV.v0, kVineBarkUV.v1);

        for (int j = 0; j <= radialSegs; ++j) {
            const double uf = double(j) / double(radialSegs);
            const double ang = uf * 2.0 * ain::pi;
            const double ca = std::cos(ang), sa = std::sin(ang);
            const double rx = nd.hanging ? maxRadClamped : maxRadClamped * 1.12;
            const double ry = nd.hanging ? maxRadClamped : maxRadClamped * 0.62;
            const ain::V vPos = tubeCenter + right * (ca * rx) + upRef * (sa * ry);
            const ain::V vNorm = ain::unit(right * (ca / std::max(1e-4, rx)) + upRef * (sa / std::max(1e-4, ry)));
            const float uu = wrapUV(uf, 0.5, kVineBarkUV.u0, kVineBarkUV.u1);

            mesh.verts.push_back(makeVert(vPos, vNorm, uu, vv, 0u));

            if (!nd.hanging) {
                mesh.stats.clingingVertCount++;
                const double surfOff = std::abs(ain::dot(vPos - nd.surfPos, nd.normal));
                mesh.stats.maxClingError = std::max(mesh.stats.maxClingError, surfOff);
            } else {
                mesh.stats.hangingVertCount++;
            }
        }
        if (!nd.hanging) {
            mesh.stats.maxCenterClingError = std::max(mesh.stats.maxCenterClingError,
                                                      ain::length(nd.pos - nd.surfPos));
        }
    }

    for (size_t i = 0; i + 1 < nodes.size(); ++i) {
        const uint32_t row0 = baseV + uint32_t(i) * uint32_t(ringCols);
        const uint32_t row1 = baseV + uint32_t(i + 1) * uint32_t(ringCols);
        for (int j = 0; j < radialSegs; ++j) {
            const uint32_t a = row0 + uint32_t(j);
            const uint32_t b = row0 + uint32_t(j + 1);
            const uint32_t c = row1 + uint32_t(j + 1);
            const uint32_t d = row1 + uint32_t(j);
            pushTriChecked(mesh, a, b, c);
            pushTriChecked(mesh, a, c, d);
        }
    }
}

inline Node sampleNodeAtArc(const std::vector<Node>& nodes, double s) {
    if (nodes.empty()) return {};
    if (s <= nodes.front().arc) return nodes.front();
    if (s >= nodes.back().arc) return nodes.back();
    for (size_t i = 1; i < nodes.size(); ++i) {
        if (s <= nodes[i].arc) {
            const auto& a = nodes[i - 1];
            const auto& b = nodes[i];
            const double span = std::max(1e-6, b.arc - a.arc);
            const double t = (s - a.arc) / span;
            Node out;
            out.pos = a.pos * (1.0 - t) + b.pos * t;
            out.surfPos = a.surfPos * (1.0 - t) + b.surfPos * t;
            out.normal = ain::unit(a.normal * (1.0 - t) + b.normal * t);
            out.tangent = ain::unit(a.tangent * (1.0 - t) + b.tangent * t);
            out.arc = s;
            out.radius = a.radius * (1.0 - t) + b.radius * t;
            out.hanging = (t < 0.5) ? a.hanging : b.hanging;
            return out;
        }
    }
    return nodes.back();
}

// ----------------------------------------------------------------------------
// 3D 实体爬山虎叶 + 真实弧形叶柄（同时提供 R8 独立高精版 与 RTR1 兼容轻量化版）
// ----------------------------------------------------------------------------

// 在 R8 双网格中添加一根从 stemNode 严格直插叶片柄基 bladeBase 的 3D 实体弧形叶柄（三角柱/四角柱）。
inline void addPetioleR8(
    std::vector<VineVertexR8>& verts,
    std::vector<uint32_t>& indices,
    uint32_t& degCount,
    const ain::V& stemAnchor,
    const ain::V& bladeBase,
    const ain::V& outNorm,
    double radiusBase,
    double colR, double colG, double colB,
    uint8_t isLeaf) {
    const ain::V d = bladeBase - stemAnchor;
    const double len = ain::length(d);
    if (len < 1e-4) return;
    const ain::V fwd = d * (1.0 / len);
    ain::V side = ain::unit(ain::cross(fwd, outNorm));
    if (ain::length(side) < 0.2) side = ain::unit(ain::cross(fwd, {0.0, 0.0, 1.0}));
    if (ain::length(side) < 0.2) side = {1.0, 0.0, 0.0};
    const ain::V upN = ain::unit(ain::cross(side, fwd));

    constexpr int segs = 2;
    constexpr int sides = 4;
    const uint32_t baseV = uint32_t(verts.size());
    for (int s = 0; s <= segs; ++s) {
        const double t = double(s) / double(segs);
        // 叶柄呈微拱弧向叶面外翘，防止死直牙签感
        const ain::V c = stemAnchor * (1.0 - t) + bladeBase * t + upN * (std::sin(t * ain::pi) * len * 0.16);
        const double r = radiusBase * (1.0 - 0.35 * t);
        for (int j = 0; j < sides; ++j) {
            const double ang = double(j) * 2.0 * ain::pi / double(sides);
            const ain::V radial = side * std::cos(ang) + upN * std::sin(ang);
            verts.push_back(makeVertR8(
                c + radial * r, radial,
                0.5f, float(t * 0.08),
                colR, colG * 0.85, colB, isLeaf));
        }
    }
    for (int s = 0; s < segs; ++s) {
        const uint32_t r0 = baseV + uint32_t(s * sides);
        const uint32_t r1 = baseV + uint32_t((s + 1) * sides);
        for (int j = 0; j < sides; ++j) {
            const uint32_t jn = uint32_t((j + 1) % sides);
            pushTriCheckedGeneric(verts, indices, degCount, r0 + uint32_t(j), r0 + jn, r1 + jn, 1e-10);
            pushTriCheckedGeneric(verts, indices, degCount, r0 + uint32_t(j), r1 + jn, r1 + uint32_t(j), 1e-10);
        }
    }
}

// 在 R8 叶片网格中构建单片全不透明 3D 实体心形/三裂爬山虎叶（24~36 tris，含拱弧、微波浪缘、
// 立体中脉脊、柔和法线与真实 3D 叶柄直插 stemAnchor；UV0 ∈ [0,1]，柄基 (0.5,0.0) / 叶尖 (0.5,1.0)）。
inline void addSolidIvyLeafR8(
    VineMeshR8& out,
    const ain::V& stemAnchor,
    const ain::V& tipDir,
    const ain::V& outNorm,
    double width,
    double length,
    double petioleLen,
    double archLift,
    double waveAmp,
    double lobeSharpness,
    double colR,
    double colAO,
    double windWeightBase,
    double windWeightTip) {
    const ain::V f = ain::unit(tipDir);
    ain::V n = ain::unit(outNorm);
    ain::V r = ain::unit(ain::cross(f, n));
    if (ain::length(r) < 1e-4) r = ain::unit(ain::cross(f, {0.0, 0.0, 1.0}));
    if (ain::length(r) < 1e-4) r = {1.0, 0.0, 0.0};
    n = ain::unit(ain::cross(r, f));

    // 叶柄终点即叶片基部，严密直插母茎中心 stemAnchor，零悬浮零间隙！
    const ain::V bladeBase = stemAnchor + f * (petioleLen * 0.55) + n * (petioleLen * 0.82);
    const double petRad = std::clamp(std::min(width, length) * 0.022, 0.0014, 0.0042);
    addPetioleR8(out.leafVerts, out.leafIndices, out.stats.degenerateTriCount,
                 stemAnchor, bladeBase, n, petRad, colR * 0.55, colAO * 0.72, windWeightBase, 1u);
    out.stats.petioleCount++;

    // 7 行（柄基→心耳→宽腹→侧裂峰→浅凹→近尖→叶尖）× 5 列（左缘→左腹→中脉→右腹→右缘）
    // 之所以加密到 7 行，是为了让 0.8m 微距下的心形圆耳与三裂掌肩呈丝滑曲线而非菱形折边。
    constexpr int rows = 7;
    constexpr int cols = 5;
    static constexpr double kVCoords[rows] = {0.02, 0.15, 0.30, 0.46, 0.64, 0.82, 1.00};
    static constexpr double kUFrac[cols] = {-1.0, -0.5, 0.0, 0.5, 1.0};

    // 预先计算全部顶点位置与柔和几何法线（融合拱弧曲率与中脉微微下凹的立体肉感）
    ain::V gridPos[rows][cols];
    float gridU[rows][cols];
    float gridV[rows][cols];
    double gridAO[rows][cols];
    double gridWind[rows][cols];

    const double maxHW = std::max(0.01, width);
    for (int iy = 0; iy < rows; ++iy) {
        const double vNorm = kVCoords[iy];
        // 心形叶基两耳略向后包绕叶柄端点，使柄基连接极具真实植物学解剖感
        const double earPullBack = (iy == 0) ? -0.05 * length : 0.0;
        const double hw = ivyLeafHalfWidth(vNorm, lobeSharpness) * maxHW;
        // 纵向拱弧：近柄抬起、叶尖自然下垂
        const double archZ = archLift * std::sin(vNorm * ain::pi * 0.88) - archLift * 0.38 * vNorm * vNorm;
        for (int ix = 0; ix < cols; ++ix) {
            const double xf = kUFrac[ix]; // [-1, 1]
            const double absX = std::abs(xf);
            const double sideX = xf * hw;
            const double backEar = (iy == 0 && absX > 0.25) ? earPullBack * absX : 0.0;
            // 中脉脊微凹/两侧叶肉微微鼓起，叶缘叠加柔和波浪起伏
            const double veinGroove = -archLift * 0.24 * (1.0 - absX) * (1.0 - 0.5 * vNorm);
            const double wingLift = archLift * 0.32 * absX * (1.0 - 0.35 * absX);
            const double edgeWave = waveAmp * absX * std::sin(vNorm * 10.5 + xf * 2.2);
            const double zOff = archZ + veinGroove + wingLift + edgeWave;

            gridPos[iy][ix] = bladeBase + f * (vNorm * length + backEar) + r * sideX + n * zOff;
            // 归一化局部 UV0 ∈ [0,1]：柄基 (0.5, 0.0)，叶尖 (0.5, 1.0)
            gridU[iy][ix] = float(std::clamp(0.5 + xf * (hw / std::max(1e-4, maxHW * 0.92)), 0.02, 0.98));
            gridV[iy][ix] = float(std::clamp(vNorm, 0.0, 1.0));
            // 叶片内柄端略暗、叶外缘微亮，叠加母团块传进来的贴壁/内层 AO
            gridAO[iy][ix] = std::clamp(colAO * (0.76 + 0.24 * (0.45 * vNorm + 0.55 * absX)), 0.14, 1.0);
            gridWind[iy][ix] = std::clamp(windWeightBase + (windWeightTip - windWeightBase) * vNorm, 0.0, 1.0);
        }
    }

    const uint32_t baseV = uint32_t(out.leafVerts.size());
    for (int iy = 0; iy < rows; ++iy) {
        for (int ix = 0; ix < cols; ++ix) {
            const ain::V dU = gridPos[iy][std::min(cols - 1, ix + 1)] - gridPos[iy][std::max(0, ix - 1)];
            const ain::V dV = gridPos[std::min(rows - 1, iy + 1)][ix] - gridPos[std::max(0, iy - 1)][ix];
            ain::V ln = ain::unit(ain::cross(dV, dU));
            if (ain::dot(ln, n) < 0.0) ln = ln * -1.0;
            if (ain::length(ln) < 0.2) ln = n;
            // 融合平滑朝外拱法线与微面法线，避免硬折纸三角反光
            const ain::V smoothN = ain::unit(ln * 0.52 + n * 0.48);
            out.leafVerts.push_back(makeVertR8(
                gridPos[iy][ix], smoothN, gridU[iy][ix], gridV[iy][ix],
                colR, gridAO[iy][ix], gridWind[iy][ix], 1u));
        }
    }

    for (int iy = 0; iy + 1 < rows; ++iy) {
        for (int ix = 0; ix + 1 < cols; ++ix) {
            const uint32_t i00 = baseV + uint32_t(iy * cols + ix);
            const uint32_t i10 = baseV + uint32_t(iy * cols + ix + 1);
            const uint32_t i01 = baseV + uint32_t((iy + 1) * cols + ix);
            const uint32_t i11 = baseV + uint32_t((iy + 1) * cols + ix + 1);
            pushTriCheckedGeneric(out.leafVerts, out.leafIndices, out.stats.degenerateTriCount, i00, i10, i11, 1e-10);
            pushTriCheckedGeneric(out.leafVerts, out.leafIndices, out.stats.degenerateTriCount, i00, i11, i01, 1e-10);
        }
    }
    out.stats.leafCount++;
}

// 兼容 RTR1 的 3D 实体心形/三裂爬山虎叶（替代旧版 6 顶点方形贴片，用于 bake_vines.cpp Vines.bin 与单测）。
// 仅用 10 顶点 / 10 三角面即可画出真正有尖裂心形轮廓 + 拱弧 + 中脉脊 + 叶柄连接的立体叶，
// 既彻底告别方片圆印章，又控制全图 Vines.bin 体积轻盈高速。
inline void addSolidIvyLeafRTR1(
    VineMesh& mesh,
    const ain::V& stemAnchor,
    const ain::V& tipDir,
    const ain::V& outNorm,
    double width,
    double length,
    double archLift,
    double wingCurl,
    bool autumn,
    bool baseAtHighV,
    bool flipU) {
    const ain::V f = ain::unit(tipDir);
    ain::V n = ain::unit(outNorm);
    ain::V r = ain::unit(ain::cross(f, n));
    if (ain::length(r) < 1e-4) r = ain::unit(ain::cross(f, {0.0, 0.0, 1.0}));
    if (ain::length(r) < 1e-4) r = {1.0, 0.0, 0.0};
    n = ain::unit(ain::cross(r, f));

    const VineUVRect& uvRect = autumn ? kVineIvyAutumnUV : kVineIvyGreenUV;
    auto mapU = [&](double frac) -> float {
        const double fClamped = std::clamp(frac, 0.02, 0.98);
        const double u = flipU ? (1.0 - fClamped) : fClamped;
        return float(uvRect.u0 + (uvRect.u1 - uvRect.u0) * u);
    };
    auto mapV = [&](double vNorm) -> float {
        const double vClamped = std::clamp(vNorm, 0.0, 1.0);
        const double t = baseAtHighV ? (1.0 - vClamped) : vClamped;
        return float(uvRect.v0 + (uvRect.v1 - uvRect.v0) * t);
    };

    const ain::V shadeNorm = ain::unit(n * 0.80 + ain::V{0.0, 0.0, 1.0} * 0.20);
    const ain::V bladeBase = stemAnchor + f * (length * 0.05) + n * (archLift * 0.28);
    // 顶点 0: 叶柄根（严密咬合母茎 stemAnchor）
    // 顶点 1..2: 基部心形左右耳; 3: 下中脉; 4..5: 侧裂外尖; 6: 中脉峰; 7..8: 上收腰; 9: 叶尖
    const double hw1 = width * 0.34;
    const double hw2 = width * 0.56;
    const double hw3 = width * 0.24;

    const ain::V p0 = stemAnchor;
    const ain::V p1 = bladeBase + f * (length * 0.14) - r * hw1 + n * (archLift * 0.25 - wingCurl * 0.45);
    const ain::V p2 = bladeBase + f * (length * 0.14) + r * hw1 + n * (archLift * 0.25 - wingCurl * 0.45);
    const ain::V p3 = bladeBase + f * (length * 0.26) + n * (archLift * 0.12);
    const ain::V p4 = bladeBase + f * (length * 0.48) - r * hw2 + n * (archLift * 0.82 - wingCurl * 0.85);
    const ain::V p5 = bladeBase + f * (length * 0.48) + r * hw2 + n * (archLift * 0.82 - wingCurl * 0.85);
    const ain::V p6 = bladeBase + f * (length * 0.58) + n * (archLift * 0.52);
    const ain::V p7 = bladeBase + f * (length * 0.78) - r * hw3 + n * (archLift * 0.65 - wingCurl * 0.60);
    const ain::V p8 = bladeBase + f * (length * 0.78) + r * hw3 + n * (archLift * 0.65 - wingCurl * 0.60);
    const ain::V p9 = bladeBase + f * (length * 1.00) + n * (archLift * 0.18 - wingCurl * 0.50);

    const uint32_t b = uint32_t(mesh.verts.size());
    mesh.verts.push_back(makeVert(p0, shadeNorm, mapU(0.50), mapV(0.02), 1u));
    mesh.verts.push_back(makeVert(p1, ain::unit(shadeNorm - r * 0.20), mapU(0.18), mapV(0.18), 1u));
    mesh.verts.push_back(makeVert(p2, ain::unit(shadeNorm + r * 0.20), mapU(0.82), mapV(0.18), 1u));
    mesh.verts.push_back(makeVert(p3, shadeNorm, mapU(0.50), mapV(0.28), 1u));
    mesh.verts.push_back(makeVert(p4, ain::unit(shadeNorm - r * 0.26), mapU(0.04), mapV(0.48), 1u));
    mesh.verts.push_back(makeVert(p5, ain::unit(shadeNorm + r * 0.26), mapU(0.96), mapV(0.48), 1u));
    mesh.verts.push_back(makeVert(p6, shadeNorm, mapU(0.50), mapV(0.58), 1u));
    mesh.verts.push_back(makeVert(p7, ain::unit(shadeNorm - r * 0.16), mapU(0.26), mapV(0.78), 1u));
    mesh.verts.push_back(makeVert(p8, ain::unit(shadeNorm + r * 0.16), mapU(0.74), mapV(0.78), 1u));
    mesh.verts.push_back(makeVert(p9, shadeNorm, mapU(0.50), mapV(0.98), 1u));

    pushTriChecked(mesh, b + 0, b + 3, b + 1);
    pushTriChecked(mesh, b + 0, b + 2, b + 3);
    pushTriChecked(mesh, b + 1, b + 3, b + 4);
    pushTriChecked(mesh, b + 3, b + 6, b + 4);
    pushTriChecked(mesh, b + 3, b + 2, b + 5);
    pushTriChecked(mesh, b + 3, b + 5, b + 6);
    pushTriChecked(mesh, b + 4, b + 6, b + 7);
    pushTriChecked(mesh, b + 6, b + 5, b + 8);
    pushTriChecked(mesh, b + 6, b + 9, b + 7);
    pushTriChecked(mesh, b + 6, b + 8, b + 9);

    mesh.stats.leafClusterCount++;
    if (autumn) mesh.stats.autumnLeafCount++;
    else mesh.stats.greenLeafCount++;
}

// 兼容旧接口名称：内部已直接路由到 3D 实体心形三裂爬山虎叶（彻底消灭方形平面贴片！）。
inline void addCurvedLeafCard(
    VineMesh& mesh,
    const ain::V& petiolePos,
    const ain::V& tipDir,
    const ain::V& outNorm,
    double width,
    double length,
    double archLift,
    double wingCurl,
    bool autumn,
    bool baseAtHighV,
    bool flipU) {
    addSolidIvyLeafRTR1(mesh, petiolePos, tipDir, outNorm,
                       width, length, archLift, wingCurl, autumn, baseAtHighV, flipU);
}

// 沿单条藤枝按二列对生/互生叠瓦叶序铺设 3D 实体爬山虎叶（基部老叶大而深→嫩尖小而翠）。
inline void populateLeavesAlongBranch(
    VineMesh& mesh,
    const VineGenome& g,
    const std::vector<Node>& nodes,
    int depth,
    uint64_t branchSeed,
    double autumnPatchBias) {
    if (nodes.size() < 2) return;
    const double totalArc = nodes.back().arc;
    const double spacing = std::max(0.08, g.leafSpacing * (depth == 0 ? 1.0 : (depth == 1 ? 0.84 : 0.72)));
    const double startArc = (depth == 0) ? 0.14 : 0.08;
    if (totalArc <= startArc + 0.02) return;

    int slot = 0;
    auto emitLeafAt = [&](double s, int curSlot, bool isTipCap) {
        const Node nd = sampleNodeAtArc(nodes, s);
        Rng slotRng(mixSeed(branchSeed, uint64_t(curSlot + 1), uint64_t(depth + (isTipCap ? 509 : 101))));

        // 年龄/位置渐变：老茎基部成熟大叶 → 中段中叶 → 嫩尖小叶优雅收小。
        const double progress = std::clamp(s / std::max(0.1, totalArc), 0.0, 1.0);
        const double sizeTaper = isTipCap ? 0.56 : (1.06 - 0.44 * smoothstep01(progress));
        const double baseSize = (depth == 0 ? 0.44 : (depth == 1 ? 0.36 : 0.28)) *
                                std::max(0.18, g.leafScale) *
                                sizeTaper *
                                slotRng.range(0.84, 1.18);

        const double phi = double(curSlot) * g.goldenAngle + slotRng.range(-0.28, 0.28);
        const bool flipU = (curSlot & 1) != 0;

        // 成簇秋绯/翠绿斑驳过渡（低频沿弧长波纹），杜绝红绿椒盐碎点。
        const double patchWave = 0.5 + 0.5 * std::sin(s * 0.55 + autumnPatchBias * 6.2831853);
        const double autumnProb = std::clamp(g.autumnMix * (0.35 + 1.25 * patchWave), 0.0, 1.0);
        const bool autumn = slotRng.u01() < autumnProb;

        if (!nd.hanging) {
            const ain::V n = ain::unit(nd.normal);
            ain::V t = ain::unit(projectOntoPlane(nd.tangent, n));
            if (ain::length(t) < 1e-4) t = ain::unit(nd.tangent);
            const ain::V side = ain::unit(ain::cross(n, t));

            // 二列互生叠瓦：叶片从茎节点严格出发（petioleGap=0），叶面分级抬升 1.2~3.5cm 防 Z-Fighting。
            const double sideSign = (curSlot & 1) ? 1.0 : -1.0;
            const double yawSpread = isTipCap ? 0.06 : (0.55 + 0.42 * std::abs(std::sin(phi))) * sideSign;
            const ain::V leafDirBase = ain::unit(
                t * (isTipCap ? 0.94 : (0.50 + 0.22 * std::cos(phi))) +
                side * yawSpread +
                n * slotRng.range(0.16, 0.34));
            const ain::V leafNorm = ain::unit(n * 0.88 + leafDirBase * 0.24);
            const double shingleLift = 0.012 + 0.023 * double(curSlot % 4) / 3.0;
            const ain::V anchor = nd.pos + n * std::min(shingleLift, nd.radius + 0.018);
            mesh.stats.maxPetioleGap = std::max(mesh.stats.maxPetioleGap, ain::length(anchor - nd.pos));

            addSolidIvyLeafRTR1(mesh, anchor, leafDirBase, leafNorm,
                               baseSize * 1.06, baseSize * 1.18,
                               baseSize * 0.16, baseSize * 0.09,
                               autumn, g.leafBaseAtHighV, flipU);
        } else {
            const ain::V tang = ain::unit(nd.tangent);
            ain::V uAxis = ain::unit(ain::cross(tang, {0.0, 0.0, 1.0}));
            if (ain::length(uAxis) < 1e-4) uAxis = ain::unit(ain::cross(tang, {1.0, 0.0, 0.0}));
            const ain::V vAxis = ain::unit(ain::cross(tang, uAxis));
            const ain::V radial = ain::unit(uAxis * std::cos(phi) + vAxis * std::sin(phi));

            const ain::V leafDir = ain::unit(tang * (isTipCap ? 0.94 : 0.68) + radial * (isTipCap ? 0.34 : 0.72));
            const ain::V leafNorm = ain::unit(radial * 0.84 + ain::V{0.0, 0.0, 0.30});
            const ain::V anchor = nd.pos;
            addSolidIvyLeafRTR1(mesh, anchor, leafDir, leafNorm,
                               baseSize * 0.94, baseSize * 1.18,
                               baseSize * 0.13, baseSize * 0.08,
                               autumn, g.leafBaseAtHighV, flipU);
            if (!isTipCap && (curSlot & 1) == 0 && depth <= 1) {
                const double phi2 = phi + 2.05;
                const ain::V rad2 = ain::unit(uAxis * std::cos(phi2) + vAxis * std::sin(phi2));
                const ain::V dir2 = ain::unit(tang * 0.64 + rad2 * 0.76);
                const ain::V norm2 = ain::unit(rad2 * 0.84 + ain::V{0.0, 0.0, 0.28});
                addSolidIvyLeafRTR1(mesh, anchor, dir2, norm2,
                                   baseSize * 0.76, baseSize * 0.98,
                                   baseSize * 0.11, baseSize * 0.07,
                                   autumn, g.leafBaseAtHighV, !flipU);
            }
        }
    };

    double lastS = -1.0;
    for (double s = startArc; s <= totalArc - 0.02; s += spacing, ++slot) {
        emitLeafAt(s, slot, false);
        lastS = s;
    }
    if (totalArc > startArc + 0.08 && (lastS < 0.0 || totalArc - lastS > 0.05)) {
        emitLeafAt(totalArc - 0.02, slot, true);
    }
}

} // namespace vine_detail

inline double effectiveVineAge(const VineGenome& g) {
    return std::max(0.0, g.ageYears + std::max(0.0, g.magicGrowth) * 3.0);
}

inline double computeVineTargetLength(const VineGenome& g) {
    const double effAge = effectiveVineAge(g);
    if (effAge <= 0.01) return 0.0;
    const double capLen = std::max(0.2, g.maxLength + (g.allowEdgeHang ? g.droopLength : 0.0));
    return capLen * (1.0 - std::exp(-effAge * 0.145));
}

inline void applyVineGrowthMagic(VineState& state, double strength, const ain::V& lightBias = {0.0, 0.0, 1.0}) {
    const double s = std::max(0.0, strength);
    state.genome.magicGrowth = std::clamp(state.genome.magicGrowth + s, 0.0, 24.0);
    state.genome.ageYears = std::clamp(state.genome.ageYears + s * 1.5, 0.0, 120.0);
    if (ain::length(lightBias) > 1e-6) {
        const double blend = std::clamp(0.25 + s * 0.15, 0.0, 0.75);
        state.lightBias = ain::unit(state.lightBias * (1.0 - blend) + ain::unit(lightBias) * blend);
    }
    state.vitality = std::clamp(state.vitality + s * 0.1, 0.0, 3.0);
    state.currentLengthM = computeVineTargetLength(state.genome);
}

inline void applyVineTimeMagic(VineState& state, double deltaYears) {
    if (deltaYears >= 0.0) {
        state.genome.ageYears = std::clamp(state.genome.ageYears + deltaYears, 0.0, 120.0);
    } else {
        double rem = -deltaYears;
        if (state.genome.ageYears >= rem) {
            state.genome.ageYears -= rem;
        } else {
            rem -= state.genome.ageYears;
            state.genome.ageYears = 0.0;
            const double mgDec = rem / 3.0;
            state.genome.magicGrowth = std::max(0.0, state.genome.magicGrowth - mgDec);
        }
    }
    state.currentLengthM = computeVineTargetLength(state.genome);
}

// 从 VineState + 任意表面查询回调构建完整 3D 爬山虎藤蔓网格（RTR1 兼容，已升级 3D 实体心形三裂叶）。
inline VineMesh generateVineMesh(const VineState& state, const SurfaceQuery& query) {
    VineMesh mesh;
    const VineGenome& g = state.genome;
    const double targetMainLen = computeVineTargetLength(g);
    if (targetMainLen <= 0.05) return mesh;

    const double effAge = effectiveVineAge(g);
    const double ageThick = 0.55 + 0.45 * vine_detail::smoothstep01(effAge / 24.0);
    const double mainBaseR = std::max(0.008, g.stemRadius * ageThick);
    const double clingLimit = g.maxLength * std::clamp(g.clingStopRatio, 0.15, 1.0);

    vine_detail::Rng rootRng(g.seed);
    const double autumnPatchBias = rootRng.u01();
    int totalBranchesEmitted = 0;

    std::function<void(const ain::V&, const ain::V&, const ain::V&, double, double, int, uint64_t, bool)> grow;
    grow = [&](const ain::V& startPos, const ain::V& startDir, const ain::V& startNorm,
               double branchLen, double branchRad, int depth, uint64_t bSeed, bool startHanging) {
        if (branchLen <= 0.12) return;
        const auto nodes = vine_detail::traceBranch(
            g, query, startPos, startDir, startNorm, state.lightBias,
            branchLen, branchRad, depth, bSeed, startHanging,
            depth == 0 ? clingLimit : branchLen * 0.85);
        if (nodes.size() < 2) return;

        const double actualLen = nodes.back().arc;
        if (depth == 0) mesh.stats.mainStemLength += actualLen;
        else mesh.stats.branchCount++;
        mesh.stats.totalStemLength += actualLen;

        const int segs = std::max(4, g.barkRadialSegs - depth);
        vine_detail::buildStemTube(mesh, nodes, segs, 0.85, g.clingDist);
        vine_detail::populateLeavesAlongBranch(mesh, g, nodes, depth, bSeed, autumnPatchBias);

        if (depth >= g.maxBranchDepth) return;

        const double firstSpawn = (depth == 0) ? 0.55 : 0.42;
        const double spawnStep = std::max(0.45, g.branchSpacing * (depth == 0 ? 1.0 : 1.18));
        int slot = 0;
        for (double sSpawn = firstSpawn; sSpawn < actualLen - 0.18; sSpawn += spawnStep, ++slot) {
            if (totalBranchesEmitted >= g.maxTotalBranches) break;

            const uint64_t childSeed = vine_detail::mixSeed(bSeed, uint64_t(slot + 1), uint64_t(depth + 1));
            vine_detail::Rng cRng(childSeed);
            const auto sp = vine_detail::sampleNodeAtArc(nodes, sSpawn);

            const double sideSign = (slot & 1) ? 1.0 : -1.0;
            const double spreadAngle = (0.56 + 0.44 * std::abs(std::sin(double(slot + 1) * g.goldenAngle))) * sideSign;
            ain::V dir;
            if (!sp.hanging) {
                const ain::V n = ain::unit(sp.normal);
                const ain::V t = ain::unit(vine_detail::projectOntoPlane(sp.tangent, n));
                const ain::V side = ain::unit(ain::cross(n, t));
                dir = ain::unit(t * std::cos(spreadAngle) + side * std::sin(spreadAngle));
            } else {
                const double yaw = double(slot + 1) * g.goldenAngle;
                const ain::V radial = ain::unit({std::cos(yaw), std::sin(yaw), 0.0});
                dir = ain::unit(sp.tangent * 0.72 + radial * 0.65);
            }

            const double grownPast = actualLen - sSpawn;
            const double maxChild = std::min(g.maxLength * (depth == 0 ? 0.50 : 0.28),
                                             cRng.range(1.4, 3.6) * (depth == 0 ? 1.0 : 0.62));
            const double childLen = std::min(maxChild, grownPast * (depth == 0 ? 0.76 : 0.62));
            if (childLen <= 0.14) continue;

            totalBranchesEmitted++;
            const double childRad = std::max(0.004, sp.radius * 0.62);
            grow(sp.pos, dir, sp.normal, childLen, childRad, depth + 1, childSeed, sp.hanging);
        }
    };

    grow(state.rootPos, ain::unit(state.initialDir), {0.0, 0.0, 1.0},
         targetMainLen, mainBaseR, 0, g.seed, false);
    return mesh;
}

inline VineMesh generateVineMesh(
    const VineGenome& genome,
    const ain::V& rootPos,
    const ain::V& initialDir,
    const SurfaceQuery& query,
    const ain::V& lightBias = {0.0, 0.0, 1.0}) {
    VineState st;
    st.genome = genome;
    st.rootPos = rootPos;
    st.initialDir = initialDir;
    st.lightBias = lightBias;
    st.currentLengthM = computeVineTargetLength(genome);
    return generateVineMesh(st, query);
}

} // namespace ain::flora
