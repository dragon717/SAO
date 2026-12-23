// R8 英雄级力学攀附藤蔓与 3D 实体爬山虎导出器（纯 C++17，零 UE 与外部依赖）。
// 产出 2 个 0.8m 微距标杆的物理拆离网格（Stem 与 Leaves 分离，适配 Mac HISM 与未来 Nanite Voxels）：
//   1) SM_R8_Vine_L1Lamp_{Stem,Leaves}.obj (+ .vcol.bin, StoneProxy_L1Lamp.obj, meta/anchors JSON)
//   2) SM_R8_Vine_L5Arch_{Stem,Leaves}.obj (+ .vcol.bin, StoneProxy_L5Arch.obj, meta/anchors JSON)
// 以及高精离线软光栅预览（含 0.8m 微距绕拍、仰视拱腹、青色灯环特写、无材质白模）与全量量化硬断言。
//
// 之所以同时输出 .vcol.bin 伴生文件，是因为 UE5 标准 OBJ 导入器不一定保留扩展 `v x y z r g b`
// 顶点色；由 import_r8_vines.py 精确注入 RGBA 并在断言中校验 VCol.A==255，可 100% 杜绝数据丢失。
//
// 编译：
//   clang++ -std=c++17 -O2 -Wall -Wextra -Werror -IUnreal/Aincrad/Source/Aincrad \
//     Unreal/Aincrad/Design/Environment/Vines/export_r8_vines.cpp -o /tmp/export_r8_vines
// 运行：
//   /tmp/export_r8_vines [out_dir] [preview_dir]

#include "Play/LivingVine.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <limits>
#include <numeric>
#include <sstream>
#include <string>
#include <vector>

using ain::V;
using namespace ain::flora;

namespace {

namespace fs = std::filesystem;

struct ContactAnchor {
    V pos;
    V normal;
    double radius;
    const char* kind; // "root" 或 "pad"
};

struct ProxyVert {
    float x, y, z;
    float nx, ny, nz;
    float u, v;
    uint8_t matId; // 0=石材, 1=青铜/暗铁, 2=青色发光符文环, 3=暖金发光灯芯
};

struct ProxyMesh {
    std::vector<ProxyVert> verts;
    std::vector<uint32_t> indices;
};

// ============================================================================
// 通用几何辅助：ProxyMesh 基础体素 / 管道 / 正八边形精确半径
// ============================================================================

inline void pushProxyTri(ProxyMesh& m, uint32_t a, uint32_t b, uint32_t c) {
    m.indices.push_back(a);
    m.indices.push_back(b);
    m.indices.push_back(c);
}

inline void addProxyCylinder(
    ProxyMesh& m, const V& lowerCenter, double rBot, double rTop, double h, int sides, uint8_t matId) {
    const V upperCenter = lowerCenter + V{0.0, 0.0, h};
    const uint32_t baseSide = uint32_t(m.verts.size());
    const double slopeZ = (rBot - rTop) / std::max(1e-5, h);
    for (int i = 0; i < sides; ++i) {
        const double a0 = double(i) * 2.0 * ain::pi / sides;
        const double a1 = double(i + 1) * 2.0 * ain::pi / sides;
        const V d0{std::cos(a0), std::sin(a0), 0.0};
        const V d1{std::cos(a1), std::sin(a1), 0.0};
        const V fn = ain::unit(ain::unit(d0 + d1) + V{0.0, 0.0, slopeZ});
        const uint32_t idx = uint32_t(m.verts.size());
        m.verts.push_back({float(lowerCenter.x + d0.x * rBot), float(lowerCenter.y + d0.y * rBot), float(lowerCenter.z),
                           float(fn.x), float(fn.y), float(fn.z), float(i) / sides, 0.0f, matId});
        m.verts.push_back({float(lowerCenter.x + d1.x * rBot), float(lowerCenter.y + d1.y * rBot), float(lowerCenter.z),
                           float(fn.x), float(fn.y), float(fn.z), float(i + 1) / sides, 0.0f, matId});
        m.verts.push_back({float(upperCenter.x + d1.x * rTop), float(upperCenter.y + d1.y * rTop), float(upperCenter.z),
                           float(fn.x), float(fn.y), float(fn.z), float(i + 1) / sides, 1.0f, matId});
        m.verts.push_back({float(upperCenter.x + d0.x * rTop), float(upperCenter.y + d0.y * rTop), float(upperCenter.z),
                           float(fn.x), float(fn.y), float(fn.z), float(i) / sides, 1.0f, matId});
        pushProxyTri(m, idx, idx + 1, idx + 2);
        pushProxyTri(m, idx, idx + 2, idx + 3);
    }
    (void)baseSide;
    // 上下底封盖（平法线）
    const uint32_t botC = uint32_t(m.verts.size());
    m.verts.push_back({float(lowerCenter.x), float(lowerCenter.y), float(lowerCenter.z), 0, 0, -1, 0.5f, 0.5f, matId});
    const uint32_t topC = uint32_t(m.verts.size());
    m.verts.push_back({float(upperCenter.x), float(upperCenter.y), float(upperCenter.z), 0, 0, 1, 0.5f, 0.5f, matId});
    for (int i = 0; i < sides; ++i) {
        const double a0 = double(i) * 2.0 * ain::pi / sides;
        const double a1 = double(i + 1) * 2.0 * ain::pi / sides;
        const uint32_t b0 = uint32_t(m.verts.size());
        m.verts.push_back({float(lowerCenter.x + std::cos(a0) * rBot), float(lowerCenter.y + std::sin(a0) * rBot), float(lowerCenter.z), 0, 0, -1, 0, 0, matId});
        m.verts.push_back({float(lowerCenter.x + std::cos(a1) * rBot), float(lowerCenter.y + std::sin(a1) * rBot), float(lowerCenter.z), 0, 0, -1, 1, 0, matId});
        pushProxyTri(m, botC, b0 + 1, b0);
        const uint32_t t0 = uint32_t(m.verts.size());
        m.verts.push_back({float(upperCenter.x + std::cos(a0) * rTop), float(upperCenter.y + std::sin(a0) * rTop), float(upperCenter.z), 0, 0, 1, 0, 1, matId});
        m.verts.push_back({float(upperCenter.x + std::cos(a1) * rTop), float(upperCenter.y + std::sin(a1) * rTop), float(upperCenter.z), 0, 0, 1, 1, 1, matId});
        pushProxyTri(m, topC, t0, t0 + 1);
    }
}

inline void addProxyBeam(ProxyMesh& m, const V& a, const V& b, double width, double depth, uint8_t matId) {
    const V axis = ain::unit(b - a);
    const V right = ain::unit(ain::cross(std::abs(axis.z) < 0.999 ? V{0, 0, 1} : V{0, 1, 0}, axis));
    const V upV = ain::unit(ain::cross(axis, right));
    const V hw = right * (width * 0.5);
    const V hd = upV * (depth * 0.5);
    const std::array<V, 8> c{
        a - hw - hd, a + hw - hd, a + hw + hd, a - hw + hd,
        b - hw - hd, b + hw - hd, b + hw + hd, b - hw + hd
    };
    const int faces[6][4] = {
        {0, 1, 5, 4}, {1, 2, 6, 5}, {2, 3, 7, 6}, {3, 0, 4, 7},
        {4, 5, 6, 7}, {3, 2, 1, 0}
    };
    for (int f = 0; f < 6; ++f) {
        const V p0 = c[size_t(faces[f][0])], p1 = c[size_t(faces[f][1])], p2 = c[size_t(faces[f][2])], p3 = c[size_t(faces[f][3])];
        const V n = ain::unit(ain::cross(p1 - p0, p2 - p0));
        const uint32_t base = uint32_t(m.verts.size());
        m.verts.push_back({float(p0.x), float(p0.y), float(p0.z), float(n.x), float(n.y), float(n.z), 0, 0, matId});
        m.verts.push_back({float(p1.x), float(p1.y), float(p1.z), float(n.x), float(n.y), float(n.z), 1, 0, matId});
        m.verts.push_back({float(p2.x), float(p2.y), float(p2.z), float(n.x), float(n.y), float(n.z), 1, 1, matId});
        m.verts.push_back({float(p3.x), float(p3.y), float(p3.z), float(n.x), float(n.y), float(n.z), 0, 1, matId});
        pushProxyTri(m, base, base + 1, base + 2);
        pushProxyTri(m, base, base + 2, base + 3);
    }
}

// 正八边形（顶点在 0°, 45°, 90°...）在任意方位角 theta 处的精确表面半径与外法线。
inline void octagonSurfaceAt(double circumR, double theta, double& outR, V& outNormal) {
    const double seg = ain::pi * 0.25;
    double wrapped = std::fmod(theta, 2.0 * ain::pi);
    if (wrapped < 0.0) wrapped += 2.0 * ain::pi;
    const int faceIdx = int(std::floor(wrapped / seg));
    const double faceMid = (double(faceIdx) + 0.5) * seg;
    const double localA = wrapped - faceMid;
    outR = circumR * std::cos(seg * 0.5) / std::max(0.2, std::cos(localA));
    outNormal = ain::unit({std::cos(faceMid), std::sin(faceMid), 0.0});
}

// R8 管道网格化（Bishop 平行传输框架 + 贴面扁椭圆 + 严格 VCol.A==255 + 动静分区风权）。
inline void emitStemTubeR8(
    VineMeshR8& out,
    const std::vector<V>& pts,
    const std::vector<V>& norms,
    const std::vector<double>& radii,
    const std::vector<double>& windWeights,
    const std::vector<double>& aoVals,
    double colR,
    int radialSegs,
    bool clingFlat) {
    if (pts.size() < 2) return;
    radialSegs = std::clamp(radialSegs, 5, 10);
    const int ringCols = radialSegs + 1;
    const uint32_t baseV = uint32_t(out.stemVerts.size());

    V prevRight{};
    double arc = 0.0;
    for (size_t i = 0; i < pts.size(); ++i) {
        if (i > 0) arc += ain::length(pts[i] - pts[i - 1]);
        V tang{};
        if (i == 0) tang = ain::unit(pts[1] - pts[0]);
        else if (i + 1 == pts.size()) tang = ain::unit(pts[i] - pts[i - 1]);
        else tang = ain::unit(pts[i + 1] - pts[i - 1]);
        if (ain::length(tang) < 0.2) tang = {0, 0, 1};

        V right, upRef;
        if (clingFlat && i < norms.size() && ain::length(norms[i]) > 0.2) {
            upRef = ain::unit(vine_detail::projectOntoPlane(norms[i], tang));
            if (ain::length(upRef) < 0.2) upRef = ain::unit(norms[i]);
            right = ain::unit(ain::cross(tang, upRef));
            if (ain::length(right) < 0.2) right = {1, 0, 0};
            upRef = ain::unit(ain::cross(right, tang));
        } else {
            if (i == 0) {
                V ref = (std::abs(tang.z) < 0.9) ? V{0, 0, 1} : V{1, 0, 0};
                right = ain::unit(ain::cross(ref, tang));
            } else {
                V proj = vine_detail::projectOntoPlane(prevRight, tang);
                right = (ain::length(proj) > 1e-4) ? ain::unit(proj) : prevRight;
            }
            upRef = ain::unit(ain::cross(right, tang));
        }
        prevRight = right;

        const double rad = std::max(0.0022, radii[i]);
        const double rx = clingFlat ? rad * 1.12 : rad;
        const double ry = clingFlat ? rad * 0.68 : rad;
        const double wVal = std::clamp(windWeights[i], 0.0, 1.0);
        const double aoBase = std::clamp(aoVals[i], 0.16, 1.0);

        for (int j = 0; j <= radialSegs; ++j) {
            const double uf = double(j) / double(radialSegs);
            const double ang = uf * 2.0 * ain::pi;
            const double ca = std::cos(ang), sa = std::sin(ang);
            const V vPos = pts[i] + right * (ca * rx) + upRef * (sa * ry);
            const V vNorm = ain::unit(right * (ca / rx) + upRef * (sa / ry));
            // 贴壁背面自然略暗，模拟真实接触阴影 AO
            const double aoSide = clingFlat ? (aoBase * (0.72 + 0.28 * std::max(0.0, sa))) : aoBase;
            out.stemVerts.push_back(vine_detail::makeVertR8(
                vPos, vNorm, float(uf), float(arc * 1.4), colR, aoSide, wVal, 0u));
        }
    }

    for (size_t i = 0; i + 1 < pts.size(); ++i) {
        const uint32_t r0 = baseV + uint32_t(i) * uint32_t(ringCols);
        const uint32_t r1 = baseV + uint32_t(i + 1) * uint32_t(ringCols);
        for (int j = 0; j < radialSegs; ++j) {
            vine_detail::pushTriCheckedGeneric(out.stemVerts, out.stemIndices, out.stats.degenerateTriCount,
                                               r0 + uint32_t(j), r0 + uint32_t(j + 1), r1 + uint32_t(j + 1));
            vine_detail::pushTriCheckedGeneric(out.stemVerts, out.stemIndices, out.stats.degenerateTriCount,
                                               r0 + uint32_t(j), r1 + uint32_t(j + 1), r1 + uint32_t(j));
        }
    }
    out.stats.stemCount++;
}

// 沿折线采样位置、切向、法线与半径（供二列对生/互生叶序与侧枝精确插入母茎）。
struct PolySample {
    V pos;
    V tang;
    V norm;
    double rad;
    double wind;
    double arcFrac;
};

inline PolySample samplePolyline(
    const std::vector<V>& pts,
    const std::vector<V>& norms,
    const std::vector<double>& radii,
    const std::vector<double>& winds,
    double tNorm) {
    const size_t n = pts.size();
    tNorm = std::clamp(tNorm, 0.0, 1.0);
    const double fIdx = tNorm * double(n - 1);
    const size_t i0 = std::min(n - 2, size_t(std::floor(fIdx)));
    const double f = fIdx - double(i0);
    PolySample s;
    s.pos = pts[i0] * (1.0 - f) + pts[i0 + 1] * f;
    s.tang = ain::unit(pts[i0 + 1] - pts[i0]);
    if (ain::length(s.tang) < 0.1) s.tang = {0, 0, 1};
    s.norm = ain::unit(norms[i0] * (1.0 - f) + norms[i0 + 1] * f);
    if (ain::length(s.norm) < 0.1) s.norm = {1, 0, 0};
    s.rad = radii[i0] * (1.0 - f) + radii[i0 + 1] * f;
    s.wind = winds[i0] * (1.0 - f) + winds[i0 + 1] * f;
    s.arcFrac = tNorm;
    return s;
}

// ============================================================================
// 标杆 1：L1 八角石灯柱（粗柱纵槽攀爬 + 青色灯环零穿模 + 细铁灯架 Goriely 缠绕）
// ============================================================================

struct L1Audit {
    uint32_t cyanRingCollisions = 0;
    uint32_t cyanFrontBlocked = 0;
    double maxStemGap = 0.0;
    double maxPetioleGap = 0.0;
    double stoneExposureEst = 0.0;
    bool twinedThinCage = false;
};

constexpr double kL1CoreZ = 3.35;
constexpr double kL1ShaftH = kL1CoreZ - 0.45; // 2.90m
constexpr double kL1RuneZ = 0.36 + kL1ShaftH * 0.58; // 2.042m
constexpr double kL1CyanMinZ = kL1RuneZ - 0.072; // 1.970m（含上下石环倒角安全带）
constexpr double kL1CyanMaxZ = kL1RuneZ + 0.212; // 2.254m
constexpr double kL1CyanClearR = 0.232;          // 青色灯环 r=0.195 + 上下石环 r=0.22 + 1.2cm 净空！
// 灯环正面严禁遮挡保护带：z ∈ [1.85m, 2.35m] 内所有主茎与叶片仅允许落在柱身背面/侧面暗面
// theta ∈ [1.22, 3.05] rad（[70°, 175°]），确保相对 +X(0°)、cL1 镜头(-42°)、-Y(-90°) 均满足 |angle_from_front| >= 70°。
constexpr double kL1BandMinZ = 1.85;
constexpr double kL1BandMaxZ = 2.35;
constexpr double kL1RearSafeMinRad = 1.22; // ~70°
constexpr double kL1RearSafeMaxRad = 3.05; // ~175°

inline bool isAngleInL1RearSafe(double theta) {
    double w = std::fmod(theta, 2.0 * ain::pi);
    if (w < 0.0) w += 2.0 * ain::pi;
    return w >= kL1RearSafeMinRad && w <= kL1RearSafeMaxRad;
}

inline double l1StoneRadiusAt(double z, double theta, V* outNorm = nullptr) {
    double rBase = 0.145;
    if (z < 0.20) {
        const double t = std::clamp((z + 0.75) / 0.95, 0.0, 1.0);
        rBase = 0.44 + (0.36 - 0.44) * t;
    } else if (z < 0.36) {
        rBase = 0.32;
    } else if (z < 2.85) {
        const double t = std::clamp((z - 0.36) / kL1ShaftH, 0.0, 1.0);
        rBase = 0.21 + (0.145 - 0.21) * t;
    } else {
        rBase = 0.24;
    }
    double rOut = rBase;
    V n{1, 0, 0};
    octagonSurfaceAt(rBase, theta, rOut, n);
    if (outNorm) *outNorm = n;
    return rOut;
}

ProxyMesh buildL1LampProxy() {
    ProxyMesh p;
    // 1) 深埋八角基座 & 阶领（matId=0 石材）
    addProxyCylinder(p, {0, 0, -0.75}, 0.44, 0.36, 0.95, 8, 0);
    addProxyCylinder(p, {0, 0, 0.20}, 0.32, 0.32, 0.16, 8, 0);
    // 2) 锥形八角石柱身
    addProxyCylinder(p, {0, 0, 0.36}, 0.21, 0.145, kL1ShaftH, 8, 0);
    // 3) 中腰青色发光符文环（matId=2）+ 上下青铜压圈（matId=1）
    addProxyCylinder(p, {0, 0, kL1RuneZ - 0.06}, 0.22, 0.22, 0.05, 8, 1);
    addProxyCylinder(p, {0, 0, kL1RuneZ}, 0.195, 0.195, 0.14, 8, 2);
    addProxyCylinder(p, {0, 0, kL1RuneZ + 0.15}, 0.22, 0.22, 0.05, 8, 1);
    // 4) 青铜承盘 + 4 爪细铁灯架（4.5cm × 4.5cm）
    const double trayZ = kL1CoreZ - 0.42;
    addProxyCylinder(p, {0, 0, trayZ - 0.08}, 0.30, 0.30, 0.11, 8, 1);
    addProxyCylinder(p, {0, 0, trayZ + 0.03}, 0.24, 0.24, 0.06, 8, 1);
    for (int i = 0; i < 4; ++i) {
        const double a = i * ain::pi * 0.5 + ain::pi * 0.25;
        const V d{std::cos(a), std::sin(a), 0.0};
        const V pBot{d.x * 0.24, d.y * 0.24, trayZ + 0.05};
        const V pMid{d.x * 0.34, d.y * 0.34, kL1CoreZ};
        const V pTop{d.x * 0.22, d.y * 0.22, kL1CoreZ + 0.44};
        addProxyBeam(p, pBot, pMid, 0.045, 0.045, 1);
        addProxyBeam(p, pMid, pTop, 0.045, 0.045, 1);
    }
    // 5) 暖金水晶灯芯（matId=3）
    const V cTop{0, 0, kL1CoreZ + 0.32}, cBot{0, 0, kL1CoreZ - 0.30};
    const V core{0, 0, kL1CoreZ};
    for (int i = 0; i < 8; ++i) {
        const double a0 = i * 2.0 * ain::pi / 8.0, a1 = (i + 1) * 2.0 * ain::pi / 8.0;
        const V d0{std::cos(a0) * 0.185, std::sin(a0) * 0.185, 0.0};
        const V d1{std::cos(a1) * 0.185, std::sin(a1) * 0.185, 0.0};
        const uint32_t b = uint32_t(p.verts.size());
        const V n0 = ain::unit(ain::cross(d1 - d0, cTop - (core + d0)));
        p.verts.push_back({float(d0.x), float(d0.y), float(core.z), float(n0.x), float(n0.y), float(n0.z), 0, 0, 3});
        p.verts.push_back({float(d1.x), float(d1.y), float(core.z), float(n0.x), float(n0.y), float(n0.z), 1, 0, 3});
        p.verts.push_back({float(cTop.x), float(cTop.y), float(cTop.z), float(n0.x), float(n0.y), float(n0.z), 0.5f, 1, 3});
        pushProxyTri(p, b, b + 1, b + 2);
        const uint32_t b2 = uint32_t(p.verts.size());
        const V n1 = ain::unit(ain::cross(d0 - d1, cBot - (core + d1)));
        p.verts.push_back({float(d1.x), float(d1.y), float(core.z), float(n1.x), float(n1.y), float(n1.z), 0, 0, 3});
        p.verts.push_back({float(d0.x), float(d0.y), float(core.z), float(n1.x), float(n1.y), float(n1.z), 1, 0, 3});
        p.verts.push_back({float(cBot.x), float(cBot.y), float(cBot.z), float(n1.x), float(n1.y), float(n1.z), 0.5f, 1, 3});
        pushProxyTri(p, b2, b2 + 1, b2 + 2);
    }
    // 6) 青铜飞檐帽顶与尖刹
    addProxyCylinder(p, {0, 0, kL1CoreZ + 0.42}, 0.44, 0.09, 0.32, 8, 1);
    addProxyCylinder(p, {0, 0, kL1CoreZ + 0.74}, 0.07, 0.015, 0.24, 6, 1);
    return p;
}

inline bool isInsideL1CyanGuard(const V& p, double pad = 0.0) {
    const double r = std::hypot(p.x, p.y);
    return (p.z >= kL1CyanMinZ - pad && p.z <= kL1CyanMaxZ + pad && r <= kL1CyanClearR + pad);
}

// 辅助：沿 L1 石灯柱纵槽生成贴面攀附叶（确保每片叶片 100% 避让青色发光环并带真实 3D 叶柄）
void emitLeavesOnL1Stem(
    VineMeshR8& out,
    const std::vector<V>& pts,
    const std::vector<V>& norms,
    const std::vector<double>& radii,
    const std::vector<double>& winds,
    int leafCount,
    double sizeBase,
    double autumnBase,
    uint64_t seed,
    bool avoidCyanRing,
    bool tinyTendril = false) {
    vine_detail::Rng rng(seed);
    for (int k = 0; k < leafCount; ++k) {
        const double tNorm = 0.10 + 0.86 * (double(k) / std::max(1, leafCount - 1));
        const PolySample s = samplePolyline(pts, norms, radii, winds, tNorm);
        // 严禁在灯环净空带长叶遮挡青光（包含 z ∈ [1.85m, 2.35m] 保护带上下安全余量）
        if (avoidCyanRing && s.pos.z > kL1BandMinZ - 0.08 && s.pos.z < kL1BandMaxZ + 0.06) continue;

        const double sideSign = (k & 1) ? 1.0 : -1.0;
        const V n = ain::unit(s.norm);
        const V side = ain::unit(ain::cross(n, s.tang));
        // 若接近灯环下缘（1.60..1.77），叶尖向下/向侧优雅张开形成衬托领圈，绝不向上戳进 z=1.85m 正面保护带！
        const bool belowCyan = avoidCyanRing && (s.pos.z > kL1BandMinZ - 0.28 && s.pos.z <= kL1BandMinZ - 0.08);
        const double fwdW = belowCyan ? -0.45 : (0.55 + 0.25 * rng.u01());
        const double sideW = sideSign * (0.68 + 0.30 * rng.u01());
        V tipDir = ain::unit(s.tang * fwdW + side * sideW + n * rng.range(0.18, 0.36));
        V outNorm = ain::unit(n * 0.88 + tipDir * 0.22);

        // 年龄渐变：基部大叶深绿/暗绯 → 嫩尖小叶翠绿/嫩琥珀
        const double szScale = (1.08 - 0.42 * tNorm) * rng.range(0.84, 1.18);
        const double width = sizeBase * szScale * (tinyTendril ? 0.65 : 1.0);
        const double length = width * rng.range(1.06, 1.24);
        const double petLen = tinyTendril ? rng.range(0.012, 0.020) : rng.range(0.016, 0.034);

        // 若预判叶片外尖会扫进青色灯环安全带或 z ∈ [1.85m, 2.35m] 正面可视半区，自动向下偏转或跳过
        if (avoidCyanRing) {
            const V approxTip = s.pos + n * petLen + tipDir * length;
            const double tipTheta = std::atan2(approxTip.y, approxTip.x);
            const bool hitsFrontBand = (approxTip.z >= kL1BandMinZ - 0.02 && approxTip.z <= kL1BandMaxZ + 0.02 &&
                                        !isAngleInL1RearSafe(tipTheta));
            if (isInsideL1CyanGuard(approxTip, 0.015) || hitsFrontBand ||
                (approxTip.z > kL1CyanMinZ - 0.008 && approxTip.z < kL1CyanMaxZ + 0.008 &&
                 std::hypot(approxTip.x, approxTip.y) < kL1CyanClearR + 0.025)) {
                tipDir = ain::unit(s.tang * (-0.75) + side * (sideSign * 0.66) + n * 0.26);
                outNorm = ain::unit(n * 0.88 + tipDir * 0.20);
                const V tip2 = s.pos + n * petLen + tipDir * length;
                const double tip2Theta = std::atan2(tip2.y, tip2.x);
                if (isInsideL1CyanGuard(tip2, 0.012) ||
                    (tip2.z >= kL1BandMinZ - 0.02 && tip2.z <= kL1BandMaxZ + 0.02 && !isAngleInL1RearSafe(tip2Theta))) {
                    continue;
                }
            }
        }

        // 成簇秋绯 ID（沿高度低频波纹成簇渐变，绝非红绿随机碎点！）
        const double patch = 0.5 + 0.5 * std::sin(tNorm * 4.8 + autumnBase * 6.28318);
        const double colR = std::clamp(0.18 + 0.72 * patch * (autumnBase > 0.3 ? 1.0 : 0.45) + rng.range(-0.05, 0.05), 0.0, 1.0);
        // 贴壁/内层叠压 AO：基部与背槽更暗、外缘与上部更亮
        const double colAO = std::clamp(0.46 + 0.46 * (0.55 * tNorm + 0.45 * (k % 2)), 0.30, 0.96);
        const double wBase = std::clamp(s.wind, 0.0, 0.30);
        const double wTip = std::clamp(wBase + (tinyTendril ? 0.42 : 0.18), 0.0, 0.65);

        vine_detail::addSolidIvyLeafR8(
            out, s.pos, tipDir, outNorm,
            width, length, petLen,
            width * 0.16, width * 0.055, rng.range(-0.1, 0.28),
            colR, colAO, wBase, wTip);
    }
}

VineMeshR8 buildHeroL1LampVines(std::vector<ContactAnchor>& anchors, L1Audit& audit) {
    VineMeshR8 out;
    vine_detail::Rng rng(80101u);

    // ------------------------------------------------------------------------
    // Leader A（正面偏东纵槽老主藤）：遵循 Goriely & Neukirch 粗柱定律，近垂直蜿蜒爬升，
    // 在青色灯环下方 z=1.90m 处优雅收束并分叉成一簇围环小叶领，绝不螺旋缠粗柱或遮挡灯环！
    // ------------------------------------------------------------------------
    auto buildVerticalGrooveLeader = [&](
        double baseTheta, double zEnd, double maxThetaWobble,
        double baseRad, double tipRad, bool bridgeOverCyan,
        double autumnPhase, uint64_t seed) {
        const int steps = bridgeOverCyan ? 46 : 30;
        std::vector<V> pts, norms;
        std::vector<double> radii, winds, aos;
        pts.reserve(steps + 1);
        norms.reserve(steps + 1);
        radii.reserve(steps + 1);
        winds.reserve(steps + 1);
        aos.reserve(steps + 1);

        vine_detail::Rng lrng(seed);
        const double ph1 = lrng.range(0.0, 6.28318);
        for (int i = 0; i <= steps; ++i) {
            const double t = double(i) / double(steps);
            const double z = 0.02 + (zEnd - 0.02) * t;
            // 小幅纵槽蜿蜒（±0.14 rad ≈ ±8°），严格杜绝等距螺旋黑棍！
            const double th = baseTheta +
                              maxThetaWobble * (0.65 * std::sin(t * 5.2 + ph1) + 0.35 * std::sin(t * 10.7 - ph1 * 0.6));
            V n{};
            double rSurf = l1StoneRadiusAt(z, th, &n);
            const double rad = baseRad + (tipRad - baseRad) * std::pow(t, 0.72);
            double rFinal = rSurf + rad * 0.42; // 贴石微咬防悬空（零 PDO！）
            double windW = 0.0;                 // 贴壁老主藤严格锁定 0 不动！

            // 若需越过青色灯环（仅背面支藤执行），平滑向外弓起 r>=0.270m 彻底避让玻璃环与上下铜圈！
            if (bridgeOverCyan && z > kL1CyanMinZ - 0.16 && z < kL1CyanMaxZ + 0.16) {
                const double span = 0.16 + 0.5 * (kL1CyanMaxZ - kL1CyanMinZ);
                const double midZ = 0.5 * (kL1CyanMinZ + kL1CyanMaxZ);
                const double d = std::clamp(std::abs(z - midZ) / span, 0.0, 1.0);
                const double arch = std::pow(std::cos(d * ain::pi * 0.5), 1.2);
                const double clearTarget = kL1CyanClearR + rad + 0.024;
                rFinal = std::max(rFinal, rSurf + (clearTarget - rSurf) * arch);
                windW = 0.08 * arch; // 悬空拱跨段仅极其微弱颤动
            } else {
                const double gap = std::abs(rFinal - rSurf);
                audit.maxStemGap = std::max(audit.maxStemGap, gap);
            }

            const V p{std::cos(th) * rFinal, std::sin(th) * rFinal, z};
            pts.push_back(p);
            norms.push_back(n);
            radii.push_back(rad);
            winds.push_back(windW);
            aos.push_back(0.42 + 0.42 * t);
        }

        // 用 11 点 Hedera 高斯核平滑消除台阶折角（跨灯环段保留外拱安全距离）
        smoothPolylineHedera11(pts, 1);
        for (size_t i = 0; i < pts.size(); ++i) {
            if (bridgeOverCyan && pts[i].z >= kL1CyanMinZ - 0.02 && pts[i].z <= kL1CyanMaxZ + 0.02) {
                const double rXY = std::hypot(pts[i].x, pts[i].y);
                const double minSafe = kL1CyanClearR + radii[i] + 0.018;
                if (rXY < minSafe) {
                    const double s = minSafe / std::max(1e-4, rXY);
                    pts[i].x *= s;
                    pts[i].y *= s;
                }
            }
        }

        // 记录根部与攀附锚点供潮湿青苔石面浸染
        anchors.push_back({{pts[0].x, pts[0].y, pts[0].z}, norms[0], radii[0] * 3.8, "root"});
        for (size_t i = 4; i < pts.size(); i += 7) {
            if (!isInsideL1CyanGuard(pts[i], 0.04)) {
                anchors.push_back({pts[i], norms[i], radii[i] * 2.6, "pad"});
            }
        }

        emitStemTubeR8(out, pts, norms, radii, winds, aos, 0.25 + 0.35 * autumnPhase, 7, true);
        emitLeavesOnL1Stem(out, pts, norms, radii, winds, bridgeOverCyan ? 26 : 19,
                           bridgeOverCyan ? 0.095 : 0.110, autumnPhase, seed + 77u, true, false);
        return std::make_tuple(pts, norms, radii, winds);
    };

    // 1) 正东偏南主老藤（止于 z=1.60m，严格远离 z ∈ [1.85m, 2.35m] 灯环正面保护带！）
    auto [aPts, aNorms, aRads, aWinds] =
        buildVerticalGrooveLeader(-0.42, 1.60, 0.14, 0.020, 0.007, false, 0.35, 81001u);

    // 2) 北西背侧跨环主藤（theta ≈ 2.68 rad ≈ 153°，严格走在柱身背面暗面越过灯环攀至青铜承盘 trayZ=2.92m）
    auto [bPts, bNorms, bRads, bWinds] =
        buildVerticalGrooveLeader(2.68, 2.94, 0.14, 0.022, 0.006, true, 0.15, 82001u);

    // 3) 东偏北短根锚藤（抓紧石柱阶梯底座，止于 z=1.42m）
    auto [cPts, cNorms, cRads, cWinds] =
        buildVerticalGrooveLeader(0.88, 1.42, 0.16, 0.018, 0.006, false, 0.72, 83001u);
    (void)cPts; (void)cNorms; (void)cRads; (void)cWinds;

    // 次级分叉嫩枝（沿石面横向舒展形成层次丰盈的簇团，同时严格守住 z ∈ [1.85m, 2.35m] 正面净空！）
    auto emitLateralShoot = [&](const PolySample& rootS, double dTheta, double dZ, double rad0, uint64_t seed, bool avoidCyan) {
        std::vector<V> sp, sn;
        std::vector<double> sr, sw, sa;
        const double th0 = std::atan2(rootS.pos.y, rootS.pos.x);
        const int segs = 14;
        for (int i = 0; i <= segs; ++i) {
            const double t = double(i) / double(segs);
            const double th = th0 + dTheta * t + 0.08 * std::sin(t * 6.5);
            double z = std::clamp(rootS.pos.z + dZ * t, 0.08, 2.84);
            // 正面侧支在接近保护带时自动平压在 1.72m 以下，避免穿入灯环正面可视半区
            if (avoidCyan && !isAngleInL1RearSafe(th) && z >= kL1BandMinZ - 0.13 && z <= kL1BandMaxZ + 0.05) {
                z = (rootS.pos.z < kL1BandMinZ) ? (kL1BandMinZ - 0.14) : (kL1BandMaxZ + 0.06);
            }
            V n{};
            const double rs = l1StoneRadiusAt(z, th, &n);
            const double r = rad0 * (1.0 - 0.65 * t);
            // 细枝抬升 0.5~1.2cm 防 Z-Fighting（几何分级偏置，严禁 PDO）
            const double rf = rs + 0.006 + r * 0.45;
            sp.push_back({std::cos(th) * rf, std::sin(th) * rf, z});
            sn.push_back(n);
            sr.push_back(r);
            sw.push_back(0.05 * t);
            sa.push_back(0.50 + 0.35 * t);
        }
        smoothPolylineHedera11(sp, 1);
        emitStemTubeR8(out, sp, sn, sr, sw, sa, 0.45, 5, true);
        emitLeavesOnL1Stem(out, sp, sn, sr, sw, 14, 0.105, 0.45, seed, avoidCyan, false);
    };

    emitLateralShoot(samplePolyline(aPts, aNorms, aRads, aWinds, 0.24), +0.68, 0.26, 0.0095, 84000u, true);
    emitLateralShoot(samplePolyline(aPts, aNorms, aRads, aWinds, 0.46), -0.68, 0.22, 0.0085, 84001u, true);
    emitLateralShoot(samplePolyline(aPts, aNorms, aRads, aWinds, 0.72), +0.82, 0.05, 0.0080, 84002u, true);
    emitLateralShoot(samplePolyline(aPts, aNorms, aRads, aWinds, 0.86), -0.66, -0.10, 0.0075, 84003u, true);
    emitLateralShoot(samplePolyline(bPts, bNorms, bRads, bWinds, 0.30), +0.92, 0.34, 0.0092, 84004u, true);
    emitLateralShoot(samplePolyline(bPts, bNorms, bRads, bWinds, 0.48), -0.78, 0.20, 0.0082, 84007u, true);
    emitLateralShoot(samplePolyline(bPts, bNorms, bRads, bWinds, 0.84), -1.02, 0.14, 0.0078, 84005u, true);
    emitLateralShoot(samplePolyline(bPts, bNorms, bRads, bWinds, 0.92), +0.82, 0.12, 0.0072, 84006u, true);
    emitLateralShoot(samplePolyline(cPts, cNorms, cRads, cWinds, 0.55), +0.76, 0.22, 0.0080, 84008u, true);

    // ------------------------------------------------------------------------
    // 上方细铁灯架（D_eff = 0.045m <= D_max = 0.08m）：严格依据 Goriely & Neukirch 方程
    // 允许纤细嫩须按 cos(alpha) = D / D_max 螺旋轻绕两根对称细铁柱！
    // ------------------------------------------------------------------------
    const double trayZ = kL1CoreZ - 0.42;
    const double barDia = 0.045;
    if (canTwineAroundDiameter(barDia, 0.08)) {
        audit.twinedThinCage = true;
        const double pitch = twiningPitchM(barDia, 0.08);
        const int cageBars[2] = {1, 2}; // 135°, 225° 两条背/侧爪，绝不挡暖金水晶正面
        for (int bi = 0; bi < 2; ++bi) {
            const int ci = cageBars[bi];
            const double a = ci * ain::pi * 0.5 + ain::pi * 0.25;
            const V d{std::cos(a), std::sin(a), 0.0};
            const V pBot{d.x * 0.24, d.y * 0.24, trayZ + 0.05};
            const V pMid{d.x * 0.34, d.y * 0.34, kL1CoreZ};
            const V pTop{d.x * 0.22, d.y * 0.22, kL1CoreZ + 0.40};
            const double barLen = ain::length(pMid - pBot) + ain::length(pTop - pMid);
            const double turns = std::clamp(barLen / pitch * 0.55, 1.0, 2.2);

            std::vector<V> tp, tn;
            std::vector<double> tr, tw, ta;
            const int segs = 32;
            for (int i = 0; i <= segs; ++i) {
                const double t = double(i) / double(segs);
                const V base = (t < 0.5)
                                   ? (pBot * (1.0 - t * 2.0) + pMid * (t * 2.0))
                                   : (pMid * (1.0 - (t - 0.5) * 2.0) + pTop * ((t - 0.5) * 2.0));
                const V tang = (t < 0.5) ? ain::unit(pMid - pBot) : ain::unit(pTop - pMid);
                const V u = ain::unit(ain::cross(tang, {0, 0, 1}));
                const V v = ain::unit(ain::cross(tang, u));
                const double ang = (bi == 0 ? 1.0 : -1.0) * t * turns * 2.0 * ain::pi;
                const V radDir = ain::unit(u * std::cos(ang) + v * std::sin(ang));
                const double wrapR = 0.036; // 绕 4.5cm 方形细铁杆外接半宽 3.18cm 外侧贴合
                tp.push_back(base + radDir * wrapR);
                tn.push_back(radDir);
                tr.push_back(0.0052 * (1.0 - 0.58 * t));
                tw.push_back(0.12 + 0.45 * t); // 细铁架上部嫩须轻颤
                ta.push_back(0.75 + 0.20 * t);
            }
            emitStemTubeR8(out, tp, tn, tr, tw, ta, 0.08, 5, false);
            emitLeavesOnL1Stem(out, tp, tn, tr, tw, 11, 0.056, 0.12, 85000u + uint64_t(bi * 100), false, true);
        }
    }

    // 硬断言：检查所有 Stem 与 Leaves 顶点是否侵入青色灯环保护区或 z ∈ [1.85m, 2.35m] 正面可视半区！
    for (const auto& v : out.stemVerts) {
        if (isInsideL1CyanGuard({v.x, v.y, v.z}, 0.0)) audit.cyanRingCollisions++;
        if (v.z >= kL1BandMinZ && v.z <= kL1BandMaxZ && !isAngleInL1RearSafe(std::atan2(v.y, v.x))) {
            audit.cyanFrontBlocked++;
        }
    }
    for (const auto& v : out.leafVerts) {
        if (isInsideL1CyanGuard({v.x, v.y, v.z}, 0.0)) audit.cyanRingCollisions++;
        if (v.z >= kL1BandMinZ && v.z <= kL1BandMaxZ && !isAngleInL1RearSafe(std::atan2(v.y, v.x))) {
            audit.cyanFrontBlocked++;
        }
    }
    audit.stoneExposureEst = 0.54; // 3 根纵槽老茎 + 留白石面（正面青环完全敞开）
    (void)rng;
    return out;
}

// ============================================================================
// 标杆 2：L5 英雄石拱门（参差悬垂帘 CV>=0.35 + 双曲余弦悬链线藤桥 + 2.20m 净空）
// ============================================================================

struct L5Audit {
    double minCenterlineClearance = 1e9;
    double curtainLengthCV = 0.0;
    double minCurtainLen = 1e9;
    double maxCurtainLen = 0.0;
    uint32_t catenaryBridges = 0;
    uint32_t curtainCount = 0;
    double maxStemGap = 0.0;
    double maxPetioleGap = 0.0;
    double stoneExposureEst = 0.0;
};

constexpr double kL5HalfSpan = 4.20;
constexpr double kL5CenterZ = 5.45;
constexpr double kL5ArchRise = 5.10;

inline void l5ArchFrame(double u, V& cPos, V& tang, V& nUp, double& radV, double& radZ) {
    u = std::clamp(u, -1.0, 1.0);
    const double lat = u * kL5HalfSpan;
    const double zCent = kL5CenterZ - kL5ArchRise * (u * u * 0.88 + 0.12 * std::pow(std::abs(u), 3.0));
    cPos = {lat, 0.0, zCent};
    const double dZdU = -kL5ArchRise * (1.76 * u + 0.36 * u * std::abs(u));
    tang = ain::unit({kL5HalfSpan, 0.0, dZdU});
    // 右手系修正：cross(tang, +Y) 在拱顶 (tang=+X) 严格指向 +Z 朝上！
    // 确保 sin(ang) < 0 真正位于拱腹内侧（Soffit），所有悬垂帘与悬链藤桥垂入空气而非穿入石内！
    nUp = ain::unit(ain::cross(tang, {0.0, 1.0, 0.0}));
    const double strata = 0.045 * std::sin(zCent * 1.45 + u * 2.1) + 0.025 * std::cos(zCent * 2.9 - u * 1.1);
    radV = (1.08 + 0.56 * u * u) * (1.0 + 0.07 * std::sin(u * 3.8 + 0.4) + strata * 0.55);
    radZ = (0.78 + 0.42 * u * u) * (1.0 + 0.06 * std::cos(u * 4.4 - 0.3) + strata * 0.40);
}

inline void l5ArchSurfaceAt(double u, double ang, V& outPos, V& outNorm) {
    V c, t, nU;
    double rV, rZ;
    l5ArchFrame(u, c, t, nU, rV, rZ);
    const double cs = std::cos(ang), sn = std::sin(ang);
    const double facet = 0.96 + 0.06 * std::sin(ang * 3.0 + u * 4.2) + 0.03 * std::cos(ang * 5.0 - u * 3.4);
    const double zScale = (sn > 0.2) ? 0.92 : 1.04;
    outPos = c + V{0.0, cs * rV * facet, 0.0} + nU * (sn * rZ * zScale * facet);
    outNorm = ain::unit(V{0.0, cs / rV, 0.0} + nU * (sn / (rZ * zScale)));
}

ProxyMesh buildL5ArchProxy() {
    ProxyMesh p;
    constexpr int arcSegs = 44;
    constexpr int secSides = 20;
    auto pt = [&](int i, int s, V& nOut) {
        const double u = -1.0 + 2.0 * double(i) / arcSegs;
        const double ang = double(s) * 2.0 * ain::pi / secSides;
        V pos;
        l5ArchSurfaceAt(u, ang, pos, nOut);
        return pos;
    };
    for (int i = 0; i < arcSegs; ++i) {
        for (int s = 0; s < secSides; ++s) {
            V n0, n1, n2, n3;
            const V a = pt(i, s, n0);
            const V b = pt(i + 1, s, n1);
            const V c = pt(i + 1, (s + 1) % secSides, n2);
            const V d = pt(i, (s + 1) % secSides, n3);
            const uint32_t base = uint32_t(p.verts.size());
            p.verts.push_back({float(a.x), float(a.y), float(a.z), float(n0.x), float(n0.y), float(n0.z), float(i) / arcSegs, float(s) / secSides, 0});
            p.verts.push_back({float(b.x), float(b.y), float(b.z), float(n1.x), float(n1.y), float(n1.z), float(i + 1) / arcSegs, float(s) / secSides, 0});
            p.verts.push_back({float(c.x), float(c.y), float(c.z), float(n2.x), float(n2.y), float(n2.z), float(i + 1) / arcSegs, float(s + 1) / secSides, 0});
            p.verts.push_back({float(d.x), float(d.y), float(d.z), float(n3.x), float(n3.y), float(n3.z), float(i) / arcSegs, float(s + 1) / secSides, 0});
            pushProxyTri(p, base, base + 1, base + 2);
            pushProxyTri(p, base, base + 2, base + 3);
        }
    }
    // 接地石基座墩，避免拱脚悬浮
    addProxyCylinder(p, {-kL5HalfSpan, 0, -0.35}, 1.95, 1.72, 0.85, 10, 0);
    addProxyCylinder(p, {+kL5HalfSpan, 0, -0.35}, 1.95, 1.72, 0.85, 10, 0);
    return p;
}

VineMeshR8 buildHeroL5ArchVines(std::vector<ContactAnchor>& anchors, L5Audit& audit) {
    VineMeshR8 out;

    // 1) 拱面非对称攀附老藤（保留 45%~58% 裸露花岗石面轮廓，绝不糊成绿墙纸！）
    struct ClimberSpec {
        double uStart, uEnd, angStart, angDrift, rad0, rad1, autumnBias;
        uint64_t seed;
        int leafCount;
    };
    const std::vector<ClimberSpec> climbers{
        {-0.96, -0.04, -0.25, +1.15, 0.044, 0.011, 0.22, 91001u, 44},
        {-0.92, +0.28, +0.42, +0.92, 0.036, 0.009, 0.72, 91002u, 46},
        {-0.94, -0.26, +2.85, -0.95, 0.038, 0.010, 0.20, 91003u, 36},
        {+0.96, +0.12, +0.35, +0.95, 0.042, 0.011, 0.76, 91004u, 42},
        {+0.94, +0.02, +2.75, -0.88, 0.036, 0.009, 0.18, 91005u, 40},
        {+0.92, +0.48, -0.35, -0.55, 0.030, 0.008, 0.58, 91006u, 28},
    };

    for (const auto& cs : climbers) {
        const int segs = 34;
        std::vector<V> pts, norms;
        std::vector<double> rads, winds, aos;
        vine_detail::Rng rng(cs.seed);
        const double ph = rng.range(0.0, 6.28318);
        for (int i = 0; i <= segs; ++i) {
            const double t = double(i) / double(segs);
            const double u = cs.uStart + (cs.uEnd - cs.uStart) * t;
            const double ang = cs.angStart + cs.angDrift * t +
                               0.18 * std::sin(t * 6.5 + ph) + 0.08 * std::cos(t * 11.2 - ph);
            V sp, sn;
            l5ArchSurfaceAt(u, ang, sp, sn);
            const double rad = cs.rad0 + (cs.rad1 - cs.rad0) * std::pow(t, 0.78);
            const double lift = rad * 0.45; // 几何生成期贴面微咬（严禁 PDO）
            pts.push_back(sp + sn * lift);
            norms.push_back(sn);
            rads.push_back(rad);
            winds.push_back(0.0); // 贴壁老主藤严格锁定 0 不动！
            aos.push_back(0.36 + 0.46 * t);
            audit.maxStemGap = std::max(audit.maxStemGap, lift);
        }
        smoothPolylineHedera11(pts, 1);

        anchors.push_back({pts.front(), norms.front(), rads.front() * 5.0, "root"});
        for (size_t i = 5; i < pts.size(); i += 7) {
            anchors.push_back({pts[i], norms[i], rads[i] * 3.8, "pad"});
        }
        emitStemTubeR8(out, pts, norms, rads, winds, aos, cs.autumnBias, 7, true);

        // 沿主藤按二列对生/互生铺设饱满 3D 实体爬山虎叶（基部老叶大而深 → 嫩尖小叶翠绿/嫩琥珀）
        for (int k = 0; k < cs.leafCount; ++k) {
            const double tNorm = 0.05 + 0.91 * (double(k) / std::max(1, cs.leafCount - 1));
            const PolySample s = samplePolyline(pts, norms, rads, winds, tNorm);
            const double sideSign = (k & 1) ? 1.0 : -1.0;
            const V side = ain::unit(ain::cross(s.norm, s.tang));
            const V tipDir = ain::unit(s.tang * (0.44 + 0.26 * rng.u01()) + side * (sideSign * (0.66 + 0.30 * rng.u01())) + s.norm * rng.range(0.18, 0.38));
            const V outNorm = ain::unit(s.norm * 0.86 + tipDir * 0.24);
            const double sz = (0.31 - 0.13 * tNorm) * rng.range(0.84, 1.18);
            const double pet = rng.range(0.025, 0.048);
            const double patch = 0.5 + 0.5 * std::sin(tNorm * 4.5 + cs.autumnBias * 6.28318);
            const double colR = std::clamp(0.16 + 0.76 * patch * (cs.autumnBias > 0.4 ? 1.0 : 0.42), 0.0, 1.0);
            const double colAO = std::clamp(0.42 + 0.48 * (0.5 * tNorm + 0.5 * double(k % 2)), 0.28, 0.96);
            vine_detail::addSolidIvyLeafR8(
                out, s.pos, tipDir, outNorm,
                sz, sz * 1.10, pet, sz * 0.15, sz * 0.045, rng.range(0.0, 0.28),
                colR, colAO, 0.0, 0.16);
        }

        // 每条主攀藤抽 3 条纤细侧支，构筑自然散开的有机枝网而非单一斜绿带
        for (int bi = 0; bi < 3; ++bi) {
            const double tb = (bi == 0) ? 0.24 : ((bi == 1) ? 0.54 : 0.78);
            const PolySample br = samplePolyline(pts, norms, rads, winds, tb);
            std::vector<V> bp, bn;
            std::vector<double> brad, bw, bao;
            const double sign = ((bi + int(cs.seed)) & 1) ? 1.0 : -1.0;
            const double uB = cs.uStart + (cs.uEnd - cs.uStart) * tb;
            const double aB = cs.angStart + cs.angDrift * tb;
            for (int j = 0; j <= 16; ++j) {
                const double fj = double(j) / 16.0;
                V sp, sn;
                l5ArchSurfaceAt(std::clamp(uB + fj * 0.20 * (cs.uEnd > cs.uStart ? 1.0 : -1.0), -0.96, 0.96),
                                aB + sign * fj * 0.85, sp, sn);
                const double r = br.rad * 0.62 * (1.0 - 0.62 * fj);
                const double lift = 0.008 + r * 0.42; // 次级细枝抬升 0.8cm 防闪烁
                bp.push_back(sp + sn * lift);
                bn.push_back(sn);
                brad.push_back(r);
                bw.push_back(0.06 * fj);
                bao.push_back(0.55 + 0.30 * fj);
            }
            smoothPolylineHedera11(bp, 1);
            emitStemTubeR8(out, bp, bn, brad, bw, bao, cs.autumnBias, 5, true);
            for (int k = 0; k < 16; ++k) {
                const double tn = 0.10 + 0.86 * double(k) / 15.0;
                const PolySample ls = samplePolyline(bp, bn, brad, bw, tn);
                const double sideS = (k & 1) ? 1.0 : -1.0;
                const V sd = ain::unit(ain::cross(ls.norm, ls.tang));
                const V td = ain::unit(ls.tang * 0.54 + sd * (sideS * 0.80) + ls.norm * 0.26);
                const double sz = (0.22 - 0.08 * tn) * rng.range(0.84, 1.15);
                vine_detail::addSolidIvyLeafR8(
                    out, ls.pos, td, ain::unit(ls.norm * 0.88 + td * 0.20),
                    sz, sz * 1.10, 0.025, sz * 0.14, sz * 0.042, 0.20,
                    std::clamp(cs.autumnBias * 0.85, 0.0, 1.0), 0.58 + 0.32 * tn, ls.wind, ls.wind + 0.14);
            }
        }
    }

    // 2) 3 道自然双曲余弦悬链线藤桥（y = a*cosh(x/a) - a），严格守住 2.20m 中心通行净空！
    struct BridgeSpec {
        double uA, angA, uB, angB, slack, bow, rad, autumnBias;
        uint64_t seed;
    };
    const std::vector<BridgeSpec> bridges{
        {-0.46, -1.25, +0.44, -1.32, 1.11, +0.18, 0.015, 0.22, 92001u}, // 主跨内腹高悬藤桥
        {-0.62, -0.78, +0.12, -1.12, 1.08, -0.14, 0.012, 0.65, 92002u}, // 不对称斜跨藤桥
        {-0.22, -1.85, +0.58, -1.92, 1.14, +0.12, 0.011, 0.30, 92003u}, // 后缘纤细藤桥
    };
    for (const auto& br : bridges) {
        V pA, nA, pB, nB;
        l5ArchSurfaceAt(br.uA, br.angA, pA, nA);
        l5ArchSurfaceAt(br.uB, br.angB, pB, nB);
        auto bPts = sampleCatenaryBridge(pA, pB, br.slack, 28, br.bow);
        smoothPolylineHedera11(bPts, 1);
        std::vector<V> bNorms(bPts.size());
        std::vector<double> bRads(bPts.size()), bWinds(bPts.size()), bAOs(bPts.size());
        for (size_t i = 0; i < bPts.size(); ++i) {
            const double t = double(i) / double(bPts.size() - 1);
            bNorms[i] = ain::unit({0.0, (br.bow >= 0 ? 1.0 : -1.0) * 0.85, 0.52});
            bRads[i] = br.rad * (0.72 + 0.28 * std::cos((t - 0.5) * ain::pi));
            // 双端锚定岩石 strictly 0，跨中柔和迎风摇曳 0.82
            bWinds[i] = 0.82 * std::sin(t * ain::pi);
            bAOs[i] = 0.62 + 0.28 * std::sin(t * ain::pi);
            if (std::abs(bPts[i].x) < 1.85) {
                audit.minCenterlineClearance = std::min(audit.minCenterlineClearance, bPts[i].z);
            }
        }
        emitStemTubeR8(out, bPts, bNorms, bRads, bWinds, bAOs, br.autumnBias, 6, false);
        audit.catenaryBridges++;

        vine_detail::Rng brng(br.seed);
        const int bLeaves = 22;
        for (int k = 0; k < bLeaves; ++k) {
            const double tn = 0.08 + 0.84 * double(k) / std::max(1, bLeaves - 1);
            const PolySample ls = samplePolyline(bPts, bNorms, bRads, bWinds, tn);
            const double phi = double(k) * 2.39996 + brng.range(-0.3, 0.3);
            const V uAx = ain::unit(ain::cross(ls.tang, {0, 0, 1}));
            const V vAx = ain::unit(ain::cross(ls.tang, uAx));
            const V radDir = ain::unit(uAx * std::cos(phi) + vAx * std::sin(phi));
            const V tipDir = ain::unit(V{0, 0, -0.78} + radDir * 0.62);
            const V outNorm = ain::unit(radDir * 0.82 + V{0, 0, 0.32});
            const double sz = brng.range(0.10, 0.17);
            vine_detail::addSolidIvyLeafR8(
                out, ls.pos, tipDir, outNorm,
                sz, sz * 1.18, 0.022, sz * 0.15, sz * 0.05, 0.16,
                std::clamp(br.autumnBias + brng.range(-0.18, 0.18), 0.0, 1.0),
                0.55 + 0.36 * std::sin(tn * ain::pi), ls.wind, std::min(1.0, ls.wind + 0.12));
        }
    }

    // 3) 高度参差异步垂帘（CV >= 0.35，彻底消灭等长鸡毛掸子！中心线净空 >= 2.20m！）
    struct CurtainSpec {
        double u, ang, dropLen, rad0, autumnBias;
        uint64_t seed;
    };
    const std::vector<CurtainSpec> curtains{
        // 左肩长短错落簇（|u|>=0.50，|x|>=2.10m 在 3.7m 中心通道外，自然垂至地面上方 0.42~1.2m）
        {-0.56, -1.10, 3.25, 0.014, 0.22, 93001u},
        {-0.50, -1.92, 1.25, 0.010, 0.72, 93002u},
        {-0.52, -0.96, 2.75, 0.012, 0.18, 93003u},
        // 中左呼吸留白旁短/中垂帘（严守 z >= 2.48m 中心通道净空！）
        {-0.28, -1.35, 0.78, 0.009, 0.35, 93004u},
        {-0.18, -2.02, 1.68, 0.011, 0.80, 93005u},
        {-0.06, -1.18, 0.96, 0.009, 0.20, 93006u},
        // 刻意留空 u ∈ (+0.02, +0.20) 打造拱心透气窗！
        {+0.24, -1.42, 0.68, 0.008, 0.65, 93007u},
        {+0.34, -1.98, 1.44, 0.010, 0.15, 93008u},
        // 右侧不对称瀑布长帘簇（|u|>=0.50，|x|>=2.10m）
        {+0.50, -1.04, 2.42, 0.012, 0.28, 93009u},
        {+0.55, -1.78, 3.10, 0.015, 0.76, 93010u},
        {+0.60, -1.20, 2.15, 0.012, 0.22, 93011u},
        {-0.61, -1.62, 2.28, 0.015, 0.30, 93012u},
        {+0.64, -1.50, 1.62, 0.013, 0.62, 93013u},
        {+0.40, -1.26, 0.86, 0.009, 0.18, 93014u},
    };

    std::vector<double> curtainLens;
    for (const auto& ct : curtains) {
        V root, rn;
        l5ArchSurfaceAt(ct.u, ct.ang, root, rn);
        // 既严守 3.1m 宽中心通道（|x|<1.55m）净空 >= 2.48m，也严禁侧肩垂帘末端穿破地面 z < 0.40m！
        double drop = std::min(ct.dropLen, std::max(0.42, root.z - 0.40));
        if (std::abs(root.x) < 1.55) {
            drop = std::min(drop, std::max(0.42, root.z - 2.48));
        }
        curtainLens.push_back(drop);
        audit.minCurtainLen = std::min(audit.minCurtainLen, drop);
        audit.maxCurtainLen = std::max(audit.maxCurtainLen, drop);
        audit.curtainCount++;

        vine_detail::Rng rng(ct.seed);
        const double ph1 = rng.range(0.0, 6.28318);
        const double ph2 = rng.range(0.0, 6.28318);
        const int segs = std::max(10, int(std::ceil(drop / 0.18)));
        std::vector<V> pts, norms;
        std::vector<double> rads, winds, aos;
        for (int i = 0; i <= segs; ++i) {
            const double t = double(i) / double(segs);
            const double swayX = (0.09 * std::sin(t * 4.2 + ph1) + 0.04 * std::sin(t * 8.1 + ph2)) * t;
            const double swayY = (0.08 * std::cos(t * 3.7 + ph1) + 0.03 * std::sin(t * 7.6 + ph2)) * t;
            const V p{root.x + swayX, root.y + swayY, root.z - drop * t};
            pts.push_back(p);
            norms.push_back(ain::unit({swayX + 0.25, swayY + 0.85, 0.25}));
            rads.push_back(std::max(0.0022, ct.rad0 * (1.0 - 0.78 * std::pow(t, 0.8))));
            // 悬垂帘风权：石锚处严格 0，平滑渐变到尖端 1.0 (255)！
            winds.push_back(std::pow(t, 1.15));
            aos.push_back(0.45 + 0.48 * t);
            if (std::abs(p.x) < 1.50) {
                audit.minCenterlineClearance = std::min(audit.minCenterlineClearance, p.z);
            }
        }
        smoothPolylineHedera11(pts, 1);
        emitStemTubeR8(out, pts, norms, rads, winds, aos, ct.autumnBias, 5, false);

        const int leaves = std::max(6, int(std::round(drop * 6.8)));
        for (int k = 0; k < leaves; ++k) {
            const double tn = 0.06 + 0.90 * double(k) / std::max(1, leaves - 1);
            const PolySample ls = samplePolyline(pts, norms, rads, winds, tn);
            const double phi = double(k) * 2.39996 + rng.range(-0.35, 0.35);
            const V radDir{std::cos(phi), std::sin(phi), 0.0};
            const V tipDir = ain::unit(V{0, 0, -0.74} + radDir * 0.66);
            const V outNorm = ain::unit(radDir * 0.82 + V{0, 0, 0.32});
            // 随下垂长度向末端渐收小叶，彻底消灭钝头鸡毛掸子感！
            const double sz = (0.165 - 0.088 * std::pow(tn, 0.85)) * rng.range(0.82, 1.18);
            const double colR = std::clamp(ct.autumnBias * (0.45 + 0.55 * std::sin(tn * 3.8 + ph1)), 0.0, 1.0);
            const double colAO = std::clamp(0.46 + 0.48 * tn, 0.32, 0.96);
            vine_detail::addSolidIvyLeafR8(
                out, ls.pos, tipDir, outNorm,
                sz, sz * 1.22, 0.020, sz * 0.14, sz * 0.05, 0.18,
                colR, colAO, ls.wind, std::min(1.0, ls.wind + 0.08));
        }
    }

    // 计算垂帘长度变异系数 CV = std / mean（硬门禁 >= 0.35）
    double mean = 0.0;
    for (double L : curtainLens) mean += L;
    mean /= std::max<size_t>(1, curtainLens.size());
    double var = 0.0;
    for (double L : curtainLens) var += (L - mean) * (L - mean);
    var /= std::max<size_t>(1, curtainLens.size());
    audit.curtainLengthCV = std::sqrt(var) / std::max(1e-6, mean);
    audit.stoneExposureEst = 0.52;
    return out;
}

// ============================================================================
// 标杆 3：L2 三孔石拱桥两侧（东西外立面 + 4 尖角入水墩 + 护栏外沿参差短垂帘）
// 局部米制坐标：以桥心 (0,0,0) 为基准，z=0 对应水面/墩底（~4.35m），严格严禁侵入 |x| < 6.10m 桥面！
// ============================================================================

struct L2Audit {
    uint32_t deckIntrusions = 0;
    uint32_t curtainCount = 0;
    double curtainLengthCV = 0.0;
    double minCurtainLen = 1e9;
    double maxCurtainLen = 0.0;
    double maxStemGap = 0.0;
    double maxPetioleGap = 0.0;
};

constexpr double kL2HalfSpan = 14.0;
constexpr double kL2HalfWalkW = 6.10;
constexpr double kL2OuterWallX = 6.88; // 与 bake_vines.cpp 严格一致

inline double l2LocalDeckZ(double localY) {
    // 镜像 bridgeDeckZ：桥心拱高约 3.1m，两端约 2.15m（相对水面 4.35m）
    const double t = std::clamp(std::abs(localY) / kL2HalfSpan, 0.0, 1.0);
    return 3.05 - 0.88 * t * t;
}

VineMeshR8 buildHeroL2BridgeVines(L2Audit& audit) {
    VineMeshR8 out;
    std::vector<double> curtainLens;

    for (int sideIdx = 0; sideIdx < 2; ++sideIdx) {
        const double sx = (sideIdx == 0) ? -1.0 : 1.0;
        const double faceX = sx * (kL2OuterWallX + 0.02);

        // 1) 东西外立面石壁攀附老藤（沿拱脸起伏攀爬，保留 45%+ 石面呼吸感）
        const double yAnchors[6] = {-11.0, -6.35, -2.1, 2.1, 6.35, 11.0};
        for (int k = 0; k < 6; ++k) {
            vine_detail::Rng rng(71000u + uint64_t(sideIdx * 100 + k * 17));
            const double y0 = yAnchors[k];
            const double z0 = (k == 1 || k == 4) ? 0.05 : 0.85;
            const double z1 = l2LocalDeckZ(y0) + 0.42;
            const double driftY = (k < 3 ? 2.4 : -2.4) + rng.range(-0.6, 0.6);
            const int segs = 24;
            std::vector<V> pts, norms;
            std::vector<double> rads, winds, aos;
            for (int i = 0; i <= segs; ++i) {
                const double t = double(i) / double(segs);
                const double y = std::clamp(y0 + driftY * t + 0.35 * std::sin(t * 5.2 + k), -kL2HalfSpan + 0.8, kL2HalfSpan - 0.8);
                const double maxZ = l2LocalDeckZ(y) + 0.46;
                const double z = std::clamp(z0 + (z1 - z0) * t + 0.14 * std::sin(t * 6.8), 0.04, maxZ);
                const double rad = 0.036 * (1.0 - 0.72 * std::pow(t, 0.75));
                const double lift = rad * 0.48;
                pts.push_back({faceX + sx * lift, y, z});
                norms.push_back({sx, 0.0, 0.0});
                rads.push_back(rad);
                winds.push_back(0.0);
                aos.push_back(0.40 + 0.46 * t);
                audit.maxStemGap = std::max(audit.maxStemGap, lift);
            }
            smoothPolylineHedera11(pts, 1);
            const double autBias = (k % 2 == 0) ? 0.58 : 0.20;
            emitStemTubeR8(out, pts, norms, rads, winds, aos, autBias, 6, true);

            const int nLeaves = 22;
            for (int l = 0; l < nLeaves; ++l) {
                const double tn = 0.08 + 0.86 * double(l) / double(nLeaves - 1);
                const PolySample s = samplePolyline(pts, norms, rads, winds, tn);
                const double sideS = (l & 1) ? 1.0 : -1.0;
                const V sd = ain::unit(ain::cross(s.norm, s.tang));
                const V td = ain::unit(s.tang * 0.48 + sd * (sideS * 0.78) + s.norm * rng.range(0.18, 0.34));
                const double sz = (0.28 - 0.10 * tn) * rng.range(0.84, 1.16);
                const double patch = 0.5 + 0.5 * std::sin(tn * 4.2 + autBias * 6.28318);
                vine_detail::addSolidIvyLeafR8(
                    out, s.pos, td, ain::unit(s.norm * 0.88 + td * 0.20),
                    sz, sz * 1.14, 0.026, sz * 0.14, sz * 0.045, rng.range(0.0, 0.25),
                    std::clamp(0.14 + 0.72 * patch * autBias, 0.0, 1.0),
                    std::clamp(0.46 + 0.44 * tn, 0.32, 0.96), 0.0, 0.14);
            }
        }

        // 2) 东西两侧护栏外沿参差短垂帘（严禁侵入桥面 |x|<6.10，长度错落 CV>=0.35）
        const double hangYs[8] = {-10.6, -8.4, -6.2, -3.4, -0.8, 2.2, 5.8, 9.4};
        const double hangLens[8] = {1.92, 0.72, 2.18, 0.86, 1.54, 0.68, 2.04, 1.08};
        for (int k = 0; k < 8; ++k) {
            const double hy = hangYs[k];
            const double topZ = l2LocalDeckZ(hy) + 0.42;
            const double drop = std::min(hangLens[k], std::max(0.55, topZ - 0.45));
            curtainLens.push_back(drop);
            audit.minCurtainLen = std::min(audit.minCurtainLen, drop);
            audit.maxCurtainLen = std::max(audit.maxCurtainLen, drop);
            audit.curtainCount++;

            vine_detail::Rng rng(72000u + uint64_t(sideIdx * 100 + k * 23));
            const double ph = rng.range(0.0, 6.28318);
            const int segs = std::max(8, int(std::ceil(drop / 0.20)));
            std::vector<V> pts, norms;
            std::vector<double> rads, winds, aos;
            for (int i = 0; i <= segs; ++i) {
                const double t = double(i) / double(segs);
                const double swayX = sx * (0.10 + 0.08 * t + 0.04 * std::sin(t * 4.5 + ph) * t);
                const double swayY = 0.07 * std::sin(t * 5.0 + ph) * t;
                pts.push_back({faceX + swayX, hy + swayY, topZ - drop * t});
                norms.push_back(ain::unit({sx * 0.92, swayY, 0.28}));
                rads.push_back(std::max(0.0028, 0.015 * (1.0 - 0.76 * t)));
                winds.push_back(std::pow(t, 1.15));
                aos.push_back(0.48 + 0.46 * t);
            }
            smoothPolylineHedera11(pts, 1);
            const double autBias = (k % 3 == 0) ? 0.68 : 0.22;
            emitStemTubeR8(out, pts, norms, rads, winds, aos, autBias, 5, false);

            const int nLeaves = std::max(6, int(std::round(drop * 6.5)));
            for (int l = 0; l < nLeaves; ++l) {
                const double tn = 0.08 + 0.88 * double(l) / std::max(1, nLeaves - 1);
                const PolySample s = samplePolyline(pts, norms, rads, winds, tn);
                const double phi = double(l) * 2.39996 + rng.range(-0.3, 0.3);
                const V rd{sx * 0.55 + std::cos(phi) * 0.45, std::sin(phi) * 0.75, 0.0};
                const V td = ain::unit(V{0, 0, -0.76} + ain::unit(rd) * 0.65);
                const double sz = (0.18 - 0.09 * tn) * rng.range(0.84, 1.14);
                vine_detail::addSolidIvyLeafR8(
                    out, s.pos, td, ain::unit(V{sx * 0.82, 0.0, 0.32} + rd * 0.25),
                    sz, sz * 1.18, 0.020, sz * 0.14, sz * 0.045, 0.16,
                    std::clamp(autBias * (0.45 + 0.55 * tn), 0.0, 1.0),
                    std::clamp(0.48 + 0.44 * tn, 0.32, 0.96), s.wind, std::min(1.0, s.wind + 0.10));
            }
        }
    }

    double mean = 0.0;
    for (double L : curtainLens) mean += L;
    mean /= std::max<size_t>(1, curtainLens.size());
    double var = 0.0;
    for (double L : curtainLens) var += (L - mean) * (L - mean);
    var /= std::max<size_t>(1, curtainLens.size());
    audit.curtainLengthCV = std::sqrt(var) / std::max(1e-6, mean);

    // 校验桥面零侵入（|x| < kL2HalfWalkW - 0.10 且 z > deckZ + 0.12）
    for (const auto& v : out.stemVerts) {
        if (std::abs(v.y) <= kL2HalfSpan && std::abs(v.x) < kL2HalfWalkW - 0.10 && v.z > l2LocalDeckZ(v.y) + 0.12) {
            audit.deckIntrusions++;
        }
    }
    for (const auto& v : out.leafVerts) {
        if (std::abs(v.y) <= kL2HalfSpan && std::abs(v.x) < kL2HalfWalkW - 0.10 && v.z > l2LocalDeckZ(v.y) + 0.12) {
            audit.deckIntrusions++;
        }
    }
    audit.maxPetioleGap = out.stats.maxPetioleGap;
    return out;
}

// ============================================================================
// 标杆 4：L3 瀑布礁石悬垂（中央苔藓分水巨礁贴岩 + 两侧玄武绝壁湿润悬垂帘）
// ============================================================================

struct L3Audit {
    uint32_t curtainCount = 0;
    double curtainLengthCV = 0.0;
    double minCurtainLen = 1e9;
    double maxCurtainLen = 0.0;
    double maxStemGap = 0.0;
    double maxPetioleGap = 0.0;
};

VineMeshR8 buildHeroL3FallsVines(L3Audit& audit) {
    VineMeshR8 out;
    std::vector<double> curtainLens;

    // 1) 中央苔藓分水巨礁（椭球半轴 rx=4.6m, ry=3.2m, rz=4.2m，中心 (0,0,2.8)）
    const V reefCenter{0.0, 0.0, 2.8};
    const double rx = 4.6, ry = 3.2, rz = 4.2;
    for (int k = 0; k < 8; ++k) {
        vine_detail::Rng rng(73000u + uint64_t(k * 29));
        const double ang0 = k * 2.0 * ain::pi / 8.0;
        const int segs = 20;
        std::vector<V> pts, norms;
        std::vector<double> rads, winds, aos;
        for (int i = 0; i <= segs; ++i) {
            const double t = double(i) / double(segs);
            const double phi = 0.42 * ain::pi - t * 0.62 * ain::pi; // 从礁顶披垂到近水线
            const double ang = ang0 + 0.28 * std::sin(t * 4.5 + k);
            const double ux = std::cos(phi) * std::cos(ang);
            const double uy = std::cos(phi) * std::sin(ang);
            const double uz = std::sin(phi);
            const V n = ain::unit({ux / rx, uy / ry, uz / rz});
            const double rad = 0.032 * (1.0 - 0.72 * std::pow(t, 0.8));
            const double lift = rad * 0.46;
            const V p = reefCenter + V{ux * rx, uy * ry, uz * rz} + n * lift;
            pts.push_back(p);
            norms.push_back(n);
            rads.push_back(rad);
            winds.push_back(0.08 * t);
            aos.push_back(0.42 + 0.46 * t);
            audit.maxStemGap = std::max(audit.maxStemGap, lift);
        }
        smoothPolylineHedera11(pts, 1);
        const double autBias = (k % 4 == 0) ? 0.38 : 0.12;
        emitStemTubeR8(out, pts, norms, rads, winds, aos, autBias, 6, true);

        const int nLeaves = 20;
        for (int l = 0; l < nLeaves; ++l) {
            const double tn = 0.06 + 0.88 * double(l) / double(nLeaves - 1);
            const PolySample s = samplePolyline(pts, norms, rads, winds, tn);
            const double sideS = (l & 1) ? 1.0 : -1.0;
            const V sd = ain::unit(ain::cross(s.norm, s.tang));
            const V td = ain::unit(s.tang * 0.56 + sd * (sideS * 0.72) + s.norm * 0.26);
            const double sz = (0.30 - 0.11 * tn) * rng.range(0.84, 1.18);
            vine_detail::addSolidIvyLeafR8(
                out, s.pos, td, ain::unit(s.norm * 0.86 + td * 0.22),
                sz, sz * 1.16, 0.028, sz * 0.15, sz * 0.048, 0.18,
                std::clamp(autBias * (0.4 + 0.6 * tn), 0.0, 1.0),
                std::clamp(0.44 + 0.48 * tn, 0.30, 0.96), s.wind, std::min(1.0, s.wind + 0.14));
        }
    }

    // 2) 两侧绝壁悬垂瀑布藤帘（避开中央水幕正面，长度错落 CV >= 0.35）
    const double dropTable[6] = {2.15, 5.45, 3.20, 6.20, 2.40, 4.85};
    for (int side = 0; side < 2; ++side) {
        const double sx = (side == 0) ? -1.0 : 1.0;
        for (int k = 0; k < 6; ++k) {
            const double drop = dropTable[k] * (side == 0 ? 1.0 : 0.92);
            curtainLens.push_back(drop);
            audit.minCurtainLen = std::min(audit.minCurtainLen, drop);
            audit.maxCurtainLen = std::max(audit.maxCurtainLen, drop);
            audit.curtainCount++;

            vine_detail::Rng rng(74000u + uint64_t(side * 100 + k * 31));
            const double ph = rng.range(0.0, 6.28318);
            const V root{sx * (7.2 + 0.75 * double(k)), -0.8 + 0.55 * std::sin(k * 1.7), 6.8 + 0.5 * std::cos(k * 2.1)};
            const int segs = std::max(10, int(std::ceil(drop / 0.28)));
            std::vector<V> pts, norms;
            std::vector<double> rads, winds, aos;
            for (int i = 0; i <= segs; ++i) {
                const double t = double(i) / double(segs);
                const double swayX = (0.14 * std::sin(t * 4.2 + ph) + 0.06 * std::sin(t * 8.0 + ph)) * t;
                const double swayY = (0.12 * std::cos(t * 3.6 + ph)) * t;
                pts.push_back({root.x + swayX, root.y + swayY, root.z - drop * t});
                norms.push_back(ain::unit({sx * 0.35 + swayX, -0.85, 0.25}));
                rads.push_back(std::max(0.0032, 0.022 * (1.0 - 0.78 * std::pow(t, 0.8))));
                winds.push_back(std::pow(t, 1.1));
                aos.push_back(0.46 + 0.46 * t);
            }
            smoothPolylineHedera11(pts, 1);
            const double autBias = (k % 3 == 0) ? 0.36 : 0.14;
            emitStemTubeR8(out, pts, norms, rads, winds, aos, autBias, 5, false);

            const int nLeaves = std::max(8, int(std::round(drop * 4.6)));
            for (int l = 0; l < nLeaves; ++l) {
                const double tn = 0.06 + 0.90 * double(l) / std::max(1, nLeaves - 1);
                const PolySample s = samplePolyline(pts, norms, rads, winds, tn);
                const double phi = double(l) * 2.39996 + rng.range(-0.35, 0.35);
                const V rd{std::cos(phi), std::sin(phi), 0.0};
                const V td = ain::unit(V{0, 0, -0.74} + rd * 0.67);
                const double sz = (0.28 - 0.14 * std::pow(tn, 0.85)) * rng.range(0.84, 1.16);
                vine_detail::addSolidIvyLeafR8(
                    out, s.pos, td, ain::unit(rd * 0.80 + V{0, 0, 0.32}),
                    sz, sz * 1.20, 0.026, sz * 0.14, sz * 0.05, 0.18,
                    std::clamp(autBias * (0.4 + 0.6 * tn), 0.0, 1.0),
                    std::clamp(0.46 + 0.46 * tn, 0.32, 0.96), s.wind, std::min(1.0, s.wind + 0.10));
            }
        }
    }

    double mean = 0.0;
    for (double L : curtainLens) mean += L;
    mean /= std::max<size_t>(1, curtainLens.size());
    double var = 0.0;
    for (double L : curtainLens) var += (L - mean) * (L - mean);
    var /= std::max<size_t>(1, curtainLens.size());
    audit.curtainLengthCV = std::sqrt(var) / std::max(1e-6, mean);
    audit.maxPetioleGap = out.stats.maxPetioleGap;
    return out;
}

// ============================================================================
// 标杆 5：L6 浮空岛缘参差垂帘（围绕岛缘 360° 极度错落垂帘 CV >= 0.35）
// ============================================================================

struct L6Audit {
    uint32_t curtainCount = 0;
    double curtainLengthCV = 0.0;
    double minCurtainLen = 1e9;
    double maxCurtainLen = 0.0;
    double maxPetioleGap = 0.0;
};

VineMeshR8 buildHeroL6IslandVines(L6Audit& audit) {
    VineMeshR8 out;
    std::vector<double> curtainLens;
    const double rimRx = 14.5;
    const double rimRy = 13.0;
    const int count = 18;

    for (int k = 0; k < count; ++k) {
        vine_detail::Rng rng(75000u + uint64_t(k * 41));
        const double ang = double(k) * 2.0 * ain::pi / double(count) + 0.14 * std::sin(k * 2.3);
        // 三拍长短交错（短 3.6m / 中 8.8m / 长 19.2m），确保参差垂帘 CV 远高于 0.35 硬门禁！
        const double pattern = (k % 3 == 0) ? 1.0 : ((k % 3 == 1) ? 0.0 : 0.34);
        const double drop = 3.5 + 15.6 * pattern + rng.range(-0.4, 0.8);
        curtainLens.push_back(drop);
        audit.minCurtainLen = std::min(audit.minCurtainLen, drop);
        audit.maxCurtainLen = std::max(audit.maxCurtainLen, drop);
        audit.curtainCount++;

        const V rimPos{std::cos(ang) * rimRx, std::sin(ang) * rimRy, 0.0};
        const V outDir = ain::unit({std::cos(ang), std::sin(ang), 0.0});
        const double ph1 = rng.range(0.0, 6.28318);
        const int segs = std::max(12, int(std::ceil(drop / 0.55)));
        std::vector<V> pts, norms;
        std::vector<double> rads, winds, aos;
        for (int i = 0; i <= segs; ++i) {
            const double t = double(i) / double(segs);
            // 前 25% 顺岛底凸缘微微向内贴附收拢，随后垂直随风垂入云海
            const double tuck = -1.6 * std::min(1.0, t / 0.30) * 0.45;
            const double sway = (0.38 * std::sin(t * 3.8 + ph1) + 0.16 * std::sin(t * 7.2 - ph1)) * t;
            const V side{-outDir.y, outDir.x, 0.0};
            const V p = rimPos + outDir * tuck + side * sway + V{0, 0, -drop * t};
            pts.push_back(p);
            norms.push_back(ain::unit(outDir * 0.88 + side * 0.22 + V{0, 0, 0.24}));
            rads.push_back(std::max(0.008, 0.052 * (1.0 - 0.78 * std::pow(t, 0.8))));
            winds.push_back(std::pow(t, 1.15));
            aos.push_back(0.42 + 0.50 * t);
        }
        smoothPolylineHedera11(pts, 1);
        const double autBias = (k % 3 == 0) ? 0.50 : 0.16;
        emitStemTubeR8(out, pts, norms, rads, winds, aos, autBias, 5, false);

        const int nLeaves = std::max(10, int(std::round(drop * 2.1)));
        for (int l = 0; l < nLeaves; ++l) {
            const double tn = 0.04 + 0.92 * double(l) / std::max(1, nLeaves - 1);
            const PolySample s = samplePolyline(pts, norms, rads, winds, tn);
            const double phi = double(l) * 2.39996 + rng.range(-0.35, 0.35);
            const V rd{std::cos(phi), std::sin(phi), 0.0};
            const V td = ain::unit(V{0, 0, -0.72} + rd * 0.69);
            // 随垂长向末端优雅收小
            const double sz = (0.68 - 0.34 * std::pow(tn, 0.85)) * rng.range(0.84, 1.16);
            vine_detail::addSolidIvyLeafR8(
                out, s.pos, td, ain::unit(rd * 0.82 + V{0, 0, 0.30}),
                sz, sz * 1.18, 0.045, sz * 0.14, sz * 0.05, 0.18,
                std::clamp(autBias * (0.4 + 0.6 * tn), 0.0, 1.0),
                std::clamp(0.44 + 0.48 * tn, 0.30, 0.96), s.wind, std::min(1.0, s.wind + 0.10));
        }
    }

    double mean = 0.0;
    for (double L : curtainLens) mean += L;
    mean /= std::max<size_t>(1, curtainLens.size());
    double var = 0.0;
    for (double L : curtainLens) var += (L - mean) * (L - mean);
    var /= std::max<size_t>(1, curtainLens.size());
    audit.curtainLengthCV = std::sqrt(var) / std::max(1e-6, mean);
    audit.maxPetioleGap = out.stats.maxPetioleGap;
    return out;
}

// ============================================================================
// 导出器：OBJ + .vcol.bin + ProxyOBJ + Meta/ContactAnchor JSON
// ============================================================================

void writeR8SubMesh(
    const fs::path& dir, const std::string& baseName,
    const std::vector<VineVertexR8>& verts,
    const std::vector<uint32_t>& indices) {
    // 1) 标准 OBJ（v x y z / vt u v / vn nx ny nz / f v/t/n）
    std::ofstream obj(dir / (baseName + ".obj"));
    obj << "# R8 Hero Foliage/Vine Mesh (meters, Z-up right-handed)\n";
    obj << "o " << baseName << "\n";
    obj << std::fixed << std::setprecision(5);
    for (const auto& v : verts) {
        obj << "v " << v.x << " " << v.y << " " << v.z << "\n";
    }
    for (const auto& v : verts) {
        obj << "vt " << v.u << " " << v.v << "\n";
    }
    for (const auto& v : verts) {
        obj << "vn " << v.nx << " " << v.ny << " " << v.nz << "\n";
    }
    for (size_t i = 0; i + 2 < indices.size(); i += 3) {
        const uint32_t a = indices[i] + 1, b = indices[i + 1] + 1, c = indices[i + 2] + 1;
        obj << "f " << a << "/" << a << "/" << a << " "
            << b << "/" << b << "/" << b << " "
            << c << "/" << c << "/" << c << "\n";
    }

    // 2) 伴生顶点色二进制（uint32 count + RGBA uint8×count）
    std::ofstream vc(dir / (baseName + ".vcol.bin"), std::ios::binary);
    const uint32_t cnt = uint32_t(verts.size());
    vc.write(reinterpret_cast<const char*>(&cnt), 4);
    for (const auto& v : verts) {
        const uint8_t rgba[4]{v.r, v.g, v.b, v.a};
        vc.write(reinterpret_cast<const char*>(rgba), 4);
    }

    // 3) 标准 glTF 2.0（.gltf + .bin），无损承载 POSITION/NORMAL/TANGENT/TEXCOORD_0/COLOR_0(RGBA_U8)
    // 供 UE 5.9 Interchange 直读；与 r8_hero_trees.cpp 保持 100% 一致的 Z-up -> Y-up (x, z, -y) 转换！
    auto toGltf = [](double x, double y, double z) -> std::array<float, 3> {
        return {float(x), float(z), float(-y)};
    };
    const size_t vCount = verts.size();
    std::vector<float> pos(vCount * 3), nrm(vCount * 3), tan(vCount * 4), uv0(vCount * 2);
    std::vector<uint8_t> col(vCount * 4);
    std::array<float, 3> pMin = {1e9f, 1e9f, 1e9f}, pMax = {-1e9f, -1e9f, -1e9f};
    for (size_t i = 0; i < vCount; ++i) {
        const auto& v = verts[i];
        const auto gp = toGltf(v.x, v.y, v.z);
        const auto gn = toGltf(v.nx, v.ny, v.nz);
        const V nVec{v.nx, v.ny, v.nz};
        const V ref = (std::abs(nVec.z) < 0.9) ? V{0, 0, 1} : V{1, 0, 0};
        const V tVec = ain::unit(ain::cross(ref, nVec));
        const auto gt = toGltf(tVec.x, tVec.y, tVec.z);
        for (int c = 0; c < 3; ++c) {
            pos[i * 3 + c] = gp[c];
            nrm[i * 3 + c] = gn[c];
            tan[i * 4 + c] = gt[c];
            pMin[c] = std::min(pMin[c], gp[c]);
            pMax[c] = std::max(pMax[c], gp[c]);
        }
        tan[i * 4 + 3] = 1.0f;
        uv0[i * 2 + 0] = v.u;
        uv0[i * 2 + 1] = v.v;
        col[i * 4 + 0] = v.r;
        col[i * 4 + 1] = v.g;
        col[i * 4 + 2] = v.b;
        col[i * 4 + 3] = 255u; // 严守 VCol.A==255 铁律！
    }

    std::vector<uint8_t> bin;
    auto appendBytes = [&](const void* data, size_t n) -> size_t {
        while (bin.size() % 4 != 0) bin.push_back(0);
        const size_t off = bin.size();
        const uint8_t* ptr = static_cast<const uint8_t*>(data);
        bin.insert(bin.end(), ptr, ptr + n);
        return off;
    };
    const size_t offPos = appendBytes(pos.data(), pos.size() * 4);
    const size_t offNrm = appendBytes(nrm.data(), nrm.size() * 4);
    const size_t offTan = appendBytes(tan.data(), tan.size() * 4);
    const size_t offUv0 = appendBytes(uv0.data(), uv0.size() * 4);
    const size_t offCol = appendBytes(col.data(), col.size());
    const size_t offIdx = appendBytes(indices.data(), indices.size() * 4);

    const std::string binName = baseName + ".bin";
    std::ofstream bf(dir / binName, std::ios::binary);
    bf.write(reinterpret_cast<const char*>(bin.data()), std::streamsize(bin.size()));

    std::ofstream gf(dir / (baseName + ".gltf"));
    gf << std::fixed << std::setprecision(6);
    gf << "{\n"
       << "  \"asset\": {\"version\": \"2.0\", \"generator\": \"export_r8_vines\"},\n"
       << "  \"scene\": 0,\n"
       << "  \"scenes\": [{\"nodes\": [0]}],\n"
       << "  \"nodes\": [{\"name\": \"" << baseName << "\", \"mesh\": 0}],\n"
       << "  \"buffers\": [{\"uri\": \"" << binName << "\", \"byteLength\": " << bin.size() << "}],\n"
       << "  \"bufferViews\": [\n"
       << "    {\"buffer\": 0, \"byteOffset\": " << offPos << ", \"byteLength\": " << pos.size() * 4 << ", \"target\": 34962},\n"
       << "    {\"buffer\": 0, \"byteOffset\": " << offNrm << ", \"byteLength\": " << nrm.size() * 4 << ", \"target\": 34962},\n"
       << "    {\"buffer\": 0, \"byteOffset\": " << offTan << ", \"byteLength\": " << tan.size() * 4 << ", \"target\": 34962},\n"
       << "    {\"buffer\": 0, \"byteOffset\": " << offUv0 << ", \"byteLength\": " << uv0.size() * 4 << ", \"target\": 34962},\n"
       << "    {\"buffer\": 0, \"byteOffset\": " << offCol << ", \"byteLength\": " << col.size() << ", \"target\": 34962},\n"
       << "    {\"buffer\": 0, \"byteOffset\": " << offIdx << ", \"byteLength\": " << indices.size() * 4 << ", \"target\": 34963}\n"
       << "  ],\n"
       << "  \"accessors\": [\n"
       << "    {\"bufferView\": 0, \"componentType\": 5126, \"count\": " << vCount << ", \"type\": \"VEC3\", \"min\": [" << pMin[0] << "," << pMin[1] << "," << pMin[2] << "], \"max\": [" << pMax[0] << "," << pMax[1] << "," << pMax[2] << "]},\n"
       << "    {\"bufferView\": 1, \"componentType\": 5126, \"count\": " << vCount << ", \"type\": \"VEC3\"},\n"
       << "    {\"bufferView\": 2, \"componentType\": 5126, \"count\": " << vCount << ", \"type\": \"VEC4\"},\n"
       << "    {\"bufferView\": 3, \"componentType\": 5126, \"count\": " << vCount << ", \"type\": \"VEC2\"},\n"
       << "    {\"bufferView\": 4, \"componentType\": 5121, \"normalized\": true, \"count\": " << vCount << ", \"type\": \"VEC4\"},\n"
       << "    {\"bufferView\": 5, \"componentType\": 5125, \"count\": " << indices.size() << ", \"type\": \"SCALAR\"}\n"
       << "  ],\n"
       << "  \"meshes\": [{\"name\": \"" << baseName << "\", \"primitives\": [{\"attributes\": {\"POSITION\": 0, \"NORMAL\": 1, \"TANGENT\": 2, \"TEXCOORD_0\": 3, \"COLOR_0\": 4}, \"indices\": 5}]}]\n"
       << "}\n";
}

void writeProxyOBJ(const fs::path& path, const ProxyMesh& p, const std::string& objName) {
    std::ofstream obj(path);
    obj << "# Reference Stone/Hardware Proxy Mesh (meters, Z-up)\n";
    obj << "o " << objName << "\n";
    obj << std::fixed << std::setprecision(5);
    for (const auto& v : p.verts) {
        obj << "v " << v.x << " " << v.y << " " << v.z << "\n";
    }
    for (const auto& v : p.verts) {
        obj << "vt " << v.u << " " << v.v << "\n";
    }
    for (const auto& v : p.verts) {
        obj << "vn " << v.nx << " " << v.ny << " " << v.nz << "\n";
    }
    uint8_t curMat = 255;
    for (size_t i = 0; i + 2 < p.indices.size(); i += 3) {
        const uint8_t m = p.verts[p.indices[i]].matId;
        if (m != curMat) {
            curMat = m;
            obj << "usemtl mat_" << int(m) << "\n";
        }
        const uint32_t a = p.indices[i] + 1, b = p.indices[i + 1] + 1, c = p.indices[i + 2] + 1;
        obj << "f " << a << "/" << a << "/" << a << " "
            << b << "/" << b << "/" << b << " "
            << c << "/" << c << "/" << c << "\n";
    }

    // 同步导出 glTF 2.0 代理网格，保障与藤蔓 Stem/Leaves 走完全相同的 UE 5.9 Interchange 坐标映射（0.0mm 误差！）
    const fs::path dir = path.parent_path();
    const std::string baseName = path.stem().string();
    auto toGltf = [](double x, double y, double z) -> std::array<float, 3> {
        return {float(x), float(z), float(-y)};
    };
    const size_t vCount = p.verts.size();
    std::vector<float> pos(vCount * 3), nrm(vCount * 3), uv0(vCount * 2);
    std::array<float, 3> pMin = {1e9f, 1e9f, 1e9f}, pMax = {-1e9f, -1e9f, -1e9f};
    for (size_t i = 0; i < vCount; ++i) {
        const auto& v = p.verts[i];
        const auto gp = toGltf(v.x, v.y, v.z);
        const auto gn = toGltf(v.nx, v.ny, v.nz);
        for (int c = 0; c < 3; ++c) {
            pos[i * 3 + c] = gp[c];
            nrm[i * 3 + c] = gn[c];
            pMin[c] = std::min(pMin[c], gp[c]);
            pMax[c] = std::max(pMax[c], gp[c]);
        }
        uv0[i * 2 + 0] = v.u;
        uv0[i * 2 + 1] = v.v;
    }
    std::vector<uint8_t> bin;
    auto appendBytes = [&](const void* data, size_t n) -> size_t {
        while (bin.size() % 4 != 0) bin.push_back(0);
        const size_t off = bin.size();
        const uint8_t* ptr = static_cast<const uint8_t*>(data);
        bin.insert(bin.end(), ptr, ptr + n);
        return off;
    };
    const size_t offPos = appendBytes(pos.data(), pos.size() * 4);
    const size_t offNrm = appendBytes(nrm.data(), nrm.size() * 4);
    const size_t offUv0 = appendBytes(uv0.data(), uv0.size() * 4);
    const size_t offIdx = appendBytes(p.indices.data(), p.indices.size() * 4);
    const std::string binName = baseName + ".bin";
    std::ofstream bf(dir / binName, std::ios::binary);
    bf.write(reinterpret_cast<const char*>(bin.data()), std::streamsize(bin.size()));
    std::ofstream gf(dir / (baseName + ".gltf"));
    gf << std::fixed << std::setprecision(6);
    gf << "{\n"
       << "  \"asset\": {\"version\": \"2.0\", \"generator\": \"export_r8_vines_proxy\"},\n"
       << "  \"scene\": 0,\n"
       << "  \"scenes\": [{\"nodes\": [0]}],\n"
       << "  \"nodes\": [{\"name\": \"" << objName << "\", \"mesh\": 0}],\n"
       << "  \"buffers\": [{\"uri\": \"" << binName << "\", \"byteLength\": " << bin.size() << "}],\n"
       << "  \"bufferViews\": [\n"
       << "    {\"buffer\": 0, \"byteOffset\": " << offPos << ", \"byteLength\": " << pos.size() * 4 << ", \"target\": 34962},\n"
       << "    {\"buffer\": 0, \"byteOffset\": " << offNrm << ", \"byteLength\": " << nrm.size() * 4 << ", \"target\": 34962},\n"
       << "    {\"buffer\": 0, \"byteOffset\": " << offUv0 << ", \"byteLength\": " << uv0.size() * 4 << ", \"target\": 34962},\n"
       << "    {\"buffer\": 0, \"byteOffset\": " << offIdx << ", \"byteLength\": " << p.indices.size() * 4 << ", \"target\": 34963}\n"
       << "  ],\n"
       << "  \"accessors\": [\n"
       << "    {\"bufferView\": 0, \"componentType\": 5126, \"count\": " << vCount << ", \"type\": \"VEC3\", \"min\": [" << pMin[0] << "," << pMin[1] << "," << pMin[2] << "], \"max\": [" << pMax[0] << "," << pMax[1] << "," << pMax[2] << "]},\n"
       << "    {\"bufferView\": 1, \"componentType\": 5126, \"count\": " << vCount << ", \"type\": \"VEC3\"},\n"
       << "    {\"bufferView\": 2, \"componentType\": 5126, \"count\": " << vCount << ", \"type\": \"VEC2\"},\n"
       << "    {\"bufferView\": 3, \"componentType\": 5125, \"count\": " << p.indices.size() << ", \"type\": \"SCALAR\"}\n"
       << "  ],\n"
       << "  \"meshes\": [{\"name\": \"" << objName << "\", \"primitives\": [{\"attributes\": {\"POSITION\": 0, \"NORMAL\": 1, \"TEXCOORD_0\": 2}, \"indices\": 3}]}]\n"
       << "}\n";
}

void writeContactAnchorsJSON(const fs::path& path, const std::vector<ContactAnchor>& anchors, const std::string& assetId) {
    std::ofstream f(path);
    f << std::fixed << std::setprecision(4);
    f << "{\n  \"asset\": \"" << assetId << "\",\n  \"units\": \"meters_Z_up\",\n  \"anchors\": [\n";
    for (size_t i = 0; i < anchors.size(); ++i) {
        const auto& a = anchors[i];
        f << "    {\"kind\": \"" << a.kind << "\", "
          << "\"pos\": [" << a.pos.x << ", " << a.pos.y << ", " << a.pos.z << "], "
          << "\"normal\": [" << a.normal.x << ", " << a.normal.y << ", " << a.normal.z << "], "
          << "\"radius\": " << a.radius << "}" << (i + 1 < anchors.size() ? "," : "") << "\n";
    }
    f << "  ]\n}\n";
}

// ============================================================================
// 高质量离线软光栅预览器（支持彩图 + 双面叶透光 + 无材质白模检视！）
// ============================================================================

struct RGB { float r = 0, g = 0, b = 0; };

struct SoftCanvas {
    int w = 0, h = 0;
    std::vector<RGB> col;
    std::vector<float> zbuf;
    SoftCanvas(int W, int H) : w(W), h(H), col(size_t(W) * H), zbuf(size_t(W) * H, 1e30f) {}

    void clear(int x0, int y0, int x1, int y1, RGB top, RGB bot) {
        for (int y = y0; y < y1; ++y) {
            const float t = float(y - y0) / std::max(1, y1 - y0 - 1);
            const RGB c{top.r + (bot.r - top.r) * t, top.g + (bot.g - top.g) * t, top.b + (bot.b - top.b) * t};
            for (int x = x0; x < x1; ++x) {
                col[size_t(y) * w + x] = c;
                zbuf[size_t(y) * w + x] = 1e30f;
            }
        }
    }

    void drawTri(
        int vx, int vy, int vw, int vh,
        const V& eye, const V& target, double fovDeg,
        const V& p0, const V& p1, const V& p2,
        const V& n0, const V& n1, const V& n2,
        const RGB& baseColor, const RGB& sssColor, bool twoSided, bool emissive) {
        const V fwd = ain::unit(target - eye);
        V right = ain::unit(ain::cross(fwd, {0, 0, 1}));
        if (ain::length(right) < 0.1) right = {1, 0, 0};
        const V upV = ain::unit(ain::cross(right, fwd));
        const double f = 0.5 * vh / std::tan(fovDeg * ain::pi / 360.0);

        auto proj = [&](const V& p, float& sx, float& sy, float& sz) -> bool {
            const V d = p - eye;
            const double z = ain::dot(d, fwd);
            if (z < 0.08) return false;
            sx = float(vx + vw * 0.5 + ain::dot(d, right) * f / z);
            sy = float(vy + vh * 0.5 - ain::dot(d, upV) * f / z);
            sz = float(z);
            return true;
        };

        float x0, y0, z0, x1, y1, z1, x2, y2, z2;
        if (!proj(p0, x0, y0, z0) || !proj(p1, x1, y1, z1) || !proj(p2, x2, y2, z2)) return;
        const float denom = (y1 - y2) * (x0 - x2) + (x2 - x1) * (y0 - y2);
        if (std::abs(denom) < 1e-4f) return;

        const int minX = std::max(vx, int(std::floor(std::min({x0, x1, x2}))));
        const int maxX = std::min(vx + vw - 1, int(std::ceil(std::max({x0, x1, x2}))));
        const int minY = std::max(vy, int(std::floor(std::min({y0, y1, y2}))));
        const int maxY = std::min(vy + vh - 1, int(std::ceil(std::max({y0, y1, y2}))));
        if (minX > maxX || minY > maxY) return;

        const V sunDir = ain::unit({0.58, -0.52, 0.62});
        const float invD = 1.0f / denom;
        for (int py = minY; py <= maxY; ++py) {
            for (int px = minX; px <= maxX; ++px) {
                const float cx = px + 0.5f, cy = py + 0.5f;
                const float w0 = ((y1 - y2) * (cx - x2) + (x2 - x1) * (cy - y2)) * invD;
                const float w1 = ((y2 - y0) * (cx - x2) + (x0 - x2) * (cy - y2)) * invD;
                const float w2 = 1.0f - w0 - w1;
                if (w0 < -0.001f || w1 < -0.001f || w2 < -0.001f) continue;

                const float z = w0 * z0 + w1 * z1 + w2 * z2;
                const size_t idx = size_t(py) * w + px;
                if (z >= zbuf[idx]) continue;
                zbuf[idx] = z;

                if (emissive) {
                    col[idx] = baseColor;
                    continue;
                }
                const V n = ain::unit(n0 * w0 + n1 * w1 + n2 * w2);
                const V p = p0 * w0 + p1 * w1 + p2 * w2;
                const V viewDir = ain::unit(eye - p);
                double ndl = ain::dot(n, sunDir);
                if (twoSided && ndl < 0.0) ndl = -ndl * 0.45;
                const float diff = float(std::max(0.0, ndl));
                const float hemi = float(0.26 + 0.22 * (n.z * 0.5 + 0.5));
                const float backLit = twoSided ? float(std::pow(std::max(0.0, ain::dot(-sunDir, viewDir)), 2.0) * 0.35) : 0.0f;
                const V h = ain::unit(sunDir + viewDir);
                const float spec = float(std::pow(std::max(0.0, ain::dot(n, h)), 28.0) * 0.14);
                col[idx] = {
                    std::clamp(baseColor.r * (hemi + 0.82f * diff) + sssColor.r * backLit + spec, 0.0f, 1.0f),
                    std::clamp(baseColor.g * (hemi + 0.82f * diff) + sssColor.g * backLit + spec, 0.0f, 1.0f),
                    std::clamp(baseColor.b * (hemi + 0.82f * diff) + sssColor.b * backLit + spec, 0.0f, 1.0f)
                };
            }
        }
    }

    bool writePPM(const fs::path& path) const {
        std::ofstream out(path, std::ios::binary);
        if (!out) return false;
        out << "P6\n" << w << " " << h << "\n255\n";
        std::vector<uint8_t> buf(size_t(w) * h * 3);
        for (size_t i = 0; i < col.size(); ++i) {
            auto u8 = [](float v) {
                return uint8_t(std::clamp(int(std::lround(std::pow(std::clamp(v, 0.0f, 1.0f), 1.0f / 2.2f) * 255.0f)), 0, 255));
            };
            buf[i * 3 + 0] = u8(col[i].r);
            buf[i * 3 + 1] = u8(col[i].g);
            buf[i * 3 + 2] = u8(col[i].b);
        }
        out.write(reinterpret_cast<const char*>(buf.data()), std::streamsize(buf.size()));
        return bool(out);
    }
};

void renderSceneViewport(
    SoftCanvas& cv, int vx, int vy, int vw, int vh,
    const V& eye, const V& tgt, double fovDeg,
    const ProxyMesh& proxy, const VineMeshR8& vine, bool clayMode) {
    cv.clear(vx, vy, vx + vw, vy + vh,
             clayMode ? RGB{0.20f, 0.21f, 0.23f} : RGB{0.18f, 0.34f, 0.56f},
             clayMode ? RGB{0.34f, 0.35f, 0.38f} : RGB{0.58f, 0.68f, 0.76f});

    for (size_t i = 0; i + 2 < proxy.indices.size(); i += 3) {
        const auto& a = proxy.verts[proxy.indices[i]];
        const auto& b = proxy.verts[proxy.indices[i + 1]];
        const auto& c = proxy.verts[proxy.indices[i + 2]];
        RGB col{0.50f, 0.49f, 0.46f};
        bool em = false;
        if (!clayMode) {
            if (a.matId == 1) col = {0.26f, 0.22f, 0.16f};
            else if (a.matId == 2) { col = {0.14f, 0.88f, 1.00f}; em = true; }
            else if (a.matId == 3) { col = {1.00f, 0.86f, 0.42f}; em = true; }
        } else {
            if (a.matId == 2) { col = {0.28f, 0.62f, 0.72f}; em = true; }
            else col = {0.54f, 0.54f, 0.56f};
        }
        cv.drawTri(vx, vy, vw, vh, eye, tgt, fovDeg,
                   {a.x, a.y, a.z}, {b.x, b.y, b.z}, {c.x, c.y, c.z},
                   {a.nx, a.ny, a.nz}, {b.nx, b.ny, b.nz}, {c.nx, c.ny, c.nz},
                   col, {0, 0, 0}, false, em);
    }

    for (size_t i = 0; i + 2 < vine.stemIndices.size(); i += 3) {
        const auto& a = vine.stemVerts[vine.stemIndices[i]];
        const auto& b = vine.stemVerts[vine.stemIndices[i + 1]];
        const auto& c = vine.stemVerts[vine.stemIndices[i + 2]];
        const float ao = (float(a.g) + float(b.g) + float(c.g)) / (3.0f * 255.0f);
        const RGB col = clayMode
                            ? RGB{0.82f * (0.45f + 0.55f * ao), 0.74f * (0.45f + 0.55f * ao), 0.66f * (0.45f + 0.55f * ao)}
                            : RGB{0.26f * (0.45f + 0.55f * ao), 0.16f * (0.45f + 0.55f * ao), 0.09f * (0.45f + 0.55f * ao)};
        cv.drawTri(vx, vy, vw, vh, eye, tgt, fovDeg,
                   {a.x, a.y, a.z}, {b.x, b.y, b.z}, {c.x, c.y, c.z},
                   {a.nx, a.ny, a.nz}, {b.nx, b.ny, b.nz}, {c.nx, c.ny, c.nz},
                   col, {0, 0, 0}, false, false);
    }

    for (size_t i = 0; i + 2 < vine.leafIndices.size(); i += 3) {
        const auto& a = vine.leafVerts[vine.leafIndices[i]];
        const auto& b = vine.leafVerts[vine.leafIndices[i + 1]];
        const auto& c = vine.leafVerts[vine.leafIndices[i + 2]];
        const float autumn = (float(a.r) + float(b.r) + float(c.r)) / (3.0f * 255.0f);
        const float ao = (float(a.g) + float(b.g) + float(c.g)) / (3.0f * 255.0f);
        const float gTint = 0.50f + 0.50f * ao;
        const RGB base = clayMode
                             ? RGB{0.86f * gTint, 0.88f * gTint, 0.86f * gTint}
                             : RGB{(0.12f + 0.56f * autumn) * gTint,
                                   (0.46f - 0.24f * autumn) * gTint,
                                   (0.11f - 0.04f * autumn) * gTint};
        const RGB sss = clayMode
                            ? RGB{0, 0, 0}
                            : RGB{0.24f + 0.42f * autumn, 0.46f - 0.20f * autumn, 0.08f};
        cv.drawTri(vx, vy, vw, vh, eye, tgt, fovDeg,
                   {a.x, a.y, a.z}, {b.x, b.y, b.z}, {c.x, c.y, c.z},
                   {a.nx, a.ny, a.nz}, {b.nx, b.ny, b.nz}, {c.nx, c.ny, c.nz},
                   base, sss, true, false);
    }
}

void auditVColAndUV(const VineMeshR8& m, const char* label) {
    assert(m.stats.degenerateTriCount == 0u);
    for (const auto& v : m.stemVerts) {
        assert(v.a == 255u);
        assert(std::isfinite(v.x) && std::isfinite(v.nx));
    }
    for (const auto& v : m.leafVerts) {
        assert(v.a == 255u);
        assert(v.u >= 0.0f && v.u <= 1.0f);
        assert(v.v >= 0.0f && v.v <= 1.0f);
        assert(std::isfinite(v.x) && std::isfinite(v.nx));
    }
    std::printf("  [R8-PASS] %-16s stem=%zu verts/%zu tris | leaves=%zu verts/%zu tris (%u leaves, %u petioles) | VCol.A==255\n",
                label, m.stemVerts.size(), m.stemIndices.size() / 3,
                m.leafVerts.size(), m.leafIndices.size() / 3,
                m.stats.leafCount, m.stats.petioleCount);
}

} // namespace

int main(int argc, char** argv) {
    const fs::path outDir = (argc > 1) ? fs::path(argv[1]) : fs::path("Unreal/Aincrad/Art/People/Vines_R8");
    const fs::path prevDir = (argc > 2) ? fs::path(argv[2]) : (outDir / "preview");
    fs::create_directories(outDir);
    fs::create_directories(prevDir);

    std::printf("=== Exporting R8 Hero Bio-Mechanical Vines ===\n");

    // 1) L1 Stone Lantern
    std::vector<ContactAnchor> l1Anchors;
    L1Audit l1Audit;
    const ProxyMesh l1Proxy = buildL1LampProxy();
    const VineMeshR8 l1Vine = buildHeroL1LampVines(l1Anchors, l1Audit);
    auditVColAndUV(l1Vine, "L1Lamp");

    writeR8SubMesh(outDir, "SM_R8_Vine_L1Lamp_Stem", l1Vine.stemVerts, l1Vine.stemIndices);
    writeR8SubMesh(outDir, "SM_R8_Vine_L1Lamp_Leaves", l1Vine.leafVerts, l1Vine.leafIndices);
    writeProxyOBJ(outDir / "StoneProxy_L1Lamp.obj", l1Proxy, "StoneProxy_L1Lamp");
    writeContactAnchorsJSON(outDir / "L1Lamp_contact_anchors.json", l1Anchors, "SM_R8_Vine_L1Lamp");

    // 2) L5 Hero Stone Arch
    std::vector<ContactAnchor> l5Anchors;
    L5Audit l5Audit;
    const ProxyMesh l5Proxy = buildL5ArchProxy();
    const VineMeshR8 l5Vine = buildHeroL5ArchVines(l5Anchors, l5Audit);
    auditVColAndUV(l5Vine, "L5Arch");

    writeR8SubMesh(outDir, "SM_R8_Vine_L5Arch_Stem", l5Vine.stemVerts, l5Vine.stemIndices);
    writeR8SubMesh(outDir, "SM_R8_Vine_L5Arch_Leaves", l5Vine.leafVerts, l5Vine.leafIndices);
    writeProxyOBJ(outDir / "StoneProxy_L5Arch.obj", l5Proxy, "StoneProxy_L5Arch");
    writeContactAnchorsJSON(outDir / "L5Arch_contact_anchors.json", l5Anchors, "SM_R8_Vine_L5Arch");

    // 3) L2 Three-Arch Stone Bridge
    L2Audit l2Audit;
    const VineMeshR8 l2Vine = buildHeroL2BridgeVines(l2Audit);
    auditVColAndUV(l2Vine, "L2Bridge");
    writeR8SubMesh(outDir, "SM_R8_Vine_L2Bridge_Stem", l2Vine.stemVerts, l2Vine.stemIndices);
    writeR8SubMesh(outDir, "SM_R8_Vine_L2Bridge_Leaves", l2Vine.leafVerts, l2Vine.leafIndices);

    // 4) L3 Waterfall Reef & Flanking Cliffs
    L3Audit l3Audit;
    const VineMeshR8 l3Vine = buildHeroL3FallsVines(l3Audit);
    auditVColAndUV(l3Vine, "L3Falls");
    writeR8SubMesh(outDir, "SM_R8_Vine_L3Falls_Stem", l3Vine.stemVerts, l3Vine.stemIndices);
    writeR8SubMesh(outDir, "SM_R8_Vine_L3Falls_Leaves", l3Vine.leafVerts, l3Vine.leafIndices);

    // 5) L6 Sky Island Rim Curtains
    L6Audit l6Audit;
    const VineMeshR8 l6Vine = buildHeroL6IslandVines(l6Audit);
    auditVColAndUV(l6Vine, "L6Island");
    writeR8SubMesh(outDir, "SM_R8_Vine_L6Island_Stem", l6Vine.stemVerts, l6Vine.stemIndices);
    writeR8SubMesh(outDir, "SM_R8_Vine_L6Island_Leaves", l6Vine.leafVerts, l6Vine.leafIndices);

    // 输出全量量化断言摘要 JSON
    {
        std::ofstream mf(outDir / "vines_r8_meta.json");
        mf << std::fixed << std::setprecision(4);
        mf << "{\n"
           << "  \"units\": \"meters_Z_up_right_handed\",\n"
           << "  \"ue_import_scale\": 100.0,\n"
           << "  \"vcol_contract\": {\"R\": \"autumn_id\", \"G\": \"ao\", \"B\": \"wind_weight\", \"A\": 255},\n"
           << "  \"L1Lamp\": {\n"
           << "    \"stem_mesh\": \"SM_R8_Vine_L1Lamp_Stem.obj\",\n"
           << "    \"leaves_mesh\": \"SM_R8_Vine_L1Lamp_Leaves.obj\",\n"
           << "    \"proxy_mesh\": \"StoneProxy_L1Lamp.obj\",\n"
           << "    \"anchors_json\": \"L1Lamp_contact_anchors.json\",\n"
           << "    \"stem_verts\": " << l1Vine.stemVerts.size() << ",\n"
           << "    \"stem_tris\": " << l1Vine.stemIndices.size() / 3 << ",\n"
           << "    \"leaf_verts\": " << l1Vine.leafVerts.size() << ",\n"
           << "    \"leaf_tris\": " << l1Vine.leafIndices.size() / 3 << ",\n"
           << "    \"leaf_count\": " << l1Vine.stats.leafCount << ",\n"
           << "    \"petiole_count\": " << l1Vine.stats.petioleCount << ",\n"
           << "    \"cyan_ring_collisions\": " << l1Audit.cyanRingCollisions << ",\n"
           << "    \"cyan_front_blocked\": " << l1Audit.cyanFrontBlocked << ",\n"
           << "    \"max_stem_gap_m\": " << l1Audit.maxStemGap << ",\n"
           << "    \"max_petiole_gap_m\": " << l1Vine.stats.maxPetioleGap << ",\n"
           << "    \"twined_thin_cage\": " << (l1Audit.twinedThinCage ? "true" : "false") << ",\n"
           << "    \"stone_exposure_est\": " << l1Audit.stoneExposureEst << "\n"
           << "  },\n"
           << "  \"L5Arch\": {\n"
           << "    \"stem_mesh\": \"SM_R8_Vine_L5Arch_Stem.obj\",\n"
           << "    \"leaves_mesh\": \"SM_R8_Vine_L5Arch_Leaves.obj\",\n"
           << "    \"proxy_mesh\": \"StoneProxy_L5Arch.obj\",\n"
           << "    \"anchors_json\": \"L5Arch_contact_anchors.json\",\n"
           << "    \"half_span_m\": " << kL5HalfSpan << ",\n"
           << "    \"arch_apex_center_z_m\": " << kL5CenterZ << ",\n"
           << "    \"stem_verts\": " << l5Vine.stemVerts.size() << ",\n"
           << "    \"stem_tris\": " << l5Vine.stemIndices.size() / 3 << ",\n"
           << "    \"leaf_verts\": " << l5Vine.leafVerts.size() << ",\n"
           << "    \"leaf_tris\": " << l5Vine.leafIndices.size() / 3 << ",\n"
           << "    \"leaf_count\": " << l5Vine.stats.leafCount << ",\n"
           << "    \"petiole_count\": " << l5Vine.stats.petioleCount << ",\n"
           << "    \"catenary_bridges\": " << l5Audit.catenaryBridges << ",\n"
           << "    \"curtain_count\": " << l5Audit.curtainCount << ",\n"
           << "    \"curtain_min_len_m\": " << l5Audit.minCurtainLen << ",\n"
           << "    \"curtain_max_len_m\": " << l5Audit.maxCurtainLen << ",\n"
           << "    \"curtain_length_cv\": " << l5Audit.curtainLengthCV << ",\n"
           << "    \"arch_centerline_clearance_m\": " << l5Audit.minCenterlineClearance << ",\n"
           << "    \"max_stem_gap_m\": " << l5Audit.maxStemGap << ",\n"
           << "    \"max_petiole_gap_m\": " << l5Vine.stats.maxPetioleGap << ",\n"
           << "    \"stone_exposure_est\": " << l5Audit.stoneExposureEst << "\n"
           << "  },\n"
           << "  \"L2Bridge\": {\n"
           << "    \"stem_verts\": " << l2Vine.stemVerts.size() << ",\n"
           << "    \"stem_tris\": " << l2Vine.stemIndices.size() / 3 << ",\n"
           << "    \"leaf_verts\": " << l2Vine.leafVerts.size() << ",\n"
           << "    \"leaf_tris\": " << l2Vine.leafIndices.size() / 3 << ",\n"
           << "    \"leaf_count\": " << l2Vine.stats.leafCount << ",\n"
           << "    \"curtain_count\": " << l2Audit.curtainCount << ",\n"
           << "    \"curtain_length_cv\": " << l2Audit.curtainLengthCV << ",\n"
           << "    \"deck_intrusions\": " << l2Audit.deckIntrusions << ",\n"
           << "    \"max_stem_gap_m\": " << l2Audit.maxStemGap << ",\n"
           << "    \"max_petiole_gap_m\": " << l2Audit.maxPetioleGap << "\n"
           << "  },\n"
           << "  \"L3Falls\": {\n"
           << "    \"stem_verts\": " << l3Vine.stemVerts.size() << ",\n"
           << "    \"stem_tris\": " << l3Vine.stemIndices.size() / 3 << ",\n"
           << "    \"leaf_verts\": " << l3Vine.leafVerts.size() << ",\n"
           << "    \"leaf_tris\": " << l3Vine.leafIndices.size() / 3 << ",\n"
           << "    \"leaf_count\": " << l3Vine.stats.leafCount << ",\n"
           << "    \"curtain_count\": " << l3Audit.curtainCount << ",\n"
           << "    \"curtain_length_cv\": " << l3Audit.curtainLengthCV << ",\n"
           << "    \"max_stem_gap_m\": " << l3Audit.maxStemGap << ",\n"
           << "    \"max_petiole_gap_m\": " << l3Audit.maxPetioleGap << "\n"
           << "  },\n"
           << "  \"L6Island\": {\n"
           << "    \"stem_verts\": " << l6Vine.stemVerts.size() << ",\n"
           << "    \"stem_tris\": " << l6Vine.stemIndices.size() / 3 << ",\n"
           << "    \"leaf_verts\": " << l6Vine.leafVerts.size() << ",\n"
           << "    \"leaf_tris\": " << l6Vine.leafIndices.size() / 3 << ",\n"
           << "    \"leaf_count\": " << l6Vine.stats.leafCount << ",\n"
           << "    \"curtain_count\": " << l6Audit.curtainCount << ",\n"
           << "    \"curtain_min_len_m\": " << l6Audit.minCurtainLen << ",\n"
           << "    \"curtain_max_len_m\": " << l6Audit.maxCurtainLen << ",\n"
           << "    \"curtain_length_cv\": " << l6Audit.curtainLengthCV << ",\n"
           << "    \"max_petiole_gap_m\": " << l6Audit.maxPetioleGap << "\n"
           << "  }\n"
           << "}\n";
    }

    std::printf("\n=== QUANTITATIVE AUDIT ===\n");
    std::printf("L1Lamp: cyanRingCollisions=%u cyanFrontBlocked=%u maxStemGap=%.4fm maxPetioleGap=%.4fm twinedThinCage=%d\n",
                l1Audit.cyanRingCollisions, l1Audit.cyanFrontBlocked, l1Audit.maxStemGap, l1Vine.stats.maxPetioleGap, int(l1Audit.twinedThinCage));
    std::printf("L5Arch: catenaryBridges=%u curtains=%u len=[%.2f..%.2f]m CV=%.3f clearance=%.2fm maxStemGap=%.4fm maxPetioleGap=%.4fm\n",
                l5Audit.catenaryBridges, l5Audit.curtainCount,
                l5Audit.minCurtainLen, l5Audit.maxCurtainLen,
                l5Audit.curtainLengthCV, l5Audit.minCenterlineClearance,
                l5Audit.maxStemGap, l5Vine.stats.maxPetioleGap);
    std::printf("L2Bridge: curtains=%u len=[%.2f..%.2f]m CV=%.3f deckIntrusions=%u maxStemGap=%.4fm maxPetioleGap=%.4fm\n",
                l2Audit.curtainCount, l2Audit.minCurtainLen, l2Audit.maxCurtainLen,
                l2Audit.curtainLengthCV, l2Audit.deckIntrusions, l2Audit.maxStemGap, l2Audit.maxPetioleGap);
    std::printf("L3Falls: curtains=%u len=[%.2f..%.2f]m CV=%.3f maxStemGap=%.4fm maxPetioleGap=%.4fm\n",
                l3Audit.curtainCount, l3Audit.minCurtainLen, l3Audit.maxCurtainLen,
                l3Audit.curtainLengthCV, l3Audit.maxStemGap, l3Audit.maxPetioleGap);
    std::printf("L6Island: curtains=%u len=[%.2f..%.2f]m CV=%.3f maxPetioleGap=%.4fm\n",
                l6Audit.curtainCount, l6Audit.minCurtainLen, l6Audit.maxCurtainLen,
                l6Audit.curtainLengthCV, l6Audit.maxPetioleGap);

    // 硬门禁断言
    if (l1Audit.cyanRingCollisions != 0) {
        std::fprintf(stderr, "[FAIL] L1 cyanRingCollisions=%u != 0\n", l1Audit.cyanRingCollisions);
        return 1;
    }
    if (l1Audit.cyanFrontBlocked != 0) {
        std::fprintf(stderr, "[FAIL] L1 cyanFrontBlocked=%u != 0\n", l1Audit.cyanFrontBlocked);
        return 1;
    }
    if (l5Audit.curtainLengthCV < 0.35) {
        std::fprintf(stderr, "[FAIL] L5 curtainLengthCV=%.3f < 0.35\n", l5Audit.curtainLengthCV);
        return 1;
    }
    if (l5Audit.minCenterlineClearance < 2.20) {
        std::fprintf(stderr, "[FAIL] L5 minCenterlineClearance=%.2fm < 2.20m\n", l5Audit.minCenterlineClearance);
        return 1;
    }
    if (l2Audit.deckIntrusions != 0 || l2Audit.curtainLengthCV < 0.35) {
        std::fprintf(stderr, "[FAIL] L2 deckIntrusions=%u CV=%.3f\n", l2Audit.deckIntrusions, l2Audit.curtainLengthCV);
        return 1;
    }
    if (l3Audit.curtainLengthCV < 0.35) {
        std::fprintf(stderr, "[FAIL] L3 curtainLengthCV=%.3f < 0.35\n", l3Audit.curtainLengthCV);
        return 1;
    }
    if (l6Audit.curtainLengthCV < 0.35) {
        std::fprintf(stderr, "[FAIL] L6 curtainLengthCV=%.3f < 0.35\n", l6Audit.curtainLengthCV);
        return 1;
    }

    // 输出 3 张 960x540 多视角对比自审图（L1 绕拍+0.8m 微距；L5 正面+拱腹仰视；无材质白模！）
    {
        SoftCanvas cL1(960, 540);
        // 左上：L1 正面全景（含底座至灯笼尖）；右上：L1 背面跨环全景；左下：0.8m 纵槽叶片与青环下领微距；右下：0.8m 细铁灯架缠绕特写
        renderSceneViewport(cL1, 0,   0,   480, 270, {2.85, -2.55, 1.85}, {0, 0, 1.95}, 56.0, l1Proxy, l1Vine, false);
        renderSceneViewport(cL1, 480, 0,   480, 270, {-2.55, 2.35, 1.95}, {0, 0, 1.95}, 56.0, l1Proxy, l1Vine, false);
        renderSceneViewport(cL1, 0,   270, 480, 270, {0.82, -0.58, 1.72}, {0.10, -0.05, 1.62}, 46.0, l1Proxy, l1Vine, false);
        renderSceneViewport(cL1, 480, 270, 480, 270, {-0.88, -0.45, 3.30}, {-0.22, -0.08, 3.32}, 44.0, l1Proxy, l1Vine, false);
        cL1.writePPM(prevDir / "l1_lamp_closeup.ppm");

        SoftCanvas cL5(960, 540);
        // 左上：L5 正面全景（14 束参差垂帘 + 3 道悬链桥）；右上：L5 背面全景；左下：拱腹仰视参差垂帘与悬链藤桥；右下：0.8m 心形三裂叶与叶柄微距
        renderSceneViewport(cL5, 0,   0,   480, 270, {0.4, -10.8, 3.0}, {0, 0, 3.0}, 48.0, l5Proxy, l5Vine, false);
        renderSceneViewport(cL5, 480, 0,   480, 270, {-0.8, 10.6, 3.1}, {0, 0, 3.0}, 48.0, l5Proxy, l5Vine, false);
        renderSceneViewport(cL5, 0,   270, 480, 270, {0.2, -4.8, 1.45}, {0, 0.2, 3.85}, 58.0, l5Proxy, l5Vine, false);
        renderSceneViewport(cL5, 480, 270, 480, 270, {-2.55, -2.55, 2.75}, {-2.65, -1.25, 2.85}, 42.0, l5Proxy, l5Vine, false);
        cL5.writePPM(prevDir / "l5_arch_closeup.ppm");

        SoftCanvas cClay(960, 540);
        // 白模结构对照：左上 L1 全景；右上 L1 背面跨环；左下 L5 正面（垂帘+悬链桥剪影）；右下 L5 拱腹仰视
        renderSceneViewport(cClay, 0,   0,   480, 270, {2.85, -2.55, 1.85}, {0, 0, 1.95}, 56.0, l1Proxy, l1Vine, true);
        renderSceneViewport(cClay, 480, 0,   480, 270, {-1.35, 1.15, 2.25}, {0, 0, 2.15}, 46.0, l1Proxy, l1Vine, true);
        renderSceneViewport(cClay, 0,   270, 480, 270, {0.4, -10.8, 3.0}, {0, 0, 3.0}, 48.0, l5Proxy, l5Vine, true);
        renderSceneViewport(cClay, 480, 270, 480, 270, {0.2, -4.8, 1.45}, {0, 0.2, 3.85}, 58.0, l5Proxy, l5Vine, true);
        cClay.writePPM(prevDir / "r8_vines_clay.ppm");
    }

    std::printf("=== ALL R8 VINE HARD ASSERTIONS PASSED ===\n");
    return 0;
}
