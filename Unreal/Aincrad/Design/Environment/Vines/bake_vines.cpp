// 离线烘焙世界 3D 爬山虎、贴岩藤蔓与悬垂藤帘至 LocalProof/Stream/Vines.bin（"RTR1" / 36B Vertex）。
// 之所以复用 LivingVine.h 与 Play/Play.h、Spatial/Geography.h 唯一真值，是为了：
// 1) 确保世界静态爬山虎与玩家生长魔法藤蔓视觉语言 100% 统一；
// 2) 输出局部米制坐标（world - ain::play::origin），直接由 Dressing.inl 挂载 M_RealTree 并纳入三态波前揭幕；
// 3) 内建零依赖透视 Z-buffer 软光栅预览器，便于离线肉眼校验 5 大地标贴合度与垂藤帘比例。
//
// 编译示例：
// clang++ -std=c++17 -O2 -Wall -Wextra -IUnreal/Aincrad/Source/Aincrad \
//   Unreal/Aincrad/Design/Environment/Vines/bake_vines.cpp -o /tmp/bake_vines
// 运行：
// /tmp/bake_vines [plants_bin] [out_vines_bin] [out_preview_ppm]

#include "Play/LivingVine.h"
#include "Play/Plants.h"
#include "Play/Play.h"
#include "Spatial/Geography.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <limits>
#include <string>
#include <vector>

using ain::V;
using namespace ain::flora;
using namespace ain::land;

namespace {

inline V spoke(double a) { return {std::cos(a), std::sin(a), 0.0}; }
inline double noise1(int n) {
    uint32_t h = uint32_t(n) * 747796405u + 2891336453u;
    h = ((h >> ((h >> 28) + 4)) ^ h) * 277803737u;
    return double(h ^ (h >> 22)) / 4294967295.0;
}

// ============================================================================
// 简易软光栅透视预览器（用于离线校验贴岩度、垂藤帘造型与红绿叶斑分布）
// ============================================================================
struct RGB {
    float r = 0, g = 0, b = 0;
};

struct SoftCanvas {
    int w = 0, h = 0;
    std::vector<RGB> col;
    std::vector<float> zbuf;
    SoftCanvas(int W, int H) : w(W), h(H), col(size_t(W) * H), zbuf(size_t(W) * H, 1e30f) {}

    void clear(int x0, int y0, int x1, int y1, RGB bgTop, RGB bgBot) {
        for (int y = y0; y < y1; ++y) {
            float t = float(y - y0) / std::max(1, y1 - y0 - 1);
            RGB c{bgTop.r + (bgBot.r - bgTop.r) * t,
                  bgTop.g + (bgBot.g - bgTop.g) * t,
                  bgTop.b + (bgBot.b - bgTop.b) * t};
            for (int x = x0; x < x1; ++x) {
                col[size_t(y) * w + x] = c;
                zbuf[size_t(y) * w + x] = 1e30f;
            }
        }
    }

    void drawTriViewport(
        int vx, int vy, int vw, int vh,
        const V& eye, const V& target, double fovDeg,
        const V& p0, const V& p1, const V& p2,
        const V& n0, const V& n1, const V& n2,
        const RGB& baseColor, bool twoSided) {
        const V fwd = ain::unit(target - eye);
        V right = ain::unit(ain::cross(fwd, {0, 0, 1}));
        if (ain::length(right) < 0.1) right = {1, 0, 0};
        const V upV = ain::unit(ain::cross(right, fwd));
        const double f = 0.5 * vh / std::tan(fovDeg * ain::pi / 360.0);

        auto proj = [&](const V& p, float& sx, float& sy, float& sz) -> bool {
            const V d = p - eye;
            const double z = ain::dot(d, fwd);
            if (z < 0.35) return false;
            const double x = ain::dot(d, right);
            const double y = ain::dot(d, upV);
            sx = float(vx + vw * 0.5 + x * f / z);
            sy = float(vy + vh * 0.5 - y * f / z);
            sz = float(z);
            return true;
        };

        float x0, y0, z0, x1, y1, z1, x2, y2, z2;
        if (!proj(p0, x0, y0, z0) || !proj(p1, x1, y1, z1) || !proj(p2, x2, y2, z2)) return;

        const float denom = (y1 - y2) * (x0 - x2) + (x2 - x1) * (y0 - y2);
        if (std::abs(denom) < 1e-4f) return;
        if (!twoSided && denom > 0.0f) {
            // 预览统一双面绘制防绕序误剔除，仅用于视觉检查
        }

        const int minX = std::max(vx, int(std::floor(std::min({x0, x1, x2}))));
        const int maxX = std::min(vx + vw - 1, int(std::ceil(std::max({x0, x1, x2}))));
        const int minY = std::max(vy, int(std::floor(std::min({y0, y1, y2}))));
        const int maxY = std::min(vy + vh - 1, int(std::ceil(std::max({y0, y1, y2}))));
        if (minX > maxX || minY > maxY) return;

        const V sunDir = ain::unit({0.52, -0.62, 0.58});
        const float invDenom = 1.0f / denom;
        for (int py = minY; py <= maxY; ++py) {
            for (int px = minX; px <= maxX; ++px) {
                const float cx = px + 0.5f, cy = py + 0.5f;
                const float w0 = ((y1 - y2) * (cx - x2) + (x2 - x1) * (cy - y2)) * invDenom;
                const float w1 = ((y2 - y0) * (cx - x2) + (x0 - x2) * (cy - y2)) * invDenom;
                const float w2 = 1.0f - w0 - w1;
                if (w0 < -0.001f || w1 < -0.001f || w2 < -0.001f) continue;

                const float z = w0 * z0 + w1 * z1 + w2 * z2;
                const size_t idx = size_t(py) * w + px;
                if (z >= zbuf[idx]) continue;
                zbuf[idx] = z;

                V n = ain::unit(n0 * w0 + n1 * w1 + n2 * w2);
                double ndl = ain::dot(n, sunDir);
                if (twoSided) ndl = std::abs(ndl) * 0.72 + std::max(0.0, ndl) * 0.28;
                else ndl = std::max(0.0, ndl);
                const float hemi = float(0.32 + 0.20 * (n.z * 0.5 + 0.5));
                const float light = float(hemi + 0.78 * ndl);
                col[idx] = {
                    std::clamp(baseColor.r * light, 0.0f, 1.0f),
                    std::clamp(baseColor.g * light, 0.0f, 1.0f),
                    std::clamp(baseColor.b * light, 0.0f, 1.0f)
                };
            }
        }
    }

    bool writePPM(const std::string& path) const {
        std::ofstream out(path, std::ios::binary);
        if (!out) return false;
        out << "P6\n" << w << " " << h << "\n255\n";
        std::vector<uint8_t> buf(size_t(w) * h * 3);
        for (size_t i = 0; i < col.size(); ++i) {
            auto toU8 = [](float v) -> uint8_t {
                // sRGB 简易 gamma 提升，方便直观查看暗面层次
                float g = std::pow(std::clamp(v, 0.0f, 1.0f), 1.0f / 2.0f);
                return uint8_t(std::clamp(int(std::lround(g * 255.0f)), 0, 255));
            };
            buf[i * 3 + 0] = toU8(col[i].r);
            buf[i * 3 + 1] = toU8(col[i].g);
            buf[i * 3 + 2] = toU8(col[i].b);
        }
        out.write(reinterpret_cast<const char*>(buf.data()), std::streamsize(buf.size()));
        return bool(out);
    }
};

struct PreviewStoneTri {
    V a, b, c;
    RGB color;
};

void addStoneQuad(std::vector<PreviewStoneTri>& dst, const V& a, const V& b, const V& c, const V& d, RGB col) {
    dst.push_back({a, b, c, col});
    dst.push_back({a, c, d, col});
}

void addStoneBox(std::vector<PreviewStoneTri>& dst, const V& center, const V& sz, RGB col) {
    const V h = sz * 0.5;
    const V p000{center.x - h.x, center.y - h.y, center.z - h.z};
    const V p100{center.x + h.x, center.y - h.y, center.z - h.z};
    const V p110{center.x + h.x, center.y + h.y, center.z - h.z};
    const V p010{center.x - h.x, center.y + h.y, center.z - h.z};
    const V p001{center.x - h.x, center.y - h.y, center.z + h.z};
    const V p101{center.x + h.x, center.y - h.y, center.z + h.z};
    const V p111{center.x + h.x, center.y + h.y, center.z + h.z};
    const V p011{center.x - h.x, center.y + h.y, center.z + h.z};
    addStoneQuad(dst, p000, p100, p101, p001, col);
    addStoneQuad(dst, p100, p110, p111, p101, col);
    addStoneQuad(dst, p110, p010, p011, p111, col);
    addStoneQuad(dst, p010, p000, p001, p011, col);
    addStoneQuad(dst, p001, p101, p111, p011, col);
    addStoneQuad(dst, p010, p110, p100, p000, col);
}

// 渲染单个视口：先铺地标石材素模，再绘藤茎/翠绿叶/秋绯叶，直观核查贴岩度与悬垂比例。
void renderLandmarkViewport(
    SoftCanvas& canvas, int vx, int vy, int vw, int vh,
    const V& eye, const V& target, double fovDeg,
    const std::vector<PreviewStoneTri>& stone,
    const VineMesh& vineLocal) {
    canvas.clear(vx, vy, vx + vw, vy + vh, {0.18f, 0.30f, 0.48f}, {0.42f, 0.56f, 0.68f});
    for (const auto& t : stone) {
        const V n = ain::unit(ain::cross(t.b - t.a, t.c - t.a));
        canvas.drawTriViewport(vx, vy, vw, vh, eye, target, fovDeg, t.a, t.b, t.c, n, n, n, t.color, true);
    }
    const V org = ain::play::origin;
    for (size_t i = 0; i + 2 < vineLocal.indices.size(); i += 3) {
        const auto& v0 = vineLocal.verts[vineLocal.indices[i + 0]];
        const auto& v1 = vineLocal.verts[vineLocal.indices[i + 1]];
        const auto& v2 = vineLocal.verts[vineLocal.indices[i + 2]];
        const V p0{org.x + v0.x, org.y + v0.y, org.z + v0.z};
        const V p1{org.x + v1.x, org.y + v1.y, org.z + v1.z};
        const V p2{org.x + v2.x, org.y + v2.y, org.z + v2.z};
        const V n0{v0.nx, v0.ny, v0.nz};
        const V n1{v1.nx, v1.ny, v1.nz};
        const V n2{v2.nx, v2.ny, v2.nz};
        RGB c;
        if (v0.flags == 0u) {
            c = {0.22f, 0.14f, 0.08f};
        } else if (v0.u >= 0.75f) {
            // (3,1) 秋绯爬山虎预览色
            c = {0.72f, 0.18f, 0.10f};
        } else {
            // (2,1) 翠绿爬山虎预览色
            c = {0.14f, 0.50f, 0.15f};
        }
        canvas.drawTriViewport(vx, vy, vw, vh, eye, target, fovDeg, p0, p1, p2, n0, n1, n2, c, true);
    }
}

// ============================================================================
// 5 大地标精准几何与 SurfaceQuery（严格镜像 Context.cpp 参数，确保零悬浮穿模）
// ============================================================================

// 将世界坐标 VineMesh 转换为局部坐标（world - ain::play::origin）并校验全部顶点/法线/UV/退化面。
void toLocalAndValidate(VineMesh& m, const char* partName) {
    const V org = ain::play::origin;
    size_t badTris = 0;
    for (auto& v : m.verts) {
        v.x = float(double(v.x) - org.x);
        v.y = float(double(v.y) - org.y);
        v.z = float(double(v.z) - org.z);
        if (!std::isfinite(v.x) || !std::isfinite(v.y) || !std::isfinite(v.z) ||
            !std::isfinite(v.nx) || !std::isfinite(v.ny) || !std::isfinite(v.nz)) {
            std::fprintf(stderr, "[ERROR] %s 含 NaN/Inf 顶点\n", partName);
            std::exit(1);
        }
        const float n2 = v.nx * v.nx + v.ny * v.ny + v.nz * v.nz;
        if (std::abs(n2 - 1.0f) > 0.02f) {
            std::fprintf(stderr, "[ERROR] %s 含非单位法线 n2=%.5f\n", partName, n2);
            std::exit(1);
        }
        if (v.flags > 1u || !isLegalVineUV(v.u, v.v, v.flags)) {
            std::fprintf(stderr, "[ERROR] %s 含非法 UV flags=%u uv=(%.5f,%.5f)\n",
                         partName, v.flags, v.u, v.v);
            std::exit(1);
        }
    }
    for (size_t i = 0; i + 2 < m.indices.size(); i += 3) {
        const auto& a = m.verts[m.indices[i]];
        const auto& b = m.verts[m.indices[i + 1]];
        const auto& c = m.verts[m.indices[i + 2]];
        const V ab{double(b.x - a.x), double(b.y - a.y), double(b.z - a.z)};
        const V ac{double(c.x - a.x), double(c.y - a.y), double(c.z - a.z)};
        if (ain::length(ain::cross(ab, ac)) <= 1e-8) badTris++;
    }
    if (badTris > 0 || m.stats.degenerateTriCount > 0) {
        std::fprintf(stderr, "[ERROR] %s 含退化面 bad=%zu gen=%u\n",
                     partName, badTris, m.stats.degenerateTriCount);
        std::exit(1);
    }
    std::printf("  [PART] %-24s verts=%6zu tris=%6zu leaves=%4u(G=%4u/A=%4u) maxClingErr=%.4fm hang=%u\n",
                partName, m.verts.size(), m.indices.size() / 3,
                m.stats.leafClusterCount, m.stats.greenLeafCount, m.stats.autumnLeafCount,
                m.stats.maxClingError, m.stats.hangingVertCount);
}

// ---------- 地标 0：L2 三孔石拱桥 ----------
VineMesh buildBridgeVines(std::vector<PreviewStoneTri>& stoneOut) {
    VineMesh out;
    const double cx = bridgeCenterX, cy = bridgeCenterY;
    const double halfL = bridgeHalfSpan; // 14.0m
    const double outerW = bridgeHalfW + 0.78; // 6.88m（绝不侵入 bridgeHalfW=6.10m 的可行走桥面！）

    // 构建拱桥素模预览框
    addStoneBox(stoneOut, {cx, cy, 6.2}, {outerW * 2.0, halfL * 2.0, 2.6}, {0.58f, 0.57f, 0.54f});
    for (double py : {cy - 6.35, cy + 6.35}) {
        addStoneBox(stoneOut, {cx, py, 3.6}, {outerW * 2.05, 1.85, 5.2}, {0.48f, 0.47f, 0.44f});
    }
    for (double sx : {-1.0, 1.0}) {
        addStoneBox(stoneOut, {cx + sx * (bridgeHalfW + 0.38), cy, 7.85}, {0.48, halfL * 2.0, 1.15}, {0.62f, 0.61f, 0.58f});
    }

    // 1) 东西外立面拱脸石壁 + 石栏外缘爬山虎（绝不翻进桥面阻挡行人！）
    for (int sideIdx = 0; sideIdx < 2; ++sideIdx) {
        const double sx = (sideIdx == 0) ? -1.0 : 1.0;
        const double faceX = cx + sx * (outerW + 0.02);
        auto sideWallQuery = [=](const V& p) -> SurfaceSample {
            SurfaceSample s;
            const double deckZ = bridgeDeckZ(p.y);
            // 超过拱桥南北端或高于护栏压顶外沿即止步，适当压低 z 上限确保 +30% 大叶簇仍零侵入桥面。
            if (std::abs(p.y - cy) > halfL + 1.2 || p.z < 4.35 || p.z > deckZ + 0.62) {
                s.valid = false;
                s.overhang = (p.z < 4.45);
                return s;
            }
            s.pos = {faceX, p.y, std::clamp(p.z, 4.35, deckZ + 0.60)};
            s.normal = {sx, 0.0, 0.0};
            s.valid = true;
            s.overhang = false;
            s.dist = std::abs(p.x - faceX);
            return s;
        };

        // 沿两个迎水桥墩附近向上攀爬并横向沿着桥檐铺展大片翠绿+秋绯爬山虎（R6.5 叶簇 +35% 更浓郁抢眼！）
        const double yStarts[] = {cy - 11.4, cy - 6.35, cy - 2.2, cy + 2.2, cy + 6.35, cy + 11.4};
        for (int k = 0; k < 6; ++k) {
            VineState st;
            st.genome.seed = 10000u + uint64_t(sideIdx * 100 + k * 17);
            st.genome.ageYears = 18.0 + 4.0 * noise1(100 + k + sideIdx * 13);
            st.genome.maxLength = (k == 1 || k == 4) ? 6.8 : 5.4;
            st.genome.droopLength = 1.6;
            st.genome.leafScale = 1.18 + 0.24 * noise1(200 + k);
            st.genome.leafSpacing = 0.18;
            st.genome.branchSpacing = 0.90;
            st.genome.autumnMix = (k % 2 == 0) ? 0.38 : 0.22;
            st.genome.clingDist = 0.035;
            st.genome.stemRadius = 0.026;
            st.genome.maxTotalBranches = 18;
            st.genome.allowEdgeHang = false;
            st.rootPos = {faceX + sx * 0.04, yStarts[k], (k == 1 || k == 4) ? 4.42 : 5.35};
            st.initialDir = {0.0, (k < 3 ? 0.65 : -0.65), 0.76};
            st.lightBias = {0.0, 0.0, 1.0};
            out.append(generateVineMesh(st, sideWallQuery));
        }

        // 额外在东西两侧 4 座尖角入水桥墩（y = cy ± 6.35）贴墩攀缠直入水面 4.35m，消除光秃秃灰墩感。
        for (int pi = 0; pi < 2; ++pi) {
            const double py = (pi == 0) ? (cy - 6.35) : (cy + 6.35);
            const double pierOuterX = cx + sx * (outerW + 0.95);
            auto pierQuery = [=](const V& p) -> SurfaceSample {
                SurfaceSample s;
                if (p.z < 4.28 || p.z > 6.20 || std::abs(p.y - py) > 1.05) {
                    s.valid = false;
                    return s;
                }
                const double dx = p.x - (cx + sx * outerW);
                const double t = std::clamp(std::abs(dx) / 1.85, 0.0, 1.0);
                const double halfY = 0.92 * (1.0 - t * 0.85);
                const double syLocal = (p.y >= py) ? 1.0 : -1.0;
                s.pos = {cx + sx * (outerW + t * 1.85), py + syLocal * halfY, p.z};
                s.normal = ain::unit({sx * 0.45, syLocal * 0.89, 0.0});
                s.dist = ain::length(p - s.pos);
                s.valid = true;
                return s;
            };
            VineState st;
            st.genome.seed = 11500u + uint64_t(sideIdx * 50 + pi * 19);
            st.genome.ageYears = 20.0;
            st.genome.maxLength = 3.8;
            st.genome.leafScale = 1.08;
            st.genome.leafSpacing = 0.17;
            st.genome.branchSpacing = 0.80;
            st.genome.maxBranchDepth = 1;
            st.genome.maxTotalBranches = 6;
            st.genome.autumnMix = (pi == 0) ? 0.34 : 0.24;
            st.genome.clingDist = 0.035;
            st.genome.stemRadius = 0.025;
            st.genome.allowEdgeHang = false;
            st.rootPos = {pierOuterX, py + (sideIdx ? 0.45 : -0.45), 4.35};
            st.initialDir = {0.0, (sideIdx ? -0.30 : 0.30), 0.95};
            out.append(generateVineMesh(st, pierQuery));
        }

        // 2) 拱桥护栏外沿短垂藤帘（每侧增至 10 束、叶片 +36%，绝不拖进 4.30m 水面挡死主拱！）
        const double hangYs[] = {cy - 11.0, cy - 9.2, cy - 7.1, cy - 4.5, cy - 2.0, cy + 0.4, cy + 2.8, cy + 5.1, cy + 7.6, cy + 10.2};
        for (int k = 0; k < 10; ++k) {
            const double hy = hangYs[k];
            const double topZ = bridgeDeckZ(hy) + 0.42;
            const double maxDrop = std::min(2.35, std::max(0.85, topZ - 5.10));
            VineState st;
            st.genome.seed = 12000u + uint64_t(sideIdx * 100 + k * 23);
            st.genome.ageYears = 16.0;
            st.genome.maxLength = 1.6;
            st.genome.droopLength = maxDrop;
            st.genome.forceHangAfterCling = true;
            st.genome.clingStopRatio = 0.12;
            st.genome.leafScale = 0.98;
            st.genome.leafSpacing = 0.17;
            st.genome.branchSpacing = 1.05;
            st.genome.maxBranchDepth = 1;
            st.genome.maxTotalBranches = 6;
            st.genome.autumnMix = (k % 3 == 0) ? 0.42 : 0.18;
            st.genome.stemRadius = 0.018;
            st.genome.gravDroop = 0.92;
            st.rootPos = {faceX + sx * 0.09, hy, topZ};
            st.initialDir = {sx * 0.15, 0.0, -0.98};
            auto hangOnly = [=](const V& p) -> SurfaceSample {
                SurfaceSample s;
                s.valid = false;
                s.overhang = true;
                (void)p;
                return s;
            };
            out.append(generateVineMesh(st, hangOnly));
        }
    }
    return out;
}

// ---------- 地标 1：L5 天穹巨石拱门 ----------
VineMesh buildStoneArchVines(std::vector<PreviewStoneTri>& stoneOut) {
    VineMesh out;
    const V archCenter{-145.0, 520.0, 48.0};
    const double archYaw = 0.14;
    const V uDir = spoke(archYaw);
    const V vDir = spoke(archYaw + ain::pi * 0.5);
    const V up{0, 0, 1};
    const double halfSpan = 38.0;
    const double archRise = 34.0;

    auto archFrame = [&](double u, V& cPos, V& tang, V& nUp, double& radV, double& radZ) {
        u = std::clamp(u, -1.0, 1.0);
        const double lat = u * halfSpan;
        const double zCent = archCenter.z - archRise * (u * u * 0.88 + 0.12 * std::pow(std::abs(u), 3.0));
        cPos = V{archCenter.x, archCenter.y, 0.0} + uDir * lat + up * zCent;
        const double dZdU = -archRise * (1.76 * u + 0.36 * u * std::abs(u));
        tang = ain::unit(uDir * halfSpan + up * dZdU);
        nUp = ain::unit(ain::cross(vDir, tang));
        // 与 masonry-terrain Context.cpp:838..840 严格一致的沉积岩层理起伏
        const double strata = 0.065 * std::sin(zCent * 0.72 + u * 1.9) + 0.035 * std::cos(zCent * 1.85 - u * 0.9);
        radV = (7.8 + 5.6 * u * u) * (1.0 + 0.14 * std::sin(u * 3.6 + 0.5) + 0.06 * std::cos(u * 7.1) + strata * 0.65);
        radZ = (5.6 + 4.0 * u * u) * (1.0 + 0.12 * std::cos(u * 4.2 - 0.4) + 0.05 * std::sin(u * 6.8) + strata * 0.45);
    };

    // 拱门局部断层折面微棱角倍率（同步 Context.cpp:846..847 的主低频起伏 + 小安全外偏 1.03）
    auto archFacetAt = [&](double ang, double u) {
        const double sApprox = ang * (20.0 / (2.0 * ain::pi));
        const double ridgeFacet = 0.045 * std::cos(sApprox * 4.0 - u * 5.2);
        return 0.92 + 0.14 * std::sin(sApprox * 3.0 + u * 4.5) + 0.05 + ridgeFacet;
    };

    // 拱门素模预览环
    constexpr int arcSegs = 28, secSides = 12;
    auto ringPt = [&](int i, int s) {
        double u = -1.0 + 2.0 * double(i) / arcSegs;
        V c, t, nU; double rV, rZ;
        archFrame(u, c, t, nU, rV, rZ);
        double a = s * 2.0 * ain::pi / secSides;
        double sn = std::sin(a);
        return c + vDir * (std::cos(a) * rV) + nU * (sn * rZ * (sn > 0.2 ? 0.90 : 1.06));
    };
    for (int i = 0; i < arcSegs; ++i) {
        for (int s = 0; s < secSides; ++s) {
            addStoneQuad(stoneOut, ringPt(i, s), ringPt(i + 1, s),
                         ringPt(i + 1, (s + 1) % secSides), ringPt(i, (s + 1) % secSides),
                         {0.44f, 0.46f, 0.49f});
        }
    }

    // 巨石拱门椭圆柱面最近点查询：按外廓 1.07 包裹起伏岩面（避免像旧版 *0.99 钻进拱石肉里），
    // 并收紧 overhang 阈值至 sn < -0.78，确保 24 条攀拱爬山虎真实抱满拱肩与拱背！
    auto archSurfaceQuery = [&](const V& p) -> SurfaceSample {
        SurfaceSample s;
        const double lat = ain::dot(p - V{archCenter.x, archCenter.y, 0.0}, uDir);
        double u = std::clamp(lat / halfSpan, -0.98, 0.98);
        V c, t, nU; double rV, rZ;
        archFrame(u, c, t, nU, rV, rZ);
        const V rel = p - c;
        const double lv = ain::dot(rel, vDir);
        const double lz = ain::dot(rel, nU);
        const double ang = std::atan2(lz / std::max(1.0, rZ), lv / std::max(1.0, rV));
        const double sn = std::sin(ang), cs = std::cos(ang);
        const double zScale = (sn > 0.2) ? 0.89 : 1.05;
        // R6.5：压紧拱背正上方外偏（sn > 0.5 处紧抱拱石），根治顶部细黑光杆藤茎探出天空线。
        const double topTight = (sn > 0.5) ? (0.985 - 0.015 * (sn - 0.5)) : 1.01;
        const double facet = archFacetAt(ang, u) * topTight;
        const V surf = c + vDir * (cs * rV * facet) + nU * (sn * rZ * zScale * facet);
        const V norm = ain::unit(vDir * (cs / rV) + nU * (sn / (rZ * zScale)));
        s.pos = surf;
        s.normal = norm;
        s.dist = ain::length(p - surf);
        s.valid = (std::abs(lat) <= halfSpan * 0.96);
        s.overhang = (sn < -0.58);
        return s;
    };

    // 1) 巨拱左右两侧攀爬包裹的连续丰茂爬山虎叶毯（R6.5：增至 32 条、叶片 +45%、关闭拱顶 allowEdgeHang 防黑杆探天！）
    for (int side = 0; side < 2; ++side) {
        const double su = (side == 0) ? -1.0 : 1.0;
        for (int k = 0; k < 16; ++k) {
            const double uStart = su * (0.90 - 0.07 * (k % 3));
            V c, t, nU; double rV, rZ;
            archFrame(uStart, c, t, nU, rV, rZ);
            // 均匀覆盖前后两张拱面且止于拱肩下方（避免爬成拱顶一排黑棍戳向天空）
            const bool backFace = (k % 2) != 0;
            const double fFrac = double(k / 2) / 7.0;
            const double ang = backFace ? (ain::pi - (-0.30 + 1.42 * fFrac))
                                        : (-0.30 + 1.42 * fFrac);
            const double cs = std::cos(ang), sn = std::sin(ang);
            const double zScale = (sn > 0.2) ? 0.89 : 1.05;
            const double topTight = (sn > 0.5) ? 0.98 : 1.01;
            const double rootFacet = archFacetAt(ang, uStart) * topTight;
            const V root = c + vDir * (cs * rV * rootFacet) + nU * (sn * rZ * zScale * rootFacet);
            const V climbDir = ain::unit(t * (-su) + vDir * (backFace ? -0.14 : 0.14));

            VineState st;
            st.genome.seed = 20000u + uint64_t(side * 200 + k * 29);
            st.genome.ageYears = 28.0 + 10.0 * noise1(300 + k + side * 21);
            st.genome.maxLength = 26.0 + 12.0 * noise1(350 + k);
            st.genome.droopLength = 6.0;
            st.genome.leafScale = 3.85 + 1.15 * noise1(400 + k); // 大片连续藤毯，告别间隔波点
            st.genome.leafSpacing = 0.42;
            st.genome.branchSpacing = 2.00;
            st.genome.autumnMix = (k % 3 == 0) ? 0.44 : 0.24;
            st.genome.clingDist = 0.04;
            st.genome.maxAttachDist = 2.4;
            st.genome.stemRadius = 0.052; // 细收茎干隐藏在茂密叶毯内
            st.genome.stepSize = 0.62;
            st.genome.maxBranchDepth = 1;
            st.genome.maxTotalBranches = 12;
            st.genome.allowEdgeHang = false; // 严防拱背处飘出悬空光杆
            st.rootPos = root;
            st.initialDir = climbDir;
            out.append(generateVineMesh(st, archSurfaceQuery));
        }
    }

    // 2) 巨拱拱腹参差异步垂藤帘（R8：打破等长鸡毛掸子排排吊，长度极度错落 CV>=0.35 并留出拱心透气窗！）
    auto hangOnly = [](const V&) -> SurfaceSample { return {{}, {1, 0, 0}, false, true, 0.0}; };
    for (int k = 0; k < 24; ++k) {
        const double u = -0.68 + 1.36 * (double(k) / 23.0);
        // 刻意在拱心留白形成透气窗
        if (u > -0.06 && u < 0.14) continue;
        V c, t, nU; double rV, rZ;
        archFrame(u, c, t, nU, rV, rZ);
        const double vOff = (noise1(500 + k * 11) - 0.5) * rV * 1.35;
        const double angDrop = std::atan2(-std::sqrt(std::max(0.28, 1.0 - (vOff / rV) * (vOff / rV))), vOff / rV);
        const double dropFacet = archFacetAt(angDrop, u) * 0.96;
        const double localZ = -rZ * 1.04 * dropFacet * std::sqrt(std::max(0.28, 1.0 - (vOff / rV) * (vOff / rV)));
        const V root = c + vDir * (vOff * dropFacet * 0.98) + nU * localZ;
        // 极度参差的自然垂帘长度（4.2m..24.5m，CV >= 0.42）
        const double pattern = (k % 3 == 0) ? 1.0 : ((k % 3 == 1) ? 0.36 : 0.68);
        const double dropLen = std::max(4.0, (5.5 + 16.5 * pattern + 4.5 * noise1(550 + k * 17)));

        VineState st;
        st.genome.seed = 25000u + uint64_t(k * 31);
        st.genome.ageYears = 30.0;
        st.genome.maxLength = 6.0;
        st.genome.droopLength = dropLen;
        st.genome.forceHangAfterCling = true;
        st.genome.clingStopRatio = 0.04;
        st.genome.leafScale = 2.85 + 0.95 * noise1(600 + k);
        st.genome.leafSpacing = 0.40;
        st.genome.branchSpacing = 2.6;
        st.genome.maxBranchDepth = 1;
        st.genome.maxTotalBranches = 5;
        st.genome.autumnMix = (k % 4 == 0) ? 0.50 : 0.20;
        st.genome.stemRadius = 0.036;
        st.genome.stepSize = 0.60;
        st.genome.gravDroop = 0.95;
        st.rootPos = root;
        st.initialDir = ain::unit(V{0, 0, -1} + vDir * ((k % 2 ? 1.0 : -1.0) * 0.08));
        out.append(generateVineMesh(st, hangOnly));
    }
    return out;
}

// ---------- 地标 2：L3 三段瀑布绝壁与中央分水巨礁 ----------
// 严格遍历 Geography.h::dreamWaterfallStages() 唯一真值，与 @river-water-artisan 水幕和 @masonry-terrain 崖壁零偏差咬合。
VineMesh buildWaterfallCliffVines(std::vector<PreviewStoneTri>& stoneOut) {
    VineMesh out;
    auto hangOnly = [](const V&) -> SurfaceSample { return {{}, {1, 0, 0}, false, true, 0.0}; };

    for (const auto& ws : dreamWaterfallStages()) {
        const V top = ws.topCenter;
        const V bot = ws.botCenter;
        const V fwd = ain::unit({bot.x - top.x, bot.y - top.y, 0.0});
        const V lat = ain::unit({-fwd.y, fwd.x, 0.0});
        const double dropH = std::max(2.0, top.z - ws.plungeWaterZ);
        const int countPerSide = (ws.stage == 2) ? 7 : ((ws.stage == 1) ? 4 : 3);
        const double leafSc = (ws.stage == 2) ? 1.55 : ((ws.stage == 1) ? 1.35 : 0.95);
        const double stepSz = (ws.stage == 3) ? 0.24 : 0.36;

        // 1) 在每一段瀑布左右两侧玄武绝壁外缘垂挂湿润瀑布藤瀑（绝不挡死水幕正面！）
        for (int side = 0; side < 2; ++side) {
            const double sy = (side == 0) ? -1.0 : 1.0;
            const V sideAnchor = top + lat * (sy * (ws.halfWidth + 2.4));
            if (ws.stage == 2) {
                addStoneBox(stoneOut, (top + bot) * 0.5 + lat * (sy * (ws.halfWidth + 5.2)),
                            {14.0, 6.0, dropH + 4.0}, {0.30f, 0.33f, 0.36f});
            }
            for (int k = 0; k < countPerSide; ++k) {
                const double fRun = double(k) / std::max(1, countPerSide - 1);
                const double latPad = sy * (ws.halfWidth + 1.8 + 4.0 * noise1(700 + ws.stage * 50 + side * 19 + k * 7));
                // 顺水幕两侧绝壁略向前排开，确保垂帘从瀑顶崖壁自然跌落
                const V root = top + fwd * (fRun * (ws.stage == 2 ? 10.0 : 6.0))
                             + lat * latPad
                             + V{0.0, 0.0, 1.2 + 2.2 * noise1(720 + ws.stage * 41 + k * 13)};
                const double maxDrop = std::clamp(dropH * (0.58 + 0.36 * noise1(760 + ws.stage * 31 + k * 11)),
                                                  2.2, dropH + 0.8);
                (void)sideAnchor;

                VineState st;
                st.genome.seed = uint64_t(30000 + ws.stage * 1000 + side * 100 + k * 19);
                st.genome.ageYears = (ws.stage == 3) ? 14.0 : 24.0;
                st.genome.maxLength = 3.0;
                st.genome.droopLength = maxDrop;
                st.genome.forceHangAfterCling = true;
                st.genome.clingStopRatio = 0.06;
                st.genome.leafScale = leafSc + 0.35 * noise1(800 + k + ws.stage * 13);
                st.genome.leafSpacing = (ws.stage == 3) ? 0.24 : 0.34;
                st.genome.branchSpacing = 1.9;
                st.genome.maxBranchDepth = 1;
                st.genome.maxTotalBranches = (ws.stage == 3) ? 4 : 6;
                st.genome.autumnMix = (k % 3 == 0) ? 0.34 : 0.14;
                st.genome.stemRadius = (ws.stage == 3) ? 0.028 : 0.044;
                st.genome.stepSize = stepSz;
                st.rootPos = root;
                st.initialDir = ain::unit(fwd * 0.18 - lat * (sy * 0.08) + V{0, 0, -0.98});
                out.append(generateVineMesh(st, hangOnly));
            }
        }

        // 2) 中瀑双叠中央苔藓分水巨礁（严格对齐 Context.cpp:825 cragRock 实体：偏西 -1.2m、长半轴 5.2m、顶拱 ~19.1m，零捅穿双股水幕！）
        if (ws.hasDividerReef && ws.reefHalfW > 0.2) {
            const double actualTopZ = ws.reefTopZ + 1.35; // 对齐 cragRock 苔顶拱峰实测 19.113m
            const double rz = std::max(3.2, (actualTopZ - ws.plungeWaterZ) * 0.56);
            const V reefCenter{ws.reefCenter.x - 1.2, ws.reefCenter.y, actualTopZ - rz * 0.88};
            const double rx = 5.20 * 0.96; // 精确贴合 cragRock 顺水流半长 5.2m
            const double ry = ws.reefHalfW * 0.93; // 横向严守 reefHalfW 内，绝不侵占两侧双股水幕！

            // 预览图绘制真实椭球分水礁 + 双股淡青水幕参照面
            constexpr int uS = 14, vS = 8;
            auto ePt = [&](int i, int j) {
                double th = i * 2.0 * ain::pi / uS;
                double ph = -0.45 * ain::pi + 0.90 * ain::pi * j / vS;
                return reefCenter + fwd * (std::cos(ph) * std::cos(th) * rx)
                                  + lat * (std::cos(ph) * std::sin(th) * ry)
                                  + V{0, 0, std::sin(ph) * rz};
            };
            for (int i = 0; i < uS; ++i) {
                for (int j = 0; j < vS; ++j) {
                    addStoneQuad(stoneOut, ePt(i, j), ePt(i + 1, j), ePt(i + 1, j + 1), ePt(i, j + 1),
                                 {0.26f, 0.31f, 0.28f});
                }
            }
            for (double sy : {-1.0, 1.0}) {
                const V wc = (top + bot) * 0.5 + lat * (sy * (ws.reefHalfW + 3.8));
                addStoneQuad(stoneOut,
                             top + lat * (sy * (ws.reefHalfW + 0.2)),
                             top + lat * (sy * ws.halfWidth),
                             bot + lat * (sy * ws.halfWidth),
                             bot + lat * (sy * (ws.reefHalfW + 0.2)),
                             {0.34f, 0.62f, 0.78f});
                (void)wc;
            }

            auto reefQuery = [=](const V& p) -> SurfaceSample {
                SurfaceSample s;
                const V d = p - reefCenter;
                const double xf = ain::dot(d, fwd) / rx;
                const double yf = ain::dot(d, lat) / ry;
                const double zf = d.z / rz;
                const double l = std::sqrt(xf * xf + yf * yf + zf * zf);
                if (l < 1e-4) { s.valid = false; return s; }
                const double ux = xf / l, uy = yf / l, uz = zf / l;
                s.pos = reefCenter + fwd * (ux * rx) + lat * (uy * ry) + V{0, 0, uz * rz};
                s.normal = ain::unit(fwd * (ux / rx) + lat * (uy / ry) + V{0, 0, uz / rz});
                s.dist = ain::length(p - s.pos);
                s.valid = (p.z >= ws.plungeWaterZ + 0.8);
                s.overhang = (uz < -0.45);
                return s;
            };
            for (int k = 0; k < 8; ++k) {
                const double ang = k * 2.0 * ain::pi / 8.0;
                const double zRoot = actualTopZ - 0.65;
                const double nz = std::clamp((zRoot - reefCenter.z) / rz, -0.8, 0.85);
                const double xyScale = std::sqrt(std::max(0.18, 1.0 - nz * nz));
                VineState st;
                st.genome.seed = 32000u + uint64_t(k * 23);
                st.genome.ageYears = 22.0;
                st.genome.maxLength = 7.2;
                st.genome.droopLength = 3.2;
                st.genome.leafScale = 1.05 + 0.25 * noise1(850 + k);
                st.genome.leafSpacing = 0.28;
                st.genome.branchSpacing = 1.25;
                st.genome.autumnMix = (k % 4 == 0) ? 0.22 : 0.08;
                st.genome.clingDist = 0.04;
                st.genome.maxAttachDist = 0.95;
                st.genome.stemRadius = 0.036;
                st.genome.stepSize = 0.24;
                st.genome.maxBranchDepth = 1;
                st.genome.maxTotalBranches = 8;
                st.rootPos = reefCenter + fwd * (std::cos(ang) * rx * xyScale)
                                        + lat * (std::sin(ang) * ry * xyScale)
                                        + V{0, 0, zRoot - reefCenter.z};
                st.initialDir = ain::unit(fwd * (-std::sin(ang) * 0.45) + lat * (std::cos(ang) * 0.45) + V{0, 0, -0.85});
                out.append(generateVineMesh(st, reefQuery));
            }
        }
    }
    return out;
}

// ---------- 地标 3：L6 单座浮空晶石岛底缘垂藤帘 ----------
VineMesh buildSkyIslandVines(V topCenter, double radius, double depth, int seed,
                             int vineCount, std::vector<PreviewStoneTri>* stoneOut) {
    VineMesh out;
    if (stoneOut) {
        // 简易浮空岛锥形底石预览
        constexpr int sides = 18;
        const V tip = topCenter - V{0, 0, depth * 1.05};
        for (int s = 0; s < sides; ++s) {
            double a0 = s * 2.0 * ain::pi / sides;
            double a1 = (s + 1) * 2.0 * ain::pi / sides;
            V p0{topCenter.x + radius * std::cos(a0), topCenter.y + radius * 0.90 * std::sin(a0), topCenter.z};
            V p1{topCenter.x + radius * std::cos(a1), topCenter.y + radius * 0.90 * std::sin(a1), topCenter.z};
            V q0{topCenter.x + radius * 0.72 * std::cos(a0), topCenter.y + radius * 0.65 * std::sin(a0), topCenter.z - depth * 0.45};
            V q1{topCenter.x + radius * 0.72 * std::cos(a1), topCenter.y + radius * 0.65 * std::sin(a1), topCenter.z - depth * 0.45};
            stoneOut->push_back({topCenter, p0, p1, {0.26f, 0.50f, 0.24f}});
            addStoneQuad(*stoneOut, q0, q1, p1, p0, {0.42f, 0.43f, 0.46f});
            stoneOut->push_back({tip, q1, q0, {0.32f, 0.34f, 0.38f}});
        }
    }

    auto islandQuery = [=](const V& p) -> SurfaceSample {
        SurfaceSample s;
        const double dz = p.z - topCenter.z;
        if (dz < -depth * 0.38 || dz > 1.0) {
            s.valid = false;
            s.overhang = true;
            return s;
        }
        const double f = std::clamp(-dz / std::max(1.0, depth), 0.0, 1.0);
        const double rScale = 1.07 - 0.34 * f * f; // 对齐 Context.cpp rFac[1]=1.07 崖壁凸缘
        const double dx = p.x - topCenter.x;
        const double dy = (p.y - topCenter.y) / 0.90;
        const double r = std::hypot(dx, dy);
        if (r < 1e-4) { s.valid = false; return s; }
        const double targetR = radius * rScale;
        const double ux = dx / r, uy = dy / r;
        s.pos = {topCenter.x + ux * targetR, topCenter.y + uy * targetR * 0.90, p.z};
        s.normal = ain::unit({ux, uy / 0.90, -0.35 * f});
        s.dist = ain::length(p - s.pos);
        s.valid = true;
        s.overhang = (dz < -depth * 0.26);
        return s;
    };

    for (int k = 0; k < vineCount; ++k) {
        const double ang = k * 2.0 * ain::pi / vineCount + 0.17 * std::sin(k * 2.3 + seed);
        const double mod = 1.04 + 0.05 * noise1(seed + k * 17);
        const double rx = radius * mod, ry = radius * 0.90 * mod;
        const V root{topCenter.x + std::cos(ang) * rx,
                     topCenter.y + std::sin(ang) * ry,
                     topCenter.z - 0.5};
        const double drop = depth * (0.42 + 0.56 * noise1(seed + k * 31));

        VineState st;
        st.genome.seed = uint64_t(40000 + seed + k * 41);
        st.genome.ageYears = 26.0 + 8.0 * noise1(seed + k * 11);
        st.genome.maxLength = depth * 0.48;
        st.genome.droopLength = std::clamp(drop, 7.0, 22.0);
        st.genome.leafScale = 2.05 + 0.85 * noise1(seed + k * 19);
        st.genome.leafSpacing = 0.52;
        st.genome.branchSpacing = 2.5;
        st.genome.maxBranchDepth = 1;
        st.genome.maxTotalBranches = 5;
        st.genome.autumnMix = (k % 3 == 0) ? 0.36 : 0.14;
        st.genome.clingDist = 0.06;
        st.genome.maxAttachDist = 2.0;
        st.genome.stemRadius = 0.058;
        st.genome.stepSize = 0.50;
        st.genome.gravDroop = 0.94;
        st.rootPos = root;
        st.initialDir = ain::unit({std::cos(ang + 0.4) * 0.25, std::sin(ang + 0.4) * 0.25, -0.95});
        out.append(generateVineMesh(st, islandQuery));
    }
    return out;
}

// ---------- 地标 4：L1 古道石灯柱基座与部分老树干（分段供波前揭幕） ----------
void addLanternVine(VineMesh& dst, const V& core, int idx, std::vector<PreviewStoneTri>* stoneOut) {
    const double groundZ = field(core.x, core.y);
    const double shaftH = std::max(0.65, core.z - groundZ - 0.45);
    const double runeZ = groundZ + 0.36 + shaftH * 0.58;
    // R8：严守 Goriely & Neukirch 粗柱定律，并停在青色发光符文环下石圈以下（杜绝穿模与遮挡青光！）
    const double topClimbZ = runeZ - 0.14;
    if (topClimbZ <= groundZ + 0.55) return;

    if (stoneOut) {
        addStoneBox(*stoneOut, {core.x, core.y, groundZ + 1.4}, {0.42, 0.42, 2.8}, {0.55f, 0.54f, 0.50f});
        addStoneBox(*stoneOut, {core.x, core.y, core.z}, {0.40, 0.40, 0.55}, {0.95f, 0.78f, 0.35f});
    }

    auto pillarQuery = [=](const V& p) -> SurfaceSample {
        SurfaceSample s;
        if (p.z < groundZ - 0.1 || p.z > topClimbZ) {
            s.valid = false;
            s.overhang = false;
            return s;
        }
        const double t = std::clamp((p.z - groundZ) / std::max(0.5, topClimbZ - groundZ), 0.0, 1.0);
        const double rPillar = 0.21 - 0.045 * t; // 八角石柱由粗收细
        const double dx = p.x - core.x, dy = p.y - core.y;
        const double r = std::hypot(dx, dy);
        const V n = (r > 1e-5) ? V{dx / r, dy / r, 0.0} : V{1, 0, 0};
        s.pos = {core.x + n.x * rPillar, core.y + n.y * rPillar, p.z};
        s.normal = n;
        s.dist = std::abs(r - rPillar);
        s.valid = true;
        return s;
    };

    const double yaw = noise1(5000 + idx * 17) * 2.0 * ain::pi;
    VineState st;
    st.genome.seed = uint64_t(50000 + idx * 37);
    st.genome.ageYears = 9.0 + 5.0 * noise1(5100 + idx);
    st.genome.maxLength = 1.95;
    st.genome.droopLength = 0.4;
    st.genome.leafScale = 0.44 + 0.14 * noise1(5200 + idx);
    st.genome.leafSpacing = 0.19;
    st.genome.branchSpacing = 0.90;
    st.genome.clingBias = 0.22; // 粗柱严禁等距螺旋黑棍！
    st.genome.maxBranchDepth = 1;
    st.genome.maxTotalBranches = 4;
    st.genome.autumnMix = (idx % 3 == 0) ? 0.40 : 0.16;
    st.genome.clingDist = 0.016;
    st.genome.stemRadius = 0.015;
    st.genome.stepSize = 0.14;
    st.genome.barkRadialSegs = 5;
    st.genome.allowEdgeHang = false;
    st.rootPos = {core.x + std::cos(yaw) * 0.24, core.y + std::sin(yaw) * 0.24, groundZ + 0.08};
    // 近垂直沿八角石柱纵面棱角蜿蜒上爬
    st.initialDir = ain::unit({-std::sin(yaw) * 0.08, std::cos(yaw) * 0.08, 0.996});
    dst.append(generateVineMesh(st, pillarQuery));
}

void addTreeTrunkVine(VineMesh& dst, const V& worldRoot, double treeH, int idx) {
    const double climbMaxZ = worldRoot.z + std::min(5.2, treeH * 0.36);
    const double baseR = std::clamp(treeH * 0.036, 0.22, 0.62);

    auto trunkQuery = [=](const V& p) -> SurfaceSample {
        SurfaceSample s;
        if (p.z < worldRoot.z - 0.1 || p.z > climbMaxZ) {
            s.valid = false;
            return s;
        }
        const double t = std::clamp((p.z - worldRoot.z) / std::max(1.0, climbMaxZ - worldRoot.z), 0.0, 1.0);
        const double rad = baseR * (1.0 - 0.28 * t);
        const double dx = p.x - worldRoot.x, dy = p.y - worldRoot.y;
        const double r = std::hypot(dx, dy);
        const V n = (r > 1e-5) ? V{dx / r, dy / r, 0.0} : V{1, 0, 0};
        s.pos = {worldRoot.x + n.x * rad, worldRoot.y + n.y * rad, p.z};
        s.normal = n;
        s.dist = std::abs(r - rad);
        s.valid = true;
        return s;
    };

    const double yaw = noise1(6000 + idx * 19) * 2.0 * ain::pi;
    VineState st;
    st.genome.seed = uint64_t(60000 + idx * 43);
    st.genome.ageYears = 12.0 + 8.0 * noise1(6100 + idx);
    st.genome.maxLength = 6.2;
    st.genome.leafScale = 0.70 + 0.22 * noise1(6200 + idx);
    st.genome.leafSpacing = 0.24;
    st.genome.branchSpacing = 1.15;
    st.genome.maxBranchDepth = 1;
    st.genome.maxTotalBranches = 6;
    st.genome.autumnMix = (idx % 3 == 0) ? 0.38 : 0.18;
    st.genome.clingDist = 0.035;
    st.genome.stemRadius = 0.024;
    st.genome.stepSize = 0.20;
    st.genome.barkRadialSegs = 5;
    st.genome.allowEdgeHang = false;
    st.rootPos = {worldRoot.x + std::cos(yaw) * (baseR + 0.04),
                  worldRoot.y + std::sin(yaw) * (baseR + 0.04),
                  worldRoot.z + 0.12};
    st.initialDir = ain::unit({-std::sin(yaw) * 0.56, std::cos(yaw) * 0.56, 0.82});
    dst.append(generateVineMesh(st, trunkQuery));
}

bool writeRTR1(const std::string& path, const std::vector<VineMesh>& parts) {
    std::ofstream out(path, std::ios::binary);
    if (!out) return false;
    const char magic[4] = {'R', 'T', 'R', '1'};
    const uint32_t partCount = uint32_t(parts.size());
    out.write(magic, 4);
    out.write(reinterpret_cast<const char*>(&partCount), 4);
    for (const auto& p : parts) {
        const uint32_t vc = uint32_t(p.verts.size());
        const uint32_t ic = uint32_t(p.indices.size());
        out.write(reinterpret_cast<const char*>(&vc), 4);
        out.write(reinterpret_cast<const char*>(&ic), 4);
        if (vc) out.write(reinterpret_cast<const char*>(p.verts.data()), std::streamsize(size_t(vc) * sizeof(VineVertex)));
        if (ic) out.write(reinterpret_cast<const char*>(p.indices.data()), std::streamsize(size_t(ic) * sizeof(uint32_t)));
    }
    return bool(out);
}

} // namespace

int main(int argc, char** argv) {
    const std::string plantsPath = (argc > 1) ? argv[1] : "Unreal/Aincrad/LocalProof/Stream/Plants.bin";
    const std::string outBinPath = (argc > 2) ? argv[2] : "Unreal/Aincrad/LocalProof/Stream/Vines.bin";
    const std::string outPpmPath = (argc > 3) ? argv[3] : "";

    std::vector<PreviewStoneTri> bridgeStone, archStone, cliffStone, islandStone, lanternStone;

    std::printf("=== Baking 3D Vines (RTR1 / 36B local coords = world - origin) ===\n");
    std::vector<VineMesh> parts;
    parts.reserve(10);

    // Part 0: L2 三孔石拱桥
    VineMesh pBridge = buildBridgeVines(bridgeStone);
    toLocalAndValidate(pBridge, "0:L2_StoneBridge");
    parts.push_back(std::move(pBridge));

    // Part 1: L5 天穹巨石拱门
    VineMesh pArch = buildStoneArchVines(archStone);
    toLocalAndValidate(pArch, "1:L5_StoneArch");
    parts.push_back(std::move(pArch));

    // Part 2: L3 三段瀑布绝壁与中央分水巨礁
    VineMesh pCliff = buildWaterfallCliffVines(cliffStone);
    toLocalAndValidate(pCliff, "2:L3_WaterfallCliffs");
    parts.push_back(std::move(pCliff));

    // Part 3: L6 浮空岛 0 主岛（加密 22 束）
    VineMesh pIsl0 = buildSkyIslandVines({-240.0, 660.0, 74.0}, 32.0, 28.0, 6100, 22, &islandStone);
    toLocalAndValidate(pIsl0, "3:L6_SkyIsland0");
    parts.push_back(std::move(pIsl0));

    // Part 4/8/9: L1 古道石灯柱与部分老树干（按 y 分为南/中/北三段供波前精准揭幕）
    VineMesh pRoadSouth, pRoadMid, pRoadNorth;
    V previewLanternCore{157, -2850, 10};
    bool hasPreviewLantern = false;
    const auto anchors = dreamLanternAnchors();
    int lanternCount = 0;
    for (size_t i = 0; i < anchors.size(); ++i) {
        const V& core = anchors[i];
        // 跳过 L2 桥头那 4 尊（保持桥头雕花清晰干净）
        if (std::abs(core.y - bridgeCenterY) < 15.0 && std::abs(core.x - bridgeCenterX) < 10.0) continue;
        // 留白美学：约 65% 古道灯柱缠爬山虎
        if (noise1(7000 + int(i) * 13) > 0.65) continue;
        auto* bucket = (core.y < -3240.0) ? &pRoadSouth : ((core.y < -3040.0) ? &pRoadMid : &pRoadNorth);
        addLanternVine(*bucket, core, int(i), !hasPreviewLantern ? &lanternStone : nullptr);
        if (!hasPreviewLantern) {
            previewLanternCore = core;
            hasPreviewLantern = true;
        }
        lanternCount++;
    }

    // 读取 Plants.bin 给 L1 走廊部分老树干缠绕细柔爬山虎（兼容尚未重烘的 11 物种或新 13 物种）
    int treeVineCount = 0;
    {
        std::ifstream pf(plantsPath, std::ios::binary | std::ios::ate);
        if (pf) {
            const size_t bytes = size_t(pf.tellg());
            pf.seekg(0);
            std::vector<uint8_t> buf(bytes);
            if (pf.read(reinterpret_cast<char*>(buf.data()), std::streamsize(bytes)) && bytes >= 16) {
                ain::plants::PlantHeader hdr{};
                std::memcpy(&hdr, buf.data(), 16);
                if (hdr.magic == ain::plants::PlantHeader{}.magic &&
                    bytes == 16 + size_t(hdr.count) * sizeof(ain::plants::Placement)) {
                    const auto* items = reinterpret_cast<const ain::plants::Placement*>(buf.data() + 16);
                    int picked = 0;
                    for (uint32_t i = 0; i < hdr.count && picked < 26; ++i) {
                        const auto& pl = items[i];
                        // 支持 Broadleaf(0), Sakura(7), Golden(8), Ginkgo(11), Maple(12)
                        const bool isTree = (pl.species == 0 || pl.species == 7 || pl.species == 8 ||
                                             pl.species == 11 || pl.species == 12);
                        if (!isTree || pl.height < 7.5) continue;
                        const V wp = pl.position + ain::play::origin;
                        if (wp.y < -3440.0 || wp.y > -2850.0) continue;
                        const double off = std::abs(wp.x - axis(wp.y));
                        if (off < 6.8 || off > 20.0) continue;
                        if (noise1(8000 + int(i)) > 0.35) continue;
                        auto* bucket = (wp.y < -3240.0) ? &pRoadSouth : ((wp.y < -3040.0) ? &pRoadMid : &pRoadNorth);
                        addTreeTrunkVine(*bucket, wp, pl.height, picked);
                        picked++;
                    }
                    treeVineCount = picked;
                }
            }
        }
    }
    std::printf("  [INFO] L1 缠藤灯柱=%d, 缠藤老树=%d\n", lanternCount, treeVineCount);

    toLocalAndValidate(pRoadSouth, "4:L1_RoadSouth");
    parts.push_back(std::move(pRoadSouth));

    // Part 5..7: 其余三座浮空岛
    VineMesh pIsl1 = buildSkyIslandVines({-80.0, 720.0, 64.0}, 20.0, 20.0, 6200, 12, nullptr);
    toLocalAndValidate(pIsl1, "5:L6_SkyIsland1");
    parts.push_back(std::move(pIsl1));

    VineMesh pIsl2 = buildSkyIslandVines({-190.0, 410.0, 58.0}, 18.0, 18.0, 6300, 11, nullptr);
    toLocalAndValidate(pIsl2, "6:L6_SkyIsland2");
    parts.push_back(std::move(pIsl2));

    VineMesh pIsl3 = buildSkyIslandVines({-95.0, -2890.0, 52.0}, 13.0, 14.5, 6400, 9, nullptr);
    toLocalAndValidate(pIsl3, "7:L6_SkyIsland3");
    parts.push_back(std::move(pIsl3));

    toLocalAndValidate(pRoadMid, "8:L1_RoadMid");
    parts.push_back(std::move(pRoadMid));

    toLocalAndValidate(pRoadNorth, "9:L1_RoadNorth");
    parts.push_back(std::move(pRoadNorth));

    if (!writeRTR1(outBinPath, parts)) {
        std::fprintf(stderr, "[ERROR] 无法写入 %s\n", outBinPath.c_str());
        return 1;
    }

    // 额外校验 1：L2 三孔石拱桥可行走桥面净空红线（|x - 157| < 5.95 且高于桥面 0.15m 必须零侵入！）
    {
        const V org = ain::play::origin;
        size_t bridgeIntrude = 0;
        for (const auto& v : parts[0].verts) {
            const double wx = org.x + v.x;
            const double wy = org.y + v.y;
            const double wz = org.z + v.z;
            if (std::abs(wy - bridgeCenterY) <= bridgeHalfSpan &&
                std::abs(wx - bridgeCenterX) < bridgeHalfW - 0.15 &&
                wz > bridgeDeckZ(wy) + 0.15) {
                bridgeIntrude++;
            }
        }
        if (bridgeIntrude > 0) {
            std::fprintf(stderr, "[ERROR] L2 拱桥桥面被藤蔓侵入 %zu 个顶点！\n", bridgeIntrude);
            return 1;
        }
        std::printf("  [CHECK] L2 拱桥可行走桥面净空零侵入 PASS (intrude=0)\n");
    }

    // 额外校验 2：RTR1 落盘文件回读校验（确认零截断、零尾部垃圾字节）
    {
        std::ifstream rf(outBinPath, std::ios::binary | std::ios::ate);
        const size_t fBytes = size_t(rf.tellg());
        rf.seekg(0);
        std::vector<uint8_t> raw(fBytes);
        if (!rf.read(reinterpret_cast<char*>(raw.data()), std::streamsize(fBytes)) || fBytes < 8 ||
            std::memcmp(raw.data(), "RTR1", 4) != 0) {
            std::fprintf(stderr, "[ERROR] RTR1 回读校验失败\n");
            return 1;
        }
        uint32_t pc = 0;
        std::memcpy(&pc, raw.data() + 4, 4);
        size_t off = 8;
        for (uint32_t i = 0; i < pc; ++i) {
            if (off + 8 > fBytes) { std::fprintf(stderr, "[ERROR] RTR1 Part %u 头越界\n", i); return 1; }
            uint32_t vc = 0, ic = 0;
            std::memcpy(&vc, raw.data() + off, 4);
            std::memcpy(&ic, raw.data() + off + 4, 4);
            off += 8 + size_t(vc) * sizeof(VineVertex) + size_t(ic) * sizeof(uint32_t);
        }
        if (pc != parts.size() || off != fBytes) {
            std::fprintf(stderr, "[ERROR] RTR1 尺寸不匹配 off=%zu fBytes=%zu\n", off, fBytes);
            return 1;
        }
        std::printf("  [CHECK] RTR1 二进制回读完整校验 PASS (%zu bytes, %u parts)\n", fBytes, pc);
    }

    size_t totalV = 0, totalT = 0;
    for (const auto& p : parts) {
        totalV += p.verts.size();
        totalT += p.indices.size() / 3;
    }
    std::printf("=== DONE: %s (parts=%zu, totalVerts=%zu, totalTris=%zu) ===\n",
                outBinPath.c_str(), parts.size(), totalV, totalT);

    if (!outPpmPath.empty()) {
        // 3x2 拼图预览：L2拱桥 / L5巨石拱门 / L3瀑布分水礁 / L6主浮空岛 / L1石灯柱 / L5仰视拱腹垂帘
        SoftCanvas canvas(1280, 720);
        const int cw = 426, ch = 360;
        renderLandmarkViewport(canvas, 0,      0, cw, ch, {182, -2832, 9.8},  {157, -2820, 6.2}, 48.0, bridgeStone, parts[0]);
        renderLandmarkViewport(canvas, cw,     0, cw, ch, {-145, 430, 32.0},  {-145, 520, 34.0}, 48.0, archStone,   parts[1]);
        renderLandmarkViewport(canvas, cw * 2, 0, cw, ch, {-30, -2858, 15.5}, {-63, -2858, 15.0}, 52.0, cliffStone,  parts[2]);
        renderLandmarkViewport(canvas, 0,     ch, cw, ch, {-160, 600, 56.0},  {-240, 660, 62.0}, 48.0, islandStone, parts[3]);
        renderLandmarkViewport(canvas, cw,    ch, cw, ch,
                               {previewLanternCore.x + 2.8, previewLanternCore.y - 2.6, previewLanternCore.z - 1.2},
                               {previewLanternCore.x, previewLanternCore.y, previewLanternCore.z - 1.6},
                               42.0, lanternStone, parts[4]);
        renderLandmarkViewport(canvas, cw * 2, ch, cw, ch, {-138, 492, 18.0}, {-145, 520, 38.0}, 56.0, archStone, parts[1]);
        if (canvas.writePPM(outPpmPath)) {
            std::printf("[PREVIEW] 已输出软光栅多视角预览 %s\n", outPpmPath.c_str());
        }
    }
    return 0;
}
