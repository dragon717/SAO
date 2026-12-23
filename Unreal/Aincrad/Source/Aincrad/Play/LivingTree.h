#pragma once
#include "../Spatial/Space.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace ain::flora {

// 真 3D 年轮生长树物种编码，与 Play/Plants.h 的物种气质一一对应。
enum class TreeSpecies : uint8_t {
    Broadleaf = 0, // 河谷阔叶古树
    Sakura = 1,    // 樱粉花瀑古树
    Golden = 2,    // 鎏金圣树
    Conifer = 3,   // 高山冷杉
    Shrub = 4,     // 林下开花灌丛
    Ginkgo = 5,    // 银杏古木（4×2 图集 (0,1) 扇形金叶）
    Maple = 6      // 红枫古木（4×2 图集 (1,1) 掌状绯红枫叶）
};

// 树基因参数：同一 seed 与相同环境场在任意端、任意时溯回放时刻都重建完全一致的树形与年轮。
struct TreeGenome {
    uint64_t seed = 101;
    uint8_t species = uint8_t(TreeSpecies::Broadleaf);
    double ageYears = 25.0;          // 真实树龄；断面年轮环数严格等于 floor(ageYears)
    double maxAgeYears = 220.0;      // 古木生长上限
    double apicalDominance = 0.65;   // 顶端优势（冷杉高≈0.92，阔叶/樱/枫低≈0.42）
    double goldenAngle = 2.399963229728653; // 137.5077° 黄金角叶序，让分枝呈自然“混乱中有序”
    double chaosOrder = 0.28;        // 有机扰动权重（0=规则对称，1=奇崛苍劲）
    double phototropism = 0.35;      // 向光弯曲权重（受环境光与生长魔法牵引）
    double windLean = 0.14;          // 盛行风偏斜权重（同时驱动髓心偏心年轮）
    double moistureScale = 1.0;      // 水分对冠幅与叶密度的调制
    double magicVitality = 0.0;      // 生长魔法注入的额外生命势能
    V lightBias{0.0, 0.0, 1.0};      // 生长魔法向施法点/光球引导的方向向量
};

// 可直接放入 Play::Sim 并随 8 键时溯快照完整复制/回放的轻量活树状态。
struct LivingTreeState {
    uint32_t treeId = 0;
    TreeGenome genome{};
    V rootPos{};                     // 相对 Sim 原点的局部米制根部位置
    bool severed = false;            // 是否已被雷闪/挥剑切断
    double cutHeight = 0.0;          // 切面中心距根部高度（米），决定留地树桩高度
    V cutNormal{0.0, 0.0, 1.0};      // 切面单位法线（支持倾斜切口）
    double charAmount = 0.0;         // 火魔法焦黑碳化程度 [0, 1]
    double fallenAngle = 0.0;        // 倒落树冠当前倾角（弧度）
    double fallVel = 0.0;            // 倾倒角速度（弧度/秒）
    double fallImpact = 0.0;         // 砸地瞬间冲击脉冲，供扬尘与音效读取
    bool fallSettled = false;        // 树冠是否已倒地静止
    V fallDir{1.0, 0.0, 0.0};        // 倒落水平方向（单位向量）
    double stumpShake = 0.0;         // 砍断瞬间的树桩震颤余波 [0, 1]
    double growthPulse = 0.0;        // 时间/生长魔法施放时的生命脉冲 [0, 1]
    uint32_t hitCount = 0;           // 普通挥剑累计砍击次数
    double vineProgress = 0.0;       // 附着攀爬藤蔓生长进度 [0, 1]
    // 保留砍断前的一份初始状态快照，便于反向时间魔法在 ageYears 回退时精确恢复断树与焦黑。
    bool hadOriginalAge = false;
    double severAgeYears = 0.0;
    double preCharAmount = 0.0;
};

// 通用带色带风权重顶点：树皮/叶簇可直通 M_RealTree，年轮断面可直通 M_Field。
struct TreeVertex {
    float x = 0.f, y = 0.f, z = 0.f;
    float nx = 0.f, ny = 0.f, nz = 1.f;
    float u = 0.f, v = 0.f;
    uint32_t flags = 0;  // 0=树皮，1=立体叶簇，2=偏心年轮断面
    uint32_t rgba = 0xFFFFFFFFu; // sRGB 0xAARRGGBB（对 M_RealTree 而言 A 为材质模式字节）
    float windW = 0.f;   // UV1.x 风动权重（树桩与根部严格锁死为 0）
    float windPhase = 0.f; // UV1.y = floor(tier) + phase
};

struct TreeMeshPart {
    std::vector<TreeVertex> verts;
    std::vector<uint32_t> indices;
    void clear() { verts.clear(); indices.clear(); }
    bool empty() const { return verts.empty() || indices.empty(); }
};

// 分离输出的 4 路网格，使树桩年轮、留地树干、倒落树冠各自挂载最匹配的材质而无冲突。
struct TreeMesh {
    TreeMeshPart barkLeaf;       // 未切断整树或留地树桩树皮（挂 M_RealTree）
    TreeMeshPart stumpCap;       // 留地树桩顶面偏心同心年轮断面（挂 M_Field）
    TreeMeshPart felledBarkLeaf; // 倒落上半截树干/分枝/立体叶簇（挂 M_RealTree）
    TreeMeshPart felledCap;      // 倒落树干底端对称年轮断面（挂 M_Field）
    double stumpRadiusM = 0.0;   // 切面平均外半径（供检测与粒子缩放）
    double treeHeightM = 0.0;    // 当前树龄对应的完整树高
    double baseRadiusM = 0.0;    // 当前树龄对应的主干基部半径（不含板根凸起）
    int ringCount = 0;           // 精确年轮环数 = floor(ageYears)
    V cutWorldPos{};             // 切面中心在局部米制坐标系下的位置
    V crownTipPos{};             // 当前树冠顶端位置（倾倒后随 fallenAngle 下落）
};

// 确定性哈希伪随机数（避免跨平台 <random> 分布差异导致时溯或重放树形错位）。
struct TreeRng {
    uint64_t s = 1;
    explicit TreeRng(uint64_t seed) : s(seed ? seed : 0x9e3779b97f4a7c15ULL) {}
    uint64_t nextU64() {
        uint64_t z = (s += 0x9e3779b97f4a7c15ULL);
        z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
        z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
        return z ^ (z >> 31);
    }
    double next01() { return double(nextU64() >> 11) * (1.0 / 9007199254740992.0); }
    double range(double a, double b) { return a + (b - a) * next01(); }
};

inline double clampTree(double v, double lo, double hi) {
    return std::clamp(v, lo, hi);
}

inline double smoothTree(double t) {
    t = clampTree(t, 0.0, 1.0);
    return t * t * (3.0 - 2.0 * t);
}

// 精确返回年轮环数：严格等于树龄向下取整（最少 1 轮，保证幼苗也能看到髓心初环）。
inline int ringCountOf(const TreeGenome& g) {
    const double clampedAge = clampTree(g.ageYears, 0.5, std::max(1.0, g.maxAgeYears));
    return std::max(1, int(std::floor(clampedAge)));
}

// 根据物种返回单株参天古木的最大高度尺度系数与基部粗度系数。
inline void speciesMetrics(uint8_t species, double& heightScale, double& radiusScale, double& crownSpread, double& apicalDefault) {
    switch (static_cast<TreeSpecies>(species)) {
        case TreeSpecies::Conifer:  heightScale = 1.24; radiusScale = 0.88; crownSpread = 0.62; apicalDefault = 0.92; break;
        case TreeSpecies::Sakura:   heightScale = 0.86; radiusScale = 1.08; crownSpread = 1.24; apicalDefault = 0.40; break;
        case TreeSpecies::Golden:   heightScale = 1.08; radiusScale = 1.12; crownSpread = 1.18; apicalDefault = 0.52; break;
        case TreeSpecies::Ginkgo:   heightScale = 1.16; radiusScale = 1.18; crownSpread = 0.96; apicalDefault = 0.72; break;
        case TreeSpecies::Maple:    heightScale = 0.88; radiusScale = 0.98; crownSpread = 1.16; apicalDefault = 0.44; break;
        case TreeSpecies::Shrub:    heightScale = 0.34; radiusScale = 0.46; crownSpread = 1.12; apicalDefault = 0.25; break;
        case TreeSpecies::Broadleaf:
        default:                    heightScale = 1.00; radiusScale = 1.02; crownSpread = 1.08; apicalDefault = 0.50; break;
    }
}

// 按物种初始化默认基因（保留外部覆盖能力）。
inline TreeGenome makeGenome(uint64_t seed, TreeSpecies species, double ageYears = 28.0) {
    TreeGenome g;
    g.seed = seed;
    g.species = uint8_t(species);
    g.ageYears = clampTree(ageYears, 0.5, g.maxAgeYears);
    double hs = 1.0, rs = 1.0, cs = 1.0, ap = 0.5;
    speciesMetrics(g.species, hs, rs, cs, ap);
    (void)hs; (void)rs; (void)cs;
    g.apicalDominance = ap;
    TreeRng rng(seed ^ 0x51a72b3dULL);
    g.chaosOrder = rng.range(0.22, 0.42);
    g.phototropism = rng.range(0.26, 0.46);
    g.windLean = rng.range(0.08, 0.20);
    g.moistureScale = rng.range(0.92, 1.12);
    return g;
}

// 树高连续生长函数：随 ageYears 在 [0.5, 220] 严格单调递增，体现幼苗->青年->壮年->参天古木的 S 型演替。
inline double treeHeightOf(const TreeGenome& g) {
    double hs = 1.0, rs = 1.0, cs = 1.0, ap = 0.5;
    speciesMetrics(g.species, hs, rs, cs, ap);
    (void)rs; (void)cs; (void)ap;
    const double age = clampTree(g.ageYears, 0.5, std::max(1.0, g.maxAgeYears));
    const double growth = std::pow(age / (age + 34.0), 0.78);
    const double vitalityBoost = 1.0 + 0.14 * clampTree(g.magicVitality, 0.0, 2.0);
    return (0.85 + 24.5 * growth) * hs * vitalityBoost;
}

// 主干基部半径（不含古木板根外扩）：随 ageYears 严格单调递增，确保年轮越多年轮盘越宽大。
inline double trunkBaseRadius(const TreeGenome& g) {
    double hs = 1.0, rs = 1.0, cs = 1.0, ap = 0.5;
    speciesMetrics(g.species, hs, rs, cs, ap);
    (void)hs; (void)cs; (void)ap;
    const double age = clampTree(g.ageYears, 0.5, std::max(1.0, g.maxAgeYears));
    // 用幂函数保证 2yr / 28yr / 120yr 之间有非常清晰的粗细跨越（约 0.04m / 0.24m / 0.52m）。
    const double r = (0.022 + 0.038 * std::pow(age, 0.56)) * rs;
    const double vitalityBoost = 1.0 + 0.10 * clampTree(g.magicVitality, 0.0, 2.0);
    return r * vitalityBoost;
}

// 计算距树根高度 h 处的主干半径（包含古木板根 flare 与自然锥削）。
inline double trunkRadiusAt(const TreeGenome& g, double h) {
    const double H = std::max(0.5, treeHeightOf(g));
    const double r0 = trunkBaseRadius(g);
    const double age = clampTree(g.ageYears, 0.5, std::max(1.0, g.maxAgeYears));
    const double u = clampTree(h / H, 0.0, 1.0);
    const double buttressGain = 0.16 + 0.42 * smoothTree((age - 16.0) / 90.0);
    const double flare = buttressGain * std::exp(-std::max(0.0, h) / std::max(0.28, r0 * 2.8));
    // 上部按 Pipe Model 自然收细，但不归零以便留出顶端枝芯。
    const double taper = std::pow(1.0 - 0.88 * u, 0.68);
    return r0 * (taper + flare);
}

// 根据树基因种子与盛行风偏斜计算偏心髓心偏移（归一化半径坐标系 [-1, 1]）。
// 真实树木在山坡迎风侧会形成偏心年轮，避免像机器画出来的死板同心圆。
inline void ringPithOffset(uint64_t seed, double windLean, double& ox, double& oy) {
    TreeRng rng(seed ^ 0x2c1b3c6dULL);
    const double ang = rng.range(0.0, 2.0 * pi);
    const double mag = clampTree(0.08 + windLean * 0.58 + rng.range(0.0, 0.07), 0.06, 0.25);
    ox = std::cos(ang) * mag;
    oy = std::sin(ang) * mag;
}

// 计算极坐标断面采样点 (nx, ny) ∈ [-1,1]^2 对应的偏心归一化半径（严格映射至 [0,1] 贴合树皮内缘无空白）。
inline double eccentricRingRadius(double nx, double ny, uint64_t seed, double windLean) {
    double ox = 0.0, oy = 0.0;
    ringPithOffset(seed, windLean, ox, oy);
    const double dx = nx - ox;
    const double dy = ny - oy;
    const double dist = std::hypot(dx, dy);
    if (dist < 1e-8) return 0.0;
    const double ux = dx / dist;
    const double uy = dy / dist;
    // 精确求从偏心髓心 (ox,oy) 沿单位方向 (ux,uy) 到半径 R=1 圆边界的距离，保证年轮饱满贴合整圈树皮。
    const double b = ox * ux + oy * uy;
    const double c = (ox * ox + oy * oy) - 1.0;
    const double disc = std::max(0.0, b * b - c);
    const double tEdge = std::max(0.25, -b + std::sqrt(disc));
    const double rLinear = dist / tEdge;
    // 叠加轻微低频年生长波动（外缘平滑归零避免撕裂树皮内圈）。
    const double ang = std::atan2(dy, dx);
    const double wobble = 1.0 + (0.04 * std::sin(ang * 3.0 + double(seed % 17))
                              + 0.022 * std::cos(ang * 5.0 - double(seed % 29))) * (1.0 - smoothTree((rLinear - 0.80) / 0.20));
    return clampTree(rLinear * wobble, 0.0, 1.0);
}

// 在给定偏心归一化半径 r01 ∈ [0,1] 和角度 ang 处采样物理年轮木质色（线性 RGB）。
// 设计要点：春材占每轮约 62%（宽而明亮的蜂蜜浅木色），秋材占约 38%（窄而深的赤褐木质环），
// 且偏心髓心、干裂纹、木质射线全部基于同一偏心极坐标系，杜绝外缘空白与放射裂纹错心。
inline void sampleRingColor(double nx, double ny, uint64_t seed, double ageYears,
                            double windLean, double charAmount,
                            float& outR, float& outG, float& outB) {
    const int rings = std::max(1, int(std::floor(clampTree(ageYears, 0.5, 220.0))));
    double ox = 0.0, oy = 0.0;
    ringPithOffset(seed, windLean, ox, oy);
    const double edgeDist = std::hypot(nx, ny);
    const double ang = std::atan2(ny - oy, nx - ox);

    // 最外圈是形成层与暗褐树皮，包覆清晰年轮木心。
    if (edgeDist > 0.935) {
        const double barkAng = std::atan2(ny, nx);
        const double barkNoise = 0.85 + 0.22 * std::sin(barkAng * 19.0 + double(seed % 11));
        outR = float(0.075 * barkNoise);
        outG = float(0.042 * barkNoise);
        outB = float(0.022 * barkNoise);
    } else {
        // 统一缩放到树皮内圈坐标系，确保每一圈偏心同心年轮严丝合缝铺满整张断面。
        const double woodR = eccentricRingRadius(nx / 0.935, ny / 0.935, seed, windLean);
        // 精确将 [0, 1] 映射到 rings 个周期：每经过一个整数就有 1 条锐利秋材暗环。
        const double cycle = woodR * double(rings);
        const int ringIdx = std::min(rings - 1, int(std::floor(cycle)));
        const double f = cycle - std::floor(cycle); // [0,1)：前半春材宽亮，后段秋材窄暗

        // 不同年份的干湿气候波动（某些丰年环更宽亮，干旱年偏深）。
        const double yearVar = 0.88 + 0.20 * std::sin(double(ringIdx) * 1.618 + double(seed % 31));
        // 春材宽亮 (f < 0.62) -> 秋材窄暗高峰 (f ∈ [0.72, 0.92])
        const double latewood = smoothTree((f - 0.56) / 0.16) * (1.0 - smoothTree((f - 0.90) / 0.10));

        // 心材偏暖深琥珀棕，边材偏温润蜂蜜木色，严格压入物理反照率区间防止晨曦过曝发白，
        // 同时保持春/秋材全半径 >= 4:1 明暗对比，确保 36 轮年轮在 1080p 特写中刀锋般清晰可数。
        const double heartwood = 1.0 - smoothTree((woodR - 0.22) / 0.30);
        const double earlyR = (0.48 * (1.0 - heartwood) + 0.30 * heartwood) * yearVar;
        const double earlyG = (0.34 * (1.0 - heartwood) + 0.18 * heartwood) * yearVar;
        const double earlyB = (0.19 * (1.0 - heartwood) + 0.08 * heartwood) * yearVar;

        const double lateR = 0.11 * (1.0 - heartwood) + 0.06 * heartwood;
        const double lateG = 0.055 * (1.0 - heartwood) + 0.028 * heartwood;
        const double lateB = 0.025 * (1.0 - heartwood) + 0.012 * heartwood;

        double r = earlyR * (1.0 - latewood) + lateR * latewood;
        double g = earlyG * (1.0 - latewood) + lateG * latewood;
        double b = earlyB * (1.0 - latewood) + lateB * latewood;

        // 径向木质射线（Medullary rays）：给断面注入手工雕刻般的原生木纤维质感。
        const double rays = std::pow(std::max(0.0, std::cos(ang * 28.0 + double(seed % 13) * 0.4)), 16.0);
        r += rays * 0.042 * (1.0 - 0.6 * latewood);
        g += rays * 0.030 * (1.0 - 0.6 * latewood);
        b += rays * 0.016 * (1.0 - 0.6 * latewood);

        // 髓心深褐斑点（woodR < 0.045）与从偏心髓心向外渐细收尖的真实干裂纹（固定弧长宽度）。
        if (woodR < 0.05) {
            const double pith = 1.0 - smoothTree(woodR / 0.05);
            r = r * (1.0 - pith) + 0.065 * pith;
            g = g * (1.0 - pith) + 0.032 * pith;
            b = b * (1.0 - pith) + 0.014 * pith;
        }
        if (rings >= 20 && woodR > 0.04 && woodR < 0.72) {
            const double crackPhase = std::sin(ang * 3.0 + double(seed % 23) * 0.7 + 0.08 * std::sin(woodR * 12.0));
            const double arcDist = std::abs(1.0 - crackPhase) * woodR;
            const double tipFade = 1.0 - smoothTree((woodR - 0.42) / 0.30);
            const double crackMask = (1.0 - smoothTree(arcDist / 0.0028)) * tipFade;
            r = r * (1.0 - 0.68 * crackMask);
            g = g * (1.0 - 0.70 * crackMask);
            b = b * (1.0 - 0.72 * crackMask);
        }

        outR = float(clampTree(r, 0.0, 1.0));
        outG = float(clampTree(g, 0.0, 1.0));
        outB = float(clampTree(b, 0.0, 1.0));
    }

    // 火焰焦黑碳化优先侵蚀外缘形成层，再逐步蔓延到木心。
    if (charAmount > 1e-4) {
        const double scorchMask = clampTree(charAmount * (0.45 + 0.95 * edgeDist), 0.0, 0.94);
        outR = float(outR * (1.0 - scorchMask) + 0.035 * scorchMask);
        outG = float(outG * (1.0 - scorchMask) + 0.030 * scorchMask);
        outB = float(outB * (1.0 - scorchMask) + 0.028 * scorchMask);
    }
}

// 打包 sRGB 0..1 颜色与 A 模式字节到 uint32_t (0xAARRGGBB)。
inline uint32_t packLinearToRGBA(float r, float g, float b, uint8_t alphaByte) {
    auto enc = [](float c) -> uint32_t {
        c = std::clamp(c, 0.0f, 1.0f);
        // 线性到 sRGB 近似 gamma，便于 UploadFoliage 还原精确亮度。
        const float s = (c <= 0.0031308f) ? c * 12.92f : 1.055f * std::pow(c, 1.0f / 2.4f) - 0.055f;
        return uint32_t(std::clamp(int(std::lround(s * 255.0f)), 0, 255));
    };
    return (uint32_t(alphaByte) << 24) | (enc(r) << 16) | (enc(g) << 8) | enc(b);
}

// 打包已是 sRGB 的 0..1 颜色与 A 字节（M_RealTree 的 VCol 使用）。
inline uint32_t packSRGB(float r, float g, float b, uint8_t alphaByte) {
    auto ch = [](float c) -> uint32_t {
        return uint32_t(std::clamp(int(std::lround(std::clamp(c, 0.0f, 1.0f) * 255.0f)), 0, 255));
    };
    return (uint32_t(alphaByte) << 24) | (ch(r) << 16) | (ch(g) << 8) | ch(b);
}

// 计算切面坐标平面正交基。
inline void orthonormalBasis(V n, V& u, V& v) {
    n = unit(n);
    if (length(n) < 0.5) n = {0.0, 0.0, 1.0};
    const V ref = std::abs(n.z) > 0.90 ? V{1.0, 0.0, 0.0} : V{0.0, 0.0, 1.0};
    u = unit(cross(ref, n));
    v = unit(cross(n, u));
}

// 绕单位轴 axis 旋转向量 p 弧度 angle（Rodrigues 公式，用于倒落树冠精确铰链转动）。
inline V rotateAroundAxis(V p, V axis, double angle) {
    if (std::abs(angle) < 1e-9) return p;
    axis = unit(axis);
    const double c = std::cos(angle);
    const double s = std::sin(angle);
    return p * c + cross(axis, p) * s + axis * (dot(axis, p) * (1.0 - c));
}

// 将点绕切口朝倾倒方向的外缘豁口（pivot）翻倒并微滑脱，
// 防止树干倒下前半段向下钻穿留地树桩年轮顶面造成半圆 Z-fighting/双色硬跳。
inline V applyFallTransform(V p, V hinge, V fallDir, double fallenAngle, double cutRadius = 0.28) {
    if (fallenAngle <= 1e-6) return p;
    const V fd = unit(V{fallDir.x, fallDir.y, 0.0});
    const V axis = unit(cross(V{0.0, 0.0, 1.0}, fd));
    const double sep = smoothTree(fallenAngle / 0.25);
    const V pivot = hinge + fd * (cutRadius * 0.92);
    const V shift = fd * (0.04 + 0.22 * sep) + V{0.0, 0.0, 0.028 * sep};
    return pivot + shift + rotateAroundAxis(p - pivot, axis, fallenAngle);
}

inline V applyFallNormal(V n, V fallDir, double fallenAngle) {
    if (fallenAngle <= 1e-6) return unit(n);
    const V fd = unit(V{fallDir.x, fallDir.y, 0.0});
    const V axis = unit(cross(V{0.0, 0.0, 1.0}, fd));
    return unit(rotateAroundAxis(n, axis, fallenAngle));
}

namespace detail {

struct UVRect { float u0, v0, u1, v1; };

// 严格对齐板 #76 冻结的 T_RealCanopy.png 4×2 UV 子格契约（同时兼容过渡期 2×2 旧图集）。
inline UVRect canopyRect(int col, int row, bool atlas4x2) {
    if (atlas4x2) {
        const float padU = 0.004f;
        const float padV = 0.008f;
        return {col * 0.25f + padU, row * 0.50f + padV, (col + 1) * 0.25f - padU, (row + 1) * 0.50f - padV};
    }
    const float pad = 0.008f;
    const int qx = std::min(col, 1);
    const int qy = std::min(row, 1);
    return {qx * 0.5f + pad, qy * 0.5f + pad, (qx + 1) * 0.5f - pad, (qy + 1) * 0.5f - pad};
}

inline UVRect barkRect(bool atlas4x2) {
    return atlas4x2 ? canopyRect(3, 0, true) : canopyRect(1, 1, false);
}

inline void pickSpeciesFoliage(uint8_t species, bool atlas4x2, TreeRng& rng,
                               UVRect& uv, float& r, float& g, float& b, uint8_t& modeByte) {
    const float jitter = float(rng.range(0.90, 1.08));
    switch (static_cast<TreeSpecies>(species)) {
        case TreeSpecies::Sakura:
            uv = canopyRect(1, 0, atlas4x2);
            r = 0.98f * jitter; g = float(rng.range(0.56, 0.72)); b = float(rng.range(0.68, 0.80));
            modeByte = 224; // 走 M_RealTree 花瓣重染通道
            break;
        case TreeSpecies::Golden:
            uv = canopyRect(0, 0, atlas4x2);
            r = 1.00f; g = float(rng.range(0.66, 0.78)); b = float(rng.range(0.14, 0.24));
            modeByte = 224;
            break;
        case TreeSpecies::Ginkgo:
            uv = atlas4x2 ? canopyRect(0, 1, true) : canopyRect(0, 0, false);
            // 对齐 #94 M_RealTree warmAtlas 门控：传中性暖白保留 92% 图集纯金银杏多色叶脉层次
            if (atlas4x2) {
                r = float(rng.range(0.90, 1.00)); g = float(rng.range(0.86, 0.96)); b = float(rng.range(0.80, 0.92));
            } else {
                r = 1.00f; g = float(rng.range(0.76, 0.88)); b = float(rng.range(0.10, 0.20));
            }
            modeByte = 192;
            break;
        case TreeSpecies::Maple:
            uv = atlas4x2 ? canopyRect(1, 1, true) : canopyRect(0, 0, false);
            // 对齐 #94 M_RealTree warmAtlas 门控：保留图集酒绯/正红/燃橙/琥珀鸡爪槭渐变层次
            if (atlas4x2) {
                r = float(rng.range(0.90, 1.00)); g = float(rng.range(0.84, 0.96)); b = float(rng.range(0.78, 0.92));
            } else {
                r = float(rng.range(0.88, 1.00)); g = float(rng.range(0.22, 0.44)); b = float(rng.range(0.12, 0.22));
            }
            modeByte = 192;
            break;
        case TreeSpecies::Conifer:
            uv = atlas4x2 ? canopyRect(2, 0, true) : canopyRect(0, 1, false);
            r = 0.68f * jitter; g = 0.82f * jitter; b = 0.70f * jitter;
            modeByte = 96; // 物理绿叶通道
            break;
        case TreeSpecies::Shrub:
            uv = canopyRect(0, 0, atlas4x2);
            r = 0.78f * jitter; g = 0.92f * jitter; b = 0.66f * jitter;
            modeByte = 96;
            break;
        case TreeSpecies::Broadleaf:
        default:
            uv = canopyRect(0, 0, atlas4x2);
            r = 0.76f * jitter; g = 0.90f * jitter; b = 0.68f * jitter;
            modeByte = 96;
            break;
    }
}

// 辅助添加单张微曲弧面立体叶团卡片（2×3 顶点 / 4 三角面），避免十字纸片风车观感。
inline void emitLeafCluster(TreeMeshPart& out, V center, V outNormal, double size,
                            const UVRect& uv, uint32_t rgba, float windW, float windPhase,
                            TreeRng& rng, bool felled, V hinge, V fallDir, double fallenAngle,
                            double cutRadius = 0.28) {
    V n = unit(outNormal);
    if (length(n) < 0.2) n = {0.0, 0.0, 1.0};
    V u, v;
    orthonormalBasis(n, u, v);
    const double roll = rng.range(0.0, 2.0 * pi);
    const double cr = std::cos(roll), sr = std::sin(roll);
    const V ru = u * cr + v * sr;
    const V rv = -u * sr + v * cr;
    // 稍微随机倾斜卡片，形成自然蓬松的 3D 体积叶簇。
    const V tilt = unit(n + ru * rng.range(-0.45, 0.45) + rv * rng.range(-0.45, 0.45));
    V tu, tv;
    orthonormalBasis(tilt, tu, tv);
    const double halfW = size * 0.52;
    const double halfH = size * 0.52;
    const double bend = size * 0.16;

    const uint32_t base = uint32_t(out.verts.size());
    const float uVals[3] = {uv.u0, 0.5f * (uv.u0 + uv.u1), uv.u1};
    const float vVals[2] = {uv.v0, uv.v1};
    for (int iy = 0; iy < 2; ++iy) {
        const double sy = (iy == 0 ? -1.0 : 1.0) * halfH;
        for (int ix = 0; ix < 3; ++ix) {
            const double sx = (ix - 1) * halfW;
            const double dome = (ix == 1) ? bend : -bend * 0.35;
            V p = center + tu * sx + tv * sy + tilt * dome;
            V vn = unit(n * 0.78 + V{0.0, 0.0, 0.22} + tu * (ix - 1) * 0.20);
            if (felled) {
                p = applyFallTransform(p, hinge, fallDir, fallenAngle, cutRadius);
                vn = applyFallNormal(vn, fallDir, fallenAngle);
            }
            out.verts.push_back({float(p.x), float(p.y), float(p.z),
                                 float(vn.x), float(vn.y), float(vn.z),
                                 uVals[ix], vVals[iy], 1u, rgba, windW, windPhase});
        }
    }
    const uint32_t idx[] = {0, 1, 4, 0, 4, 3, 1, 2, 5, 1, 5, 4};
    for (uint32_t k : idx) out.indices.push_back(base + k);
}

// 辅助添加 Bishop 平行传输圆管枝段（可带板根起伏与无缝树皮 UV）。
inline void emitPipeSegment(TreeMeshPart& out, V p0, V p1, double r0, double r1, int sides,
                            const UVRect& barkUV, double vBase, double vLen, uint32_t barkRGBA,
                            bool buttress, uint64_t seed, float windW0, float windW1, float windPhase,
                            V& frameU, V& frameV, bool felled, V hinge, V fallDir, double fallenAngle,
                            double cutRadius = 0.28) {
    V axis = p1 - p0;
    const double segLen = length(axis);
    if (segLen < 1e-4) return;
    axis = axis / segLen;
    // Bishop 平行传输，杜绝长弯曲主干上的 UV 拧麻花。
    frameU = frameU - axis * dot(frameU, axis);
    if (length(frameU) < 1e-3) {
        orthonormalBasis(axis, frameU, frameV);
    } else {
        frameU = unit(frameU);
        frameV = unit(cross(axis, frameU));
    }

    const uint32_t base = uint32_t(out.verts.size());
    for (int ring = 0; ring < 2; ++ring) {
        const V c = ring == 0 ? p0 : p1;
        const double rad = ring == 0 ? r0 : r1;
        const float windW = ring == 0 ? windW0 : windW1;
        const double vFrac = std::fmod(vBase + ring * vLen, 1.0);
        const float tv = barkUV.v0 + (barkUV.v1 - barkUV.v0) * float(vFrac < 0.0 ? vFrac + 1.0 : vFrac);
        for (int i = 0; i <= sides; ++i) {
            const double ang = 2.0 * pi * double(i) / double(sides);
            double ridge = 1.0;
            if (buttress && ring == 0) {
                // 古木板根 5 瓣强力抓地外扩。
                ridge += 0.24 * std::pow(std::max(0.0, std::cos(ang * 5.0 + double(seed % 11))), 2.0);
            }
            const V radialDir = frameU * std::cos(ang) + frameV * std::sin(ang);
            V p = c + radialDir * (rad * ridge);
            V n = radialDir;
            if (felled) {
                p = applyFallTransform(p, hinge, fallDir, fallenAngle, cutRadius);
                n = applyFallNormal(n, fallDir, fallenAngle);
            }
            // 对称三角折返 U，消除接缝且无需贴图 Wrap。
            const float uPing = float(std::abs(std::fmod(double(i) / double(sides) * 2.0, 2.0) - 1.0));
            const float tu = barkUV.u0 + (barkUV.u1 - barkUV.u0) * uPing;
            out.verts.push_back({float(p.x), float(p.y), float(p.z),
                                 float(n.x), float(n.y), float(n.z),
                                 tu, tv, 0u, barkRGBA, windW, windPhase});
        }
    }
    const uint32_t stride = uint32_t(sides + 1);
    for (int i = 0; i < sides; ++i) {
        const uint32_t a = base + uint32_t(i);
        const uint32_t b = base + uint32_t(i + 1);
        const uint32_t c = a + stride;
        const uint32_t d = b + stride;
        out.indices.push_back(a); out.indices.push_back(b); out.indices.push_back(d);
        out.indices.push_back(a); out.indices.push_back(d); out.indices.push_back(c);
    }
}

// 递归生成真 3D 枝杈（严格遵循 Pipe Model：sum(r_child^2.2) ≈ r_parent^2.2）。
inline void buildBranchRecursive(TreeMeshPart& out, const TreeGenome& g, TreeRng& rng,
                                 V origin, V dir, double len, double radius, int depth, int maxDepth,
                                 const UVRect& barkUV, uint32_t barkRGBA, const UVRect& leafUV,
                                 uint32_t leafRGBA, float windPhase, double treeH,
                                 bool felled, V hinge, V fallDir, double fallenAngle,
                                 const V& rootPos, double ageScale, double cutRadius = 0.28) {
    const int segs = depth == 1 ? 4 : 3;
    const double segLen = len / double(segs);
    V cur = origin;
    V curDir = unit(dir);
    V fu, fv;
    orthonormalBasis(curDir, fu, fv);
    double r = radius;
    const V windVec{0.82, 0.57, 0.0};
    const V lightDir = length(g.lightBias) > 0.1 ? unit(g.lightBias) : V{0.0, 0.0, 1.0};

    for (int s = 0; s < segs; ++s) {
        const double t0 = double(s) / double(segs);
        const double t1 = double(s + 1) / double(segs);
        const double rNext = radius * (1.0 - 0.34 * t1);
        V nextDir = unit(curDir
            + lightDir * (g.phototropism * 0.14)
            + windVec * (g.windLean * 0.08)
            + V{rng.range(-0.18, 0.18), rng.range(-0.18, 0.18), rng.range(-0.04, 0.16)} * g.chaosOrder);
        if (static_cast<TreeSpecies>(g.species) == TreeSpecies::Sakura && depth >= 2 && s >= 1) {
            // 樱树垂枝特征：末梢自然柔和微垂形成花瀑。
            nextDir = unit(nextDir - V{0.0, 0.0, 0.24 * t1});
        }
        const V next = cur + nextDir * segLen;
        const float w0 = float(clampTree((cur.z - rootPos.z) / std::max(1.0, treeH), 0.0, 1.0));
        const float w1 = float(clampTree((next.z - rootPos.z) / std::max(1.0, treeH), 0.0, 1.0));
        const int sides = depth == 1 ? 7 : 5;
        emitPipeSegment(out, cur, next, r, rNext, sides, barkUV,
                        t0 * 1.4, segLen * 0.65, barkRGBA, false, g.seed,
                        w0 * 0.35f, w1 * 0.35f, windPhase, fu, fv,
                        felled, hinge, fallDir, fallenAngle, cutRadius);
        cur = next;
        curDir = nextDir;
        r = rNext;
    }

    if (depth < maxDepth && g.ageYears >= 2.0) {
        const int childCount = (g.ageYears >= 18.0 && depth == 1) ? 3 : 2;
        // Pipe Model 截面积守恒：r_parent^2.2 = sum(r_child^2.2)
        const double pipeChildR = std::max(0.008, r * std::pow(1.0 / double(childCount), 1.0 / 2.2));
        for (int i = 0; i < childCount; ++i) {
            const double az = g.goldenAngle * double(i + depth * 3) + rng.range(-0.35, 0.35);
            const double spread = static_cast<TreeSpecies>(g.species) == TreeSpecies::Conifer ? 0.58 : rng.range(0.46, 0.78);
            V u, v;
            orthonormalBasis(curDir, u, v);
            const V side = u * std::cos(az) + v * std::sin(az);
            const V cDir = unit(curDir * std::cos(spread) + side * std::sin(spread) + V{0.0, 0.0, 0.16});
            buildBranchRecursive(out, g, rng, cur, cDir, len * rng.range(0.68, 0.80), pipeChildR,
                                 depth + 1, maxDepth, barkUV, barkRGBA, leafUV, leafRGBA,
                                 windPhase, treeH, felled, hinge, fallDir, fallenAngle, rootPos, ageScale, cutRadius);
        }
    }

    // 枝梢立体叶簇：随树龄与水分密度展开丰茂华盖，绝不稀疏成光秃棍棒。
    const int clusters = static_cast<TreeSpecies>(g.species) == TreeSpecies::Conifer ? 5 : 4;
    const double baseSize = clampTree((0.52 + 1.08 * ageScale) * g.moistureScale * (depth == 1 ? 0.95 : 0.78), 0.32, 2.35);
    const V crownCenter = rootPos + V{0.0, 0.0, treeH * 0.68};
    for (int i = 0; i < clusters; ++i) {
        const double az = g.goldenAngle * double(i) + rng.range(-0.3, 0.3);
        const double el = rng.range(-0.30, 0.65);
        const V off = V{std::cos(az) * std::cos(el), std::sin(az) * std::cos(el), std::sin(el)} * (baseSize * rng.range(0.28, 0.64));
        const V lp = cur + off;
        const V outN = unit(lp - crownCenter);
        const float lw = float(clampTree((lp.z - rootPos.z) / std::max(1.0, treeH), 0.05, 1.0));
        emitLeafCluster(out, lp, outN, baseSize * rng.range(0.84, 1.18), leafUV, leafRGBA,
                        lw, windPhase + float(i * 0.11), rng, felled, hinge, fallDir, fallenAngle, cutRadius);
    }
}

// 生成高细分偏心同心年轮断面顶面/底面（M_Field 直读顶点色，每环春材宽亮+秋材窄暗清晰可数）。
inline void buildRingCapMesh(TreeMeshPart& out, const LivingTreeState& st,
                             V hinge, V cutNormal, double cutRadius, bool topFace,
                             bool applyFall) {
    const TreeGenome& g = st.genome;
    const int rings = ringCountOf(g);
    // 每轮年轮至少 4 圈径向细分，保证秋材窄暗环与春材亮带之间零混色糊边。
    const int radialSteps = std::clamp(rings * 4, 28, 168);
    const int angularSteps = 48;
    V u, v;
    orthonormalBasis(cutNormal, u, v);
    const V nFace = topFace ? cutNormal : -cutNormal;

    auto rimWobble = [&](double ang) {
        return 1.0 + 0.045 * std::sin(ang * 3.0 + double(g.seed % 17))
                   + 0.025 * std::cos(ang * 5.0 - double(g.seed % 29));
    };

    const uint32_t centerIdx = uint32_t(out.verts.size());
    {
        float r = 0, gg = 0, b = 0;
        sampleRingColor(0.0, 0.0, g.seed, g.ageYears, g.windLean, st.charAmount, r, gg, b);
        V cp = hinge;
        V cn = nFace;
        if (applyFall) {
            cp = applyFallTransform(cp, hinge, st.fallDir, st.fallenAngle, cutRadius);
            cn = applyFallNormal(cn, st.fallDir, st.fallenAngle);
        }
        out.verts.push_back({float(cp.x), float(cp.y), float(cp.z),
                             float(cn.x), float(cn.y), float(cn.z),
                             0.5f, 0.5f, 2u, packLinearToRGBA(r, gg, b, 0), 0.f, 0.f});
    }

    std::vector<uint32_t> prevRing;
    prevRing.reserve(angularSteps + 1);
    for (int ir = 1; ir <= radialSteps; ++ir) {
        const double rn = double(ir) / double(radialSteps);
        std::vector<uint32_t> curRing;
        curRing.reserve(angularSteps + 1);
        for (int ia = 0; ia <= angularSteps; ++ia) {
            const double ang = 2.0 * pi * double(ia) / double(angularSteps);
            const double nx = std::cos(ang) * rn;
            const double ny = std::sin(ang) * rn;
            float r = 0, gg = 0, b = 0;
            sampleRingColor(nx, ny, g.seed, g.ageYears, g.windLean, st.charAmount, r, gg, b);
            const double localR = cutRadius * rn * rimWobble(ang);
            // 留地树桩外缘带极其微小的锯口撕裂木屑高度起伏，让侧逆光下更有质感。
            const double toothZ = (ir == radialSteps ? 0.0 : 0.004 * std::sin(ang * 13.0 + double(g.seed % 7)) * (1.0 - rn));
            V p = hinge + u * (std::cos(ang) * localR) + v * (std::sin(ang) * localR) + nFace * toothZ;
            V cn = nFace;
            if (applyFall) {
                p = applyFallTransform(p, hinge, st.fallDir, st.fallenAngle, cutRadius);
                cn = applyFallNormal(cn, st.fallDir, st.fallenAngle);
            }
            const uint32_t idx = uint32_t(out.verts.size());
            out.verts.push_back({float(p.x), float(p.y), float(p.z),
                                 float(cn.x), float(cn.y), float(cn.z),
                                 float(0.5 + 0.5 * nx), float(0.5 + 0.5 * ny),
                                 2u, packLinearToRGBA(r, gg, b, 0), 0.f, 0.f});
            curRing.push_back(idx);
        }
        if (ir == 1) {
            for (int ia = 0; ia < angularSteps; ++ia) {
                if (topFace) {
                    out.indices.push_back(centerIdx);
                    out.indices.push_back(curRing[ia]);
                    out.indices.push_back(curRing[ia + 1]);
                } else {
                    out.indices.push_back(centerIdx);
                    out.indices.push_back(curRing[ia + 1]);
                    out.indices.push_back(curRing[ia]);
                }
            }
        } else {
            for (int ia = 0; ia < angularSteps; ++ia) {
                const uint32_t a = prevRing[ia], b = prevRing[ia + 1];
                const uint32_t c = curRing[ia], d = curRing[ia + 1];
                if (topFace) {
                    out.indices.push_back(a); out.indices.push_back(c); out.indices.push_back(d);
                    out.indices.push_back(a); out.indices.push_back(d); out.indices.push_back(b);
                } else {
                    out.indices.push_back(a); out.indices.push_back(d); out.indices.push_back(c);
                    out.indices.push_back(a); out.indices.push_back(b); out.indices.push_back(d);
                }
            }
        }
        prevRing.swap(curRing);
    }
}

} // namespace detail

// 依据当前 LivingTreeState 确定性重建真 3D 多级分枝树体、立体叶簇、偏心年轮树桩及倒落树冠。
inline TreeMesh generateLivingTreeMesh(const LivingTreeState& st, bool atlas4x2 = true) {
    TreeMesh result;
    const TreeGenome& g = st.genome;
    TreeRng rng(g.seed ^ 0xa3b1c2d3e4f56789ULL);

    const double age = clampTree(g.ageYears, 0.5, std::max(1.0, g.maxAgeYears));
    const double H = treeHeightOf(g);
    const double baseR = trunkBaseRadius(g);
    const double ageScale = smoothTree((age - 0.5) / 65.0);
    result.treeHeightM = H;
    result.baseRadiusM = baseR;
    result.ringCount = ringCountOf(g);

    const detail::UVRect barkUV = detail::barkRect(atlas4x2);
    // 焦化状态同步压暗树皮顶点色。
    const float charMul = float(1.0 - 0.78 * clampTree(st.charAmount, 0.0, 1.0));
    const uint32_t barkRGBA = packSRGB(0.92f * charMul, 0.88f * charMul, 0.82f * charMul, 0);

    detail::UVRect leafUV{};
    float lr = 0.8f, lg = 0.9f, lb = 0.7f;
    uint8_t leafMode = 96;
    detail::pickSpeciesFoliage(g.species, atlas4x2, rng, leafUV, lr, lg, lb, leafMode);
    // 幼苗嫩叶略偏亮嫩绿；火魔法焦化压暗叶片。
    const float youngLift = float(1.0 + 0.14 * (1.0 - smoothTree((age - 1.0) / 14.0)));
    const uint32_t leafRGBA = packSRGB(std::min(1.f, lr * youngLift) * charMul,
                                       std::min(1.f, lg * youngLift) * charMul,
                                       std::min(1.f, lb * youngLift) * charMul, leafMode);

    // 确定主干风动层（与 build_real_tree.py 一致：0=阔/樱/金/银/枫，1=冷杉，3=灌木）。
    const float tier = (g.species == uint8_t(TreeSpecies::Shrub)) ? 3.0f
                     : (g.species == uint8_t(TreeSpecies::Conifer)) ? 1.0f : 0.0f;
    const float windPhase = tier + float(rng.range(0.0, 0.99));

    // 生成弯曲有机主干中轴点（固定段数，保障不同树龄同一 seed 弯曲走势一脉相承）。
    constexpr int trunkSegs = 12;
    std::array<V, trunkSegs + 1> spine{};
    std::array<double, trunkSegs + 1> radii{};
    std::array<double, trunkSegs + 1> heights{};
    const V windDir{0.82, 0.57, 0.0};
    const V lightDir = length(g.lightBias) > 0.1 ? unit(g.lightBias) : V{0.0, 0.0, 1.0};
    const double swayA = rng.range(0.0, 2.0 * pi);
    const double swayB = rng.range(0.0, 2.0 * pi);
    spine[0] = st.rootPos - V{0.0, 0.0, 0.14}; // 根部微埋地表防斜坡悬空
    heights[0] = 0.0;
    radii[0] = trunkRadiusAt(g, 0.0);

    for (int i = 1; i <= trunkSegs; ++i) {
        const double t = double(i) / double(trunkSegs);
        const double hz = H * 0.78 * t;
        heights[i] = hz;
        radii[i] = trunkRadiusAt(g, hz);
        const double bend = H * 0.055 * g.chaosOrder * std::sin(t * pi * 1.45 + swayA);
        const double bend2 = H * 0.035 * g.chaosOrder * std::cos(t * pi * 2.10 + swayB);
        const V lean = windDir * (H * g.windLean * 0.24 * t * t)
                     + V{lightDir.x, lightDir.y, 0.0} * (H * g.phototropism * 0.14 * t * t);
        spine[i] = st.rootPos + V{bend + lean.x, bend2 + lean.y, hz};
    }

    const double clampedCutH = st.severed ? clampTree(st.cutHeight, 0.35, H * 0.52) : H * 10.0;
    const V cutN = unit(st.cutNormal);
    // 在主干中轴上插值精确切断中心点 hinge（使倒落树冠底面与树桩顶面 100% 严丝合缝）。
    V hinge = st.rootPos + V{0.0, 0.0, clampedCutH};
    double cutRadius = trunkRadiusAt(g, clampedCutH);
    if (st.severed) {
        for (int i = 0; i < trunkSegs; ++i) {
            if (clampedCutH >= heights[i] && clampedCutH <= heights[i + 1]) {
                const double alpha = (clampedCutH - heights[i]) / std::max(1e-5, heights[i + 1] - heights[i]);
                hinge = spine[i] * (1.0 - alpha) + spine[i + 1] * alpha;
                cutRadius = radii[i] * (1.0 - alpha) + radii[i + 1] * alpha;
                break;
            }
        }
    }
    result.cutWorldPos = hinge;
    result.stumpRadiusM = st.severed ? cutRadius : baseR;

    // 1. 绘制主干（切断处精确分为留地树桩与倒落树干上半段）。
    V fu{1.0, 0.0, 0.0}, fv{0.0, 1.0, 0.0};
    orthonormalBasis(V{0.0, 0.0, 1.0}, fu, fv);
    const int trunkSides = age >= 50.0 ? 18 : 14;
    for (int i = 0; i < trunkSegs; ++i) {
        const double h0 = heights[i], h1 = heights[i + 1];
        const V p0 = spine[i], p1 = spine[i + 1];
        const double r0 = radii[i], r1 = radii[i + 1];
        const float w0 = float(clampTree(h0 / std::max(1.0, H), 0.0, 1.0)) * 0.25f;
        const float w1 = float(clampTree(h1 / std::max(1.0, H), 0.0, 1.0)) * 0.25f;

        if (!st.severed) {
            detail::emitPipeSegment(result.barkLeaf, p0, p1, r0, r1, trunkSides, barkUV,
                                    double(i) * 0.35, 0.35, barkRGBA, i == 0, g.seed,
                                    i == 0 ? 0.0f : w0, w1, windPhase, fu, fv,
                                    false, hinge, st.fallDir, st.fallenAngle);
        } else if (h1 <= clampedCutH) {
            // 完全位于树桩段：风动权严格锁 0 保证树桩扎根纹丝不动。
            detail::emitPipeSegment(result.barkLeaf, p0, p1, r0, r1, trunkSides, barkUV,
                                    double(i) * 0.35, 0.35, barkRGBA, i == 0, g.seed,
                                    0.0f, 0.0f, windPhase, fu, fv,
                                    false, hinge, st.fallDir, st.fallenAngle);
        } else if (h0 >= clampedCutH) {
            detail::emitPipeSegment(result.felledBarkLeaf, p0, p1, r0, r1, trunkSides, barkUV,
                                    double(i) * 0.35, 0.35, barkRGBA, false, g.seed,
                                    0.0f, 0.0f, windPhase, fu, fv,
                                    true, hinge, st.fallDir, st.fallenAngle, cutRadius);
        } else {
            // 跨过切面的主干段：在切面处精确劈成两截。
            detail::emitPipeSegment(result.barkLeaf, p0, hinge, r0, cutRadius, trunkSides, barkUV,
                                    double(i) * 0.35, 0.20, barkRGBA, i == 0, g.seed,
                                    0.0f, 0.0f, windPhase, fu, fv,
                                    false, hinge, st.fallDir, st.fallenAngle, cutRadius);
            detail::emitPipeSegment(result.felledBarkLeaf, hinge, p1, cutRadius, r1, trunkSides, barkUV,
                                    double(i) * 0.35 + 0.15, 0.20, barkRGBA, false, g.seed,
                                    0.0f, 0.0f, windPhase, fu, fv,
                                    true, hinge, st.fallDir, st.fallenAngle, cutRadius);
        }
    }

    // 2. 若已切断，生成精确偏心同心年轮断面（留地树桩顶面 + 倒落树干底面）。
    if (st.severed) {
        detail::buildRingCapMesh(result.stumpCap, st, hinge, cutN, cutRadius, true, false);
        detail::buildRingCapMesh(result.felledCap, st, hinge, cutN, cutRadius, false, true);
    }

    // 3. 黄金角螺旋一级/二级/三级分枝与立体叶簇（幼苗少量嫩枝，古木展开宏伟穹顶）。
    int branchCount = 2;
    int maxDepth = 1;
    if (age >= 3.0) { branchCount = 4; maxDepth = 1; }
    if (age >= 12.0) { branchCount = 6; maxDepth = 2; }
    if (age >= 40.0) { branchCount = 8; maxDepth = 2; }
    if (age >= 85.0) { branchCount = 10; maxDepth = 3; }
    if (g.species == uint8_t(TreeSpecies::Conifer)) branchCount = std::min(16, branchCount + 5);
    if (g.species == uint8_t(TreeSpecies::Shrub)) { branchCount = std::max(4, branchCount); maxDepth = std::min(2, maxDepth); }

    double hs = 1.0, rs = 1.0, cs = 1.0, ap = 0.5;
    speciesMetrics(g.species, hs, rs, cs, ap);
    (void)hs; (void)rs; (void)ap;
    const double startFrac = g.species == uint8_t(TreeSpecies::Conifer) ? 0.24
                           : g.species == uint8_t(TreeSpecies::Shrub) ? 0.14
                           : (0.34 + 0.14 * smoothTree((age - 15.0) / 80.0)); // 古木枝下高逐步抬升

    for (int b = 0; b < branchCount; ++b) {
        const double frac = startFrac + (1.0 - startFrac) * (double(b) / double(std::max(1, branchCount - 1))) * 0.94;
        const double targetH = H * 0.78 * frac;
        V anchor = spine[trunkSegs];
        double anchorR = radii[trunkSegs];
        for (int i = 0; i < trunkSegs; ++i) {
            if (targetH >= heights[i] && targetH <= heights[i + 1]) {
                const double a = (targetH - heights[i]) / std::max(1e-5, heights[i + 1] - heights[i]);
                anchor = spine[i] * (1.0 - a) + spine[i + 1] * a;
                anchorR = radii[i] * (1.0 - a) + radii[i + 1] * a;
                break;
            }
        }
        const double az = g.goldenAngle * double(b) + double(g.seed % 97) * 0.13;
        double elev = (g.species == uint8_t(TreeSpecies::Conifer))
            ? (0.12 - 0.22 * (1.0 - frac))
            : (0.38 + 0.42 * frac * g.apicalDominance);
        V bDir = unit(V{std::cos(az) * std::cos(elev), std::sin(az) * std::cos(elev), std::sin(elev)});
        const double bLen = H * (0.20 + 0.28 * (1.0 - 0.55 * frac)) * cs * g.moistureScale * (0.65 + 0.35 * ageScale);
        const double bRad = std::max(0.014, anchorR * (g.species == uint8_t(TreeSpecies::Conifer) ? 0.36 : 0.48));
        const bool branchIsFelled = st.severed && targetH >= clampedCutH;
        TreeMeshPart& dest = branchIsFelled ? result.felledBarkLeaf : result.barkLeaf;
        detail::buildBranchRecursive(dest, g, rng, anchor, bDir, bLen, bRad, 1, maxDepth,
                                     barkUV, barkRGBA, leafUV, leafRGBA, windPhase, H,
                                     branchIsFelled, hinge, st.fallDir, st.fallenAngle,
                                     st.rootPos, ageScale, cutRadius);
    }

    // 4. 树顶云盖/尖顶收束叶团，保证俯视与逆光仰视都饱满有机。
    {
        const bool topFelled = st.severed;
        TreeMeshPart& dest = topFelled ? result.felledBarkLeaf : result.barkLeaf;
        const int apexCount = age < 3.0 ? 3 : 6;
        const double apexSize = clampTree((0.68 + 1.35 * ageScale) * g.moistureScale, 0.38, 2.65);
        for (int i = 0; i < apexCount; ++i) {
            const double az = g.goldenAngle * double(i);
            const V off = V{std::cos(az), std::sin(az), 0.35 + 0.25 * (i % 2)} * (apexSize * (0.22 + 0.16 * (i % 3)));
            const V lp = spine[trunkSegs] + V{0.0, 0.0, H * 0.10} + off;
            detail::emitLeafCluster(dest, lp, unit(off + V{0.0, 0.0, 0.9}), apexSize,
                                    leafUV, leafRGBA, 1.0f, windPhase + 0.37f, rng,
                                    topFelled, hinge, st.fallDir, st.fallenAngle, cutRadius);
        }
    }

    V tip = spine[trunkSegs] + V{0.0, 0.0, H * 0.22};
    if (st.severed) tip = applyFallTransform(tip, hinge, st.fallDir, st.fallenAngle, cutRadius);
    result.crownTipPos = tip;
    return result;
}

// 砍断活树：记录切面高度、法线、倒落方向，并保存受伤前年份以支持反向时间魔法精确复原。
inline bool chopTree(LivingTreeState& st, double cutH, V cutN, V pushDir) {
    if (st.severed) return false;
    const double H = treeHeightOf(st.genome);
    st.severed = true;
    st.cutHeight = clampTree(cutH, 0.35, std::max(0.55, H * 0.52));
    V n = unit(cutN);
    if (length(n) < 0.2 || n.z < 0.35) n = unit(V{n.x * 0.45, n.y * 0.45, 1.0});
    st.cutNormal = n;
    V fd = V{pushDir.x, pushDir.y, 0.0};
    if (length(fd) < 0.05) fd = V{1.0, 0.25, 0.0};
    st.fallDir = unit(fd);
    st.fallenAngle = 0.02; // 给予初始微小偏角以便重力力矩立刻接管
    st.fallVel = 0.55;
    st.fallSettled = false;
    st.fallImpact = 0.0;
    st.stumpShake = 1.0;
    if (!st.hadOriginalAge) {
        st.hadOriginalAge = true;
        st.severAgeYears = st.genome.ageYears;
        st.preCharAmount = st.charAmount;
    }
    return true;
}

// 时间魔法：正向瞬时催熟为参天古木，反向精确倒退年轮并可让已砍断/焦黑的树复原！
inline void applyTimeMagic(LivingTreeState& st, double deltaYears) {
    if (!std::isfinite(deltaYears) || std::abs(deltaYears) < 1e-6) return;
    st.genome.ageYears = clampTree(st.genome.ageYears + deltaYears, 0.5, st.genome.maxAgeYears);
    st.growthPulse = 1.0;
    if (deltaYears < 0.0) {
        // 反向时间流逝：逐步淡化焦黑，并在回退到受伤前年份或倒退超过 3 年时复原断树。
        st.charAmount = clampTree(st.charAmount + deltaYears * 0.12, 0.0, 1.0);
        if (st.severed && (!st.hadOriginalAge || st.genome.ageYears <= st.severAgeYears - 0.5 || deltaYears <= -2.0)) {
            st.severed = false;
            st.fallenAngle = 0.0;
            st.fallVel = 0.0;
            st.fallSettled = false;
            st.fallImpact = 0.0;
            st.stumpShake = 0.0;
            st.hadOriginalAge = false;
            st.charAmount = 0.0;
        }
    }
}

// 生长魔法：注入生命势能、拉高向光牵引、推进幼树生长与附着爬山虎攀爬。
inline void applyGrowthMagic(LivingTreeState& st, double vitality, V lightBias, double dt = 1.0) {
    if (!std::isfinite(vitality) || vitality <= 0.0 || dt <= 0.0) return;
    st.genome.magicVitality = clampTree(st.genome.magicVitality + vitality * dt * 0.6, 0.0, 2.0);
    st.genome.phototropism = clampTree(st.genome.phototropism + vitality * dt * 0.18, 0.15, 0.85);
    if (length(lightBias) > 0.05) {
        const V b = unit(lightBias);
        st.genome.lightBias = unit(st.genome.lightBias * 0.65 + b * 0.35);
    }
    st.genome.ageYears = clampTree(st.genome.ageYears + vitality * dt * 12.0, 0.5, st.genome.maxAgeYears);
    st.vineProgress = clampTree(st.vineProgress + vitality * dt * 0.52, 0.0, 1.0);
    st.growthPulse = 1.0;
}

// 推进倒落树冠的物理倾倒角速度积分（真实重力力矩 accel ∝ sin(theta) + 触地反弹阻尼）。
inline void stepLivingTree(LivingTreeState& st, double dt) {
    if (!std::isfinite(dt) || dt <= 0.0) return;
    st.stumpShake = std::max(0.0, st.stumpShake - dt * 2.8);
    st.growthPulse = std::max(0.0, st.growthPulse - dt * 1.4);
    st.fallImpact = std::max(0.0, st.fallImpact - dt * 2.0);
    if (!st.severed || st.fallSettled) return;

    const double H = std::max(1.5, treeHeightOf(st.genome));
    const double maxAngle = 1.50; // 倒地时因树冠枝条撑地略低于 90°（约 86°）
    // 重力力矩加速度随倾角正弦递增，树越重惯性越大、倒下越沉稳有力。
    const double gravTorque = (5.4 / std::sqrt(H * 0.25 + 0.8)) * std::sin(std::max(0.14, st.fallenAngle));
    st.fallVel += gravTorque * dt;
    st.fallenAngle += st.fallVel * dt;
    if (st.fallenAngle >= maxAngle) {
        st.fallenAngle = maxAngle;
        if (st.fallVel > 1.0) {
            st.fallImpact = clampTree(st.fallVel / 3.2, 0.25, 1.0);
            st.fallVel = -st.fallVel * 0.19; // 枝冠弹性回弹一次后稳稳静止
        } else {
            st.fallVel = 0.0;
            st.fallSettled = true;
        }
    }
}

// 射线与活树主干圆柱胶囊体求交，供雷闪/挥剑/法术精确选中。
inline bool hitTreeTrunk(const LivingTreeState& st, V rayOrigin, V rayDir, double maxDist,
                         double& outT, V& outHitPos, V& outHitNormal) {
    if (st.severed) return false;
    const V d = unit(rayDir);
    if (length(d) < 0.5) return false;
    const double H = treeHeightOf(st.genome);
    const double r = std::max(0.18, trunkBaseRadius(st.genome) * 1.15);
    const double ox = rayOrigin.x - st.rootPos.x;
    const double oy = rayOrigin.y - st.rootPos.y;
    const double a = d.x * d.x + d.y * d.y;
    if (a < 1e-8) return false;
    const double b = 2.0 * (ox * d.x + oy * d.y);
    const double c = ox * ox + oy * oy - r * r;
    const double disc = b * b - 4.0 * a * c;
    if (disc < 0.0) return false;
    const double sq = std::sqrt(disc);
    double t = (-b - sq) / (2.0 * a);
    if (t < 0.05) t = (-b + sq) / (2.0 * a);
    if (t < 0.05 || t > maxDist) return false;
    const V hit = rayOrigin + d * t;
    if (hit.z < st.rootPos.z - 0.1 || hit.z > st.rootPos.z + H * 0.85) return false;
    outT = t;
    outHitPos = hit;
    outHitNormal = unit(V{hit.x - st.rootPos.x, hit.y - st.rootPos.y, 0.0});
    return true;
}

// 检测 9 号术雷闪的二维射线楔形平面是否横切树干，并返回精确切面高度、法线与倾倒方向。
inline bool wedgeHitsTree(const LivingTreeState& st, V start, V r0, V r1,
                          double& outCutH, V& outCutN, V& outPushDir) {
    if (st.severed) return false;
    const V axis = unit(cross(r0, r1));
    if (length(axis) < 0.9) return false;
    const double H = treeHeightOf(st.genome);
    const double cutMax = std::max(0.65, H * 0.50);
    // 求切面与主干中轴 (rootPos.x, rootPos.y, z) 的交点。
    if (std::abs(axis.z) < 0.28) return false;
    const double zHit = start.z - ((st.rootPos.x - start.x) * axis.x + (st.rootPos.y - start.y) * axis.y) / axis.z;
    const double localH = zHit - st.rootPos.z;
    if (localH < 0.30 || localH > cutMax) return false;
    const V disp = V{st.rootPos.x, st.rootPos.y, zHit} - start;
    const double dist = length(disp);
    if (dist > 36.0 || dist < 0.1) return false;
    const V proj = unit(disp - axis * dot(disp, axis));
    if (dot(r0 + r1, proj) <= 0.0) return false;
    if (dot(cross(r0, proj), axis) < -0.15 || dot(cross(proj, r1), axis) < -0.15) return false;
    outCutH = localH;
    outCutN = axis.z < 0.0 ? -axis : axis;
    outPushDir = unit(V{proj.x, proj.y, 0.0});
    return true;
}

} // namespace ain::flora
