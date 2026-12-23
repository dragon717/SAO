// 真 3D 树木资产核心生成器（R6 升级版）：
// 1) 合成 4096x2048 RGBA 的 T_RealCanopy.png（4×2 共 8 个 1024x1024 纯正方形超高清子格）：
//    (0,0) Broadleaf 阔叶绿叶单簇    (1,0) Sakura 五瓣樱花单簇（含嫩芽与小叶）
//    (2,0) Conifer 高山冷杉针叶单簇  (3,0) 100% 数学周期无缝高清纵裂老树皮
//    (0,1) Ginkgo 扇形银杏纯金叶簇   (1,1) Maple 掌状鸡爪槭赤红/橙红/琥珀枫叶簇
//    (2,1) Ivy 大片心形/三裂翠绿爬山虎叶簇  (3,1) Autumn Ivy 大片绯红/琥珀秋色爬山虎叶簇
//    对全部 7 个透明植物子格独立执行 Jump-Flooding 最近邻 RGB 扩边，杜绝远景 Mipmap 黑边与跨格渗色；
// 2) 遵循黄金角 137.5077° 叶序 + Pipe Model 截面积守恒（r_parent^2.2 = sum(r_child^2.2)）
//    + 模拟树龄 ageYears（年轮递增）+ 向光上扬与有机扭曲，生成 7 树种 × 2 龄变体 × 2 LOD = 28 Part 的 RealTrees.bin ("RTR1")；
//    - 严格抬高樱花树（以及红枫）最底垂枝/花串至归一化高度 z >= 0.18，彻底消除低垂花枝擦镜头问题；
//    - 彻底保留 3D 立体圆管骨架与球面外法线转移，LOD1 保持完整饱满 3D 球冠剪影，零 4 分体、零纸片风车；
// 3) 内建带透视/Z-buffer/双面透光的 360° 多视角软光栅转台渲染器与 0.5m 单枝近景叶形自审图。
// R7 升级：保持 T_RealCanopy.png 原封不动（零破坏 Vines.bin 爬山虎 UV！），
// LOD0 彻底摒弃大簇重复纸片卡片，改为“三级细枝嫩梢 + 黄金角连续螺旋着生 + 真 3D 独立微曲面叶片/花朵/针叶束”，
// 每片叶子 UV 精准映射对应图格中已校验无树枝、alpha>=252 的实心叶面子块（mip6 alpha>=0.78..1.00），
// 既保留真叶脉肌理与多色阶过渡（如红枫酒红->绯红->朱红->琥珀金），又实现 100% 真 3D 轮廓零纸片硬边！
// 之所以用零依赖 C++ 而非纯 Python 循环，是因为本机 Python 无 numpy/scipy，C++ -O3 跑 4K×2K 图集与 28 网格仅需 ~2 秒。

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
#include <vector>

namespace {

constexpr double kPi = 3.14159265358979323846;
constexpr double kGoldenAngle = 2.39996322972865332; // 137.507764° 黄金角叶序
constexpr int kCellSize = 1024;
constexpr int kAtlasCols = 4;
constexpr int kAtlasRows = 2;
constexpr int kAtlasW = kCellSize * kAtlasCols; // 4096
constexpr int kAtlasH = kCellSize * kAtlasRows; // 2048

struct Vec3 {
    double x = 0, y = 0, z = 0;
    Vec3 operator+(const Vec3& o) const { return {x + o.x, y + o.y, z + o.z}; }
    Vec3 operator-(const Vec3& o) const { return {x - o.x, y - o.y, z - o.z}; }
    Vec3 operator-() const { return {-x, -y, -z}; }
    Vec3 operator*(double s) const { return {x * s, y * s, z * s}; }
    Vec3 operator/(double s) const { return {x / s, y / s, z / s}; }
    Vec3& operator+=(const Vec3& o) { x += o.x; y += o.y; z += o.z; return *this; }
};

inline double dot(const Vec3& a, const Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vec3 cross(const Vec3& a, const Vec3& b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
inline double len(const Vec3& a) { return std::sqrt(dot(a, a)); }
inline Vec3 normalize(const Vec3& a, const Vec3& fallback = {0, 0, 1}) {
    double l = len(a);
    return (l > 1e-12) ? (a / l) : fallback;
}
inline double clampd(double v, double lo, double hi) { return std::max(lo, std::min(hi, v)); }
inline double lerpd(double a, double b, double t) { return a + (b - a) * t; }
inline double sstep(double e0, double e1, double x) {
    double t = clampd((x - e0) / (e1 - e0), 0.0, 1.0);
    return t * t * (3.0 - 2.0 * t);
}

// 确定性伪随机数生成器（SplitMix64），保证每次烘焙完全可复现、跨平台一致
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
    int rangeInt(int a, int b) { return a + int(nextU64() % uint64_t(b - a + 1)); }
};

inline double hash2(int x, int y, uint32_t seed) {
    uint32_t h = uint32_t(x) * 374761393u + uint32_t(y) * 668265263u + seed * 1442695041u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return double(h ^ (h >> 16)) / 4294967295.0;
}

inline double valueNoise2(double x, double y, uint32_t seed) {
    int ix = int(std::floor(x));
    int iy = int(std::floor(y));
    double fx = x - ix, fy = y - iy;
    fx = fx * fx * (3.0 - 2.0 * fx);
    fy = fy * fy * (3.0 - 2.0 * fy);
    double a = hash2(ix, iy, seed);
    double b = hash2(ix + 1, iy, seed);
    double c = hash2(ix, iy + 1, seed);
    double d = hash2(ix + 1, iy + 1, seed);
    return lerpd(lerpd(a, b, fx), lerpd(c, d, fx), fy);
}

inline double fbm2(double x, double y, uint32_t seed, int oct = 4) {
    double sum = 0.0, amp = 0.5, norm = 0.0;
    for (int i = 0; i < oct; ++i) {
        sum += valueNoise2(x, y, seed + uint32_t(i * 97)) * amp;
        norm += amp;
        x *= 2.03;
        y *= 2.01;
        amp *= 0.5;
    }
    return sum / std::max(1e-9, norm);
}

// 严格整数周期晶格噪声：用于树皮平铺，确保 u=0 与 u=1、v=0 与 v=1 数学全等无缝且不因羽化发糊
inline double pnoise2(double x, double y, int px, int py, uint32_t seed) {
    auto wrapI = [](int v, int p) {
        int r = v % p;
        return r < 0 ? r + p : r;
    };
    int ix = int(std::floor(x));
    int iy = int(std::floor(y));
    double fx = x - ix, fy = y - iy;
    fx = fx * fx * (3.0 - 2.0 * fx);
    fy = fy * fy * (3.0 - 2.0 * fy);
    int x0 = wrapI(ix, px), x1 = wrapI(ix + 1, px);
    int y0 = wrapI(iy, py), y1 = wrapI(iy + 1, py);
    double a = hash2(x0, y0, seed);
    double b = hash2(x1, y0, seed);
    double c = hash2(x0, y1, seed);
    double d = hash2(x1, y1, seed);
    return lerpd(lerpd(a, b, fx), lerpd(c, d, fx), fy);
}

inline double pfbm2(double u, double v, int px, int py, uint32_t seed, int oct = 4) {
    double sum = 0.0, amp = 0.5, norm = 0.0;
    int cx = px, cy = py;
    for (int i = 0; i < oct; ++i) {
        sum += pnoise2(u * cx, v * cy, cx, cy, seed + uint32_t(i * 131)) * amp;
        norm += amp;
        cx *= 2;
        cy *= 2;
        amp *= 0.5;
    }
    return sum / std::max(1e-9, norm);
}

// =========================================================================
// 第一部分：4096x2048 RGBA（4×2，每格 1024x1024）超高清图集生成（含独立 JFA 扩边）
// =========================================================================

struct RGBA {
    double r = 0, g = 0, b = 0, a = 0; // sRGB [0,1] + non-premultiplied alpha
};

struct Canvas {
    int w = 0, h = 0;
    std::vector<RGBA> px;
    Canvas(int W, int H) : w(W), h(H), px(size_t(W) * size_t(H)) {}
    RGBA& at(int x, int y) { return px[size_t(y) * size_t(w) + size_t(x)]; }
    const RGBA& at(int x, int y) const { return px[size_t(y) * size_t(w) + size_t(x)]; }

    // 常规非预乘 Porter-Duff Over 合成，保证半透明抗锯齿边缘不会出现黑边
    void blend(int x, int y, double r, double g, double b, double a) {
        if (x < 0 || y < 0 || x >= w || y >= h || a <= 1e-4) return;
        RGBA& dst = at(x, y);
        double outA = a + dst.a * (1.0 - a);
        if (outA <= 1e-6) return;
        dst.r = (r * a + dst.r * dst.a * (1.0 - a)) / outA;
        dst.g = (g * a + dst.g * dst.a * (1.0 - a)) / outA;
        dst.b = (b * a + dst.b * dst.a * (1.0 - a)) / outA;
        dst.a = outA;
    }

    // 在当前子格内独立执行 Jump-Flooding 最近邻欧氏扩边，防止远景 mipmap 与 bilinear 渗黑
    void dilateRGB() {
        const int N = w * h;
        std::vector<int> seedX(N, -1), seedY(N, -1);
        std::vector<int> nextX(N, -1), nextY(N, -1);
        std::vector<RGBA> solidRGB(px);
        for (int y = 0; y < h; ++y) {
            for (int x = 0; x < w; ++x) {
                int idx = y * w + x;
                // 使用 alpha > 0.25 的纯色像素作为扩散源，剔除最外缘低覆盖抗锯齿灰边
                if (px[idx].a > 0.25) {
                    seedX[idx] = x;
                    seedY[idx] = y;
                }
            }
        }
        int step = 1;
        while (step < std::max(w, h)) step <<= 1;
        step >>= 1;
        for (; step >= 1; step >>= 1) {
            nextX = seedX;
            nextY = seedY;
            for (int y = 0; y < h; ++y) {
                for (int x = 0; x < w; ++x) {
                    int idx = y * w + x;
                    int bx = seedX[idx], by = seedY[idx];
                    int bestD2 = (bx >= 0) ? ((bx - x) * (bx - x) + (by - y) * (by - y)) : 0x7fffffff;
                    for (int dy = -1; dy <= 1; ++dy) {
                        int ny = y + dy * step;
                        if (ny < 0 || ny >= h) continue;
                        for (int dx = -1; dx <= 1; ++dx) {
                            if (dx == 0 && dy == 0) continue;
                            int nx = x + dx * step;
                            if (nx < 0 || nx >= w) continue;
                            int nidx = ny * w + nx;
                            int sx = seedX[nidx], sy = seedY[nidx];
                            if (sx < 0) continue;
                            int d2 = (sx - x) * (sx - x) + (sy - y) * (sy - y);
                            if (d2 < bestD2) {
                                bestD2 = d2;
                                bx = sx;
                                by = sy;
                            }
                        }
                    }
                    nextX[idx] = bx;
                    nextY[idx] = by;
                }
            }
            seedX.swap(nextX);
            seedY.swap(nextY);
        }
        for (int y = 0; y < h; ++y) {
            for (int x = 0; x < w; ++x) {
                int idx = y * w + x;
                if (px[idx].a <= 0.25 && seedX[idx] >= 0) {
                    const RGBA& s = solidRGB[seedY[idx] * w + seedX[idx]];
                    px[idx].r = s.r;
                    px[idx].g = s.g;
                    px[idx].b = s.b;
                }
            }
        }
    }

    // 居中并留出严格安全留白（防止任何嫩芽/花蕾贴边被 UV pad 裁掉）
    Canvas fitSafeMargin(int marginPx, double extraScale = 1.0) const {
        int minX = w, minY = h, maxX = -1, maxY = -1;
        for (int y = 0; y < h; ++y) {
            for (int x = 0; x < w; ++x) {
                if (at(x, y).a > 0.08) {
                    minX = std::min(minX, x);
                    maxX = std::max(maxX, x);
                    minY = std::min(minY, y);
                    maxY = std::max(maxY, y);
                }
            }
        }
        if (maxX <= minX || maxY <= minY) return *this;
        double bw = double(maxX - minX + 1);
        double bh = double(maxY - minY + 1);
        double avail = double(w - marginPx * 2);
        double fitScale = std::min(avail / bw, avail / bh) * extraScale;
        fitScale = std::min(fitScale, std::min(avail / bw, avail / bh)); // 严守不越界
        double scx = 0.5 * (minX + maxX);
        double scy = 0.5 * (minY + maxY);
        double dcx = 0.5 * (w - 1);
        double dcy = 0.5 * (h - 1);

        Canvas out(w, h);
        for (int y = 0; y < h; ++y) {
            for (int x = 0; x < w; ++x) {
                double sx = scx + (x - dcx) / fitScale;
                double sy = scy + (y - dcy) / fitScale;
                int x0 = int(std::floor(sx)), y0 = int(std::floor(sy));
                if (x0 < 0 || y0 < 0 || x0 + 1 >= w || y0 + 1 >= h) continue;
                double fx = sx - x0, fy = sy - y0;
                const RGBA& p00 = at(x0, y0);
                const RGBA& p10 = at(x0 + 1, y0);
                const RGBA& p01 = at(x0, y0 + 1);
                const RGBA& p11 = at(x0 + 1, y0 + 1);
                // 按预乘权重双线性采样，避免透明像素拉黑半透明边缘
                double a00 = p00.a, a10 = p10.a, a01 = p01.a, a11 = p11.a;
                double w00 = (1 - fx) * (1 - fy), w10 = fx * (1 - fy), w01 = (1 - fx) * fy, w11 = fx * fy;
                double outA = w00 * a00 + w10 * a10 + w01 * a01 + w11 * a11;
                if (outA <= 1e-5) continue;
                RGBA o;
                o.r = (w00 * p00.r * a00 + w10 * p10.r * a10 + w01 * p01.r * a01 + w11 * p11.r * a11) / outA;
                o.g = (w00 * p00.g * a00 + w10 * p10.g * a10 + w01 * p01.g * a01 + w11 * p11.g * a11) / outA;
                o.b = (w00 * p00.b * a00 + w10 * p10.b * a10 + w01 * p01.b * a01 + w11 * p11.b * a11) / outA;
                o.a = outA;
                out.at(x, y) = o;
            }
        }
        return out;
    }

    double coverage() const {
        size_t hit = 0;
        for (const auto& p : px) if (p.a >= 0.35) ++hit;
        return double(hit) / double(px.size());
    }
};

// 绘制平滑变粗二次贝塞尔嫩枝/叶柄/爬山虎茎蔓
void drawTwig(Canvas& cv, double x0, double y0, double x1, double y1, double x2, double y2,
              double r0, double r2, double cr, double cg, double cb, uint32_t seed) {
    double approxLen = std::hypot(x1 - x0, y1 - y0) + std::hypot(x2 - x1, y2 - y1);
    int steps = std::max(24, int(approxLen * 1.6));
    for (int i = 0; i <= steps; ++i) {
        double t = double(i) / steps;
        double it = 1.0 - t;
        double cx = it * it * x0 + 2 * it * t * x1 + t * t * x2;
        double cy = it * it * y0 + 2 * it * t * y1 + t * t * y2;
        double r = lerpd(r0, r2, t);
        int ir = int(std::ceil(r + 2.0));
        for (int dy = -ir; dy <= ir; ++dy) {
            for (int dx = -ir; dx <= ir; ++dx) {
                int px = int(std::round(cx)) + dx;
                int py = int(std::round(cy)) + dy;
                double d = std::hypot(px - cx, py - cy);
                double a = sstep(r + 0.9, r - 0.6, d);
                if (a <= 1e-4) continue;
                double n = fbm2(px * 0.08, py * 0.08, seed, 2);
                double shade = 0.72 + 0.42 * (1.0 - d / std::max(1.0, r)) + (n - 0.5) * 0.22;
                cv.blend(px, py, clampd(cr * shade, 0, 1), clampd(cg * shade, 0, 1), clampd(cb * shade, 0, 1), a);
            }
        }
    }
}

// 绘制一片带真实叶脉、微锯齿边缘、自然弯曲与柔和明暗渐变的阔叶
void drawBroadLeaf(Canvas& cv, double bx, double by, double angle, double lengthPx, double widthPx,
                   double bend, double tintR, double tintG, double tintB, double aoScale, uint32_t seed) {
    const double ca = std::cos(angle), sa = std::sin(angle);
    const double pad = std::max(lengthPx, widthPx) * 1.2 + 8.0;
    const double mx = bx + ca * lengthPx * 0.5;
    const double my = by + sa * lengthPx * 0.5;
    int x0 = std::max(0, int(mx - pad));
    int x1 = std::min(cv.w - 1, int(mx + pad));
    int y0 = std::max(0, int(my - pad));
    int y1 = std::min(cv.h - 1, int(my + pad));

    for (int py = y0; py <= y1; ++py) {
        for (int px = x0; px <= x1; ++px) {
            double rx = px - bx;
            double ry = py - by;
            double u = rx * ca + ry * sa;
            double v = -rx * sa + ry * ca;
            double t = u / lengthPx;
            if (t < 0.0 || t > 1.0) continue;

            double centerV = bend * widthPx * t * (1.0 - t * 0.35);
            double dv = v - centerV;
            double baseShape = std::sin(clampd(t, 0.0, 1.0) * kPi);
            double widthProfile = std::pow(baseShape, 0.72) * (1.18 - 0.36 * t) * widthPx * 0.5;
            if (t > 0.03 && t < 0.94) {
                double tooth = 0.055 * (0.5 + 0.5 * std::sin(t * 28.0 * kPi + (dv > 0 ? 0.3 : 1.1)));
                widthProfile *= (1.0 + tooth * baseShape);
            }
            double distEdge = widthProfile - std::abs(dv);
            double alpha = sstep(-1.2, 1.4, distEdge);
            if (alpha <= 1e-4) continue;

            double vn = std::abs(dv) / std::max(1.0, widthProfile);
            double midVein = std::exp(-std::pow(std::abs(dv) / std::max(1.2, widthPx * 0.024 * (1.0 - 0.5 * t)), 2.0));
            double sideCoord = (t * 7.2 - std::pow(vn, 0.85) * 2.15);
            double sideFrac = sideCoord - std::floor(sideCoord);
            double sideDist = std::min(sideFrac, 1.0 - sideFrac);
            double sideVein = std::exp(-std::pow(sideDist / 0.07, 2.0)) * sstep(0.08, 0.25, t) * (1.0 - sstep(0.82, 0.99, vn)) * 0.55;

            double micro = fbm2(px * 0.055, py * 0.055, seed, 3);
            double ridge = std::sin(sideFrac * kPi) * 0.07;
            double foldShade = (dv > 0) ? 1.04 : 0.93;
            double tipBright = lerpd(0.84, 1.16, t);
            double edgeDark = lerpd(1.0, 0.88, vn * vn);
            double light = aoScale * foldShade * tipBright * edgeDark * (0.90 + 0.18 * micro + ridge);

            double r = tintR * light;
            double g = tintG * light;
            double b = tintB * light;
            double veinMix = clampd(midVein * 0.65 + sideVein * 0.35, 0.0, 0.72);
            r = lerpd(r, clampd(tintR * 1.38 + 0.05, 0, 1), veinMix);
            g = lerpd(g, clampd(tintG * 1.24 + 0.06, 0, 1), veinMix);
            b = lerpd(b, clampd(tintB * 1.08 + 0.02, 0, 1), veinMix);
            cv.blend(px, py, clampd(r, 0, 1), clampd(g, 0, 1), clampd(b, 0, 1), alpha);
        }
    }
}

// 绘制一朵五瓣心形微凹樱花（中性亮白粉细节，便于 VertexColor 与 M_RealTree 染出清透柔粉）
void drawSakuraBlossom(Canvas& cv, double cx, double cy, double radius, double rot,
                       double aspect, double warmShift, double aoScale, uint32_t seed) {
    const double pad = radius * 1.25 + 6.0;
    int x0 = std::max(0, int(cx - pad)), x1 = std::min(cv.w - 1, int(cx + pad));
    int y0 = std::max(0, int(cy - pad)), y1 = std::min(cv.h - 1, int(cy + pad));
    const double cr = std::cos(rot), sr = std::sin(rot);

    for (int py = y0; py <= y1; ++py) {
        for (int px = x0; px <= x1; ++px) {
            double dx = px - cx, dy = py - cy;
            double lx = dx * cr + dy * sr;
            double ly = (-dx * sr + dy * cr) / aspect;
            double dist = std::hypot(lx, ly);
            if (dist > radius * 1.15) continue;

            double ang = std::atan2(ly, lx);
            double sector = 2.0 * kPi / 5.0;
            double idxF = std::floor((ang + sector * 0.5) / sector);
            double localA = ang - idxF * sector;
            double aNorm = std::abs(localA) / (sector * 0.5);

            double petalLen = radius * (0.94 + 0.09 * std::sin(idxF * 2.3 + seed * 0.1));
            double notch = 0.17 * std::exp(-std::pow(aNorm / 0.16, 2.0));
            double lobe = std::cos(clampd(aNorm, 0.0, 1.0) * kPi * 0.5);
            double maxR = petalLen * (0.13 + 0.87 * std::pow(lobe, 0.35)) * (1.0 - notch);
            double gapMask = sstep(0.99, 0.77, aNorm) + (1.0 - sstep(0.15, 0.33, dist / petalLen));
            maxR *= clampd(gapMask, 0.0, 1.0);

            double distEdge = maxR - dist;
            double alpha = sstep(-1.1, 1.3, distEdge);
            if (alpha <= 1e-4) continue;

            double rn = clampd(dist / std::max(1.0, petalLen), 0.0, 1.0);
            double rib = 0.036 * std::sin(localA * 34.0) * rn;
            double micro = (fbm2(px * 0.09, py * 0.09, seed, 2) - 0.5) * 0.03;
            double petalShade = lerpd(0.84, 1.00, sstep(0.10, 0.75, rn)) * (0.94 + 0.08 * (1.0 - aNorm)) + rib + micro;
            double r = clampd((0.99 - 0.01 * warmShift) * petalShade * aoScale, 0, 1);
            double g = clampd((0.94 - 0.01 * (1.0 - rn) + 0.025 * warmShift) * petalShade * aoScale, 0, 1);
            double b = clampd((0.96 - 0.03 * (1.0 - rn) - 0.035 * warmShift) * petalShade * aoScale, 0, 1);

            double heart = 1.0 - sstep(0.05, 0.31, rn);
            r = lerpd(r, 0.94 * aoScale, heart * 0.62);
            g = lerpd(g, 0.66 * aoScale, heart * 0.62);
            b = lerpd(b, 0.72 * aoScale, heart * 0.62);
            cv.blend(px, py, r, g, b, alpha);
        }
    }

    Rng rng(seed);
    int stamens = rng.rangeInt(9, 12);
    for (int i = 0; i < stamens; ++i) {
        double a = rot + (double(i) / stamens) * 2.0 * kPi + rng.range(-0.2, 0.2);
        double srLen = radius * rng.range(0.15, 0.28);
        double sx = cx + std::cos(a) * srLen;
        double sy = cy + std::sin(a) * srLen * aspect;
        drawTwig(cv, cx, cy, (cx + sx) * 0.5, (cy + sy) * 0.5, sx, sy, 1.3, 0.8,
                 0.95 * aoScale, 0.85 * aoScale, 0.64 * aoScale, seed + uint32_t(i * 13));
        double dotR = radius * 0.048;
        int ir = int(std::ceil(dotR + 1.5));
        for (int dy = -ir; dy <= ir; ++dy) {
            for (int dx = -ir; dx <= ir; ++dx) {
                int px = int(std::round(sx)) + dx, py = int(std::round(sy)) + dy;
                double d = std::hypot(px - sx, py - sy);
                double da = sstep(dotR + 0.8, dotR - 0.5, d);
                if (da > 1e-4) {
                    cv.blend(px, py, 0.99 * aoScale, 0.82 * aoScale, 0.42 * aoScale, da);
                }
            }
        }
    }
}

void drawBud(Canvas& cv, double cx, double cy, double angle, double r, double aoScale, uint32_t seed) {
    double ex = cx + std::cos(angle) * r * 1.35;
    double ey = cy + std::sin(angle) * r * 1.35;
    drawTwig(cv, cx, cy, (cx + ex) * 0.5, (cy + ey) * 0.5, ex, ey, r * 0.46, r * 0.26,
             0.52 * aoScale, 0.32 * aoScale, 0.36 * aoScale, seed);
    double pad = r * 1.7 + 4.0;
    for (int py = std::max(0, int(ey - pad)); py <= std::min(cv.h - 1, int(ey + pad)); ++py) {
        for (int px = std::max(0, int(ex - pad)); px <= std::min(cv.w - 1, int(ex + pad)); ++px) {
            double d = std::hypot(px - ex, py - ey);
            double a = sstep(r * 0.72 + 1.0, r * 0.72 - 0.8, d);
            if (a > 1e-4) {
                double shade = lerpd(0.84, 1.0, clampd(1.0 - d / std::max(1.0, r), 0, 1)) * aoScale;
                cv.blend(px, py, clampd(0.97 * shade, 0, 1), clampd(0.74 * shade, 0, 1), clampd(0.81 * shade, 0, 1), a);
            }
        }
    }
}

// 绘制一根微弧羽状冷杉松针
void drawNeedle(Canvas& cv, double x0, double y0, double angle, double lengthPx, double widthPx,
                double bend, double aoScale, double tintShift) {
    double mx = x0 + std::cos(angle) * lengthPx * 0.52 - std::sin(angle) * bend * lengthPx;
    double my = y0 + std::sin(angle) * lengthPx * 0.52 + std::cos(angle) * bend * lengthPx;
    double x2 = x0 + std::cos(angle) * lengthPx;
    double y2 = y0 + std::sin(angle) * lengthPx;
    int steps = std::max(18, int(lengthPx * 1.1));
    for (int i = 0; i <= steps; ++i) {
        double t = double(i) / steps;
        double it = 1.0 - t;
        double cx = it * it * x0 + 2 * it * t * mx + t * t * x2;
        double cy = it * it * y0 + 2 * it * t * my + t * t * y2;
        double r = widthPx * (1.0 - 0.78 * std::pow(t, 1.65));
        int ir = int(std::ceil(r + 1.6));
        for (int dy = -ir; dy <= ir; ++dy) {
            for (int dx = -ir; dx <= ir; ++dx) {
                int px = int(std::round(cx)) + dx, py = int(std::round(cy)) + dy;
                double d = std::hypot(px - cx, py - cy);
                double a = sstep(r + 0.85, r - 0.55, d);
                if (a <= 1e-4) continue;
                double spine = 1.0 - clampd(d / std::max(0.8, r), 0.0, 1.0);
                double tip = lerpd(0.70, 1.26, t);
                double baseR = (0.28 + 0.06 * tintShift) * tip * aoScale * (0.85 + 0.25 * spine);
                double baseG = (0.48 + 0.08 * (1.0 - tintShift)) * tip * aoScale * (0.85 + 0.25 * spine);
                double baseB = (0.34 + 0.06 * tintShift) * tip * aoScale * (0.85 + 0.25 * spine);
                cv.blend(px, py, clampd(baseR, 0, 1), clampd(baseG, 0, 1), clampd(baseB, 0, 1), a);
            }
        }
    }
}

// 绘制一片经典双裂扇形银杏金叶（含细长弯曲叶柄、波浪扇缘与叉状放射叶脉）
void drawGinkgoLeaf(Canvas& cv, double bx, double by, double angle, double radiusPx, double halfSpan,
                    double cleftDepth, double rCol, double gCol, double bCol, double aoScale, uint32_t seed) {
    // 细长柔韧银杏叶柄先画在叶片基部下方
    double px0 = bx - std::cos(angle) * radiusPx * 0.42;
    double py0 = by - std::sin(angle) * radiusPx * 0.42;
    double pmx = bx - std::cos(angle + 0.14) * radiusPx * 0.22;
    double pmy = by - std::sin(angle + 0.14) * radiusPx * 0.22;
    drawTwig(cv, px0, py0, pmx, pmy, bx, by, 3.8, 2.5,
             clampd(rCol * 0.68 * aoScale, 0, 1),
             clampd(gCol * 0.62 * aoScale, 0, 1),
             clampd(bCol * 0.55 + 0.04, 0, 1), seed + 9);

    const double ca = std::cos(angle), sa = std::sin(angle);
    const double pad = radiusPx * 1.18 + 8.0;
    int x0 = std::max(0, int(bx + ca * radiusPx * 0.5 - pad));
    int x1 = std::min(cv.w - 1, int(bx + ca * radiusPx * 0.5 + pad));
    int y0 = std::max(0, int(by + sa * radiusPx * 0.5 - pad));
    int y1 = std::min(cv.h - 1, int(by + sa * radiusPx * 0.5 + pad));

    for (int py = y0; py <= y1; ++py) {
        for (int px = x0; px <= x1; ++px) {
            double rx = px - bx, ry = py - by;
            double lx = rx * ca + ry * sa;
            double ly = -rx * sa + ry * ca;
            double dist = std::hypot(lx, ly);
            if (dist < 0.5 || dist > radiusPx * 1.14) continue;
            double theta = std::atan2(ly, lx);
            double absT = std::abs(theta);
            if (absT > halfSpan + 0.12) continue;

            // 两侧扇边略呈微凹弧收，外弧饱满并带标志性双裂中央深缺口 + 细腻荷叶波浪边
            double sideEdge = sstep(halfSpan + 0.02, halfSpan - 0.06, absT);
            double cleft = cleftDepth * std::exp(-std::pow(theta / 0.115, 2.0));
            double twinLobe = 0.96 + 0.06 * std::sin((absT / halfSpan) * kPi);
            double ruffle = 0.038 * std::sin(theta * 15.0 + seed * 0.37) + 0.020 * std::cos(theta * 29.0 + seed * 0.19);
            double outerR = radiusPx * (twinLobe + ruffle) * (1.0 - cleft);
            // 扇叶两侧直线斜边柔顺融合
            double distOuter = outerR - dist;
            double distSide = (halfSpan - absT) * dist;
            double signedDist = std::min(distOuter, distSide);
            double alpha = sstep(-1.1, 1.3, signedDist) * sstep(-0.08, 0.02, sideEdge - 0.05);
            if (alpha <= 1e-4) continue;

            double rn = clampd(dist / std::max(1.0, outerR), 0.0, 1.0);
            // 细密叉状放射叶脉：从叶柄辐射至波浪扇缘（银杏最具辨识度的微观细节）
            double veinWave1 = std::abs(std::sin(theta * 26.0 + 0.15 * std::sin(rn * 8.0)));
            double veinWave2 = std::abs(std::sin(theta * 52.0));
            double veinPrimary = std::pow(1.0 - veinWave1, 7.0);
            double veinFine = std::pow(1.0 - veinWave2, 6.0) * sstep(0.28, 0.72, rn) * 0.65;
            double veins = clampd(veinPrimary * 0.55 + veinFine * 0.45, 0.0, 1.0);

            double micro = fbm2(px * 0.05, py * 0.05, seed, 3);
            double fold = (theta > 0) ? 1.04 : 0.95; // 双翼微差制造轻盈折扇立体感
            double edgeGlow = lerpd(0.84, 1.14, std::pow(rn, 0.72));
            double rimGold = 0.06 * sstep(0.82, 0.99, rn);
            double shade = aoScale * fold * edgeGlow * (0.92 + 0.16 * micro);

            double r = rCol * shade + rimGold * 0.5;
            double g = gCol * shade + rimGold * 0.3;
            double b = bCol * shade;

            // 叶基微带柔和琥珀青金，脉纹略亮明黄
            double baseTint = 1.0 - sstep(0.05, 0.30, rn);
            r = lerpd(r, rCol * 0.78 * aoScale, baseTint * 0.42);
            g = lerpd(g, gCol * 0.84 * aoScale, baseTint * 0.35);
            b = lerpd(b, (bCol + 0.08) * aoScale, baseTint * 0.25);

            r = lerpd(r, clampd(rCol * 1.18 + 0.04, 0, 1), veins * 0.38);
            g = lerpd(g, clampd(gCol * 1.16 + 0.04, 0, 1), veins * 0.38);
            b = lerpd(b, clampd(bCol * 1.10 + 0.02, 0, 1), veins * 0.28);

            cv.blend(px, py, clampd(r, 0, 1), clampd(g, 0, 1), clampd(b, 0, 1), alpha);
        }
    }
}

// 绘制一片修长优雅的 5~7 裂掌状鸡爪槭赤红枫叶（Acer palmatum）
void drawMapleLeaf(Canvas& cv, double bx, double by, double angle, double radiusPx, int numLobes,
                   double rCol, double gCol, double bCol, double aoScale, uint32_t seed) {
    // 纤细绯红叶柄
    double px0 = bx - std::cos(angle) * radiusPx * 0.42;
    double py0 = by - std::sin(angle) * radiusPx * 0.42;
    drawTwig(cv, px0, py0, (px0 + bx) * 0.5, (py0 + by) * 0.5, bx, by, 3.2, 2.2,
             clampd(rCol * 0.62 * aoScale, 0, 1),
             clampd(gCol * 0.42 * aoScale, 0, 1),
             clampd(bCol * 0.42 * aoScale, 0, 1), seed + 17);

    // 鸡爪槭裂片标准放射角度与长度比例
    struct Lobe { double ang; double lenMul; double widMul; };
    std::vector<Lobe> lobes;
    if (numLobes >= 7) {
        lobes = {
            { 0.00, 1.00, 0.25},
            { 0.60, 0.88, 0.23}, {-0.60, 0.88, 0.23},
            { 1.24, 0.68, 0.20}, {-1.24, 0.68, 0.20},
            { 1.98, 0.36, 0.14}, {-1.98, 0.36, 0.14},
        };
    } else {
        lobes = {
            { 0.00, 1.00, 0.27},
            { 0.72, 0.84, 0.24}, {-0.72, 0.84, 0.24},
            { 1.50, 0.52, 0.18}, {-1.50, 0.52, 0.18},
        };
    }

    const double ca = std::cos(angle), sa = std::sin(angle);
    const double pad = radiusPx * 1.15 + 8.0;
    int x0 = std::max(0, int(bx - pad)), x1 = std::min(cv.w - 1, int(bx + pad));
    int y0 = std::max(0, int(by - pad)), y1 = std::min(cv.h - 1, int(by + pad));

    for (int py = y0; py <= y1; ++py) {
        for (int px = x0; px <= x1; ++px) {
            double rx = px - bx, ry = py - by;
            double lx = rx * ca + ry * sa;
            double ly = -rx * sa + ry * ca;
            double dist = std::hypot(lx, ly);
            if (dist > radiusPx * 1.10) continue;

            // 计算到所有掌状裂片中“最靠外”的有符号距离（保留深凹裂口与锐利长尖）
            double bestEdge = -1e9;
            double bestVein = 0.0;
            double bestT = 0.0;
            double bestSideSign = 1.0;

            // 掌心小圆盘连接所有裂片基部
            bestEdge = std::max(bestEdge, radiusPx * 0.15 - dist);

            for (size_t li = 0; li < lobes.size(); ++li) {
                const auto& lb = lobes[li];
                double lc = std::cos(lb.ang), ls = std::sin(lb.ang);
                double u = lx * lc + ly * ls;
                double v = -lx * ls + ly * lc;
                double L = radiusPx * lb.lenMul;
                if (u < -L * 0.05 || u > L * 1.02) continue;
                double t = clampd(u / L, 0.0, 1.0);
                // 披针形修长裂片：中下部略鼓、末端优雅收为针尖 + 细腻锯齿
                double wProf = std::sin(std::pow(t, 0.62) * kPi) * (1.16 - 0.58 * t) * (radiusPx * lb.widMul);
                double tooth = 0.095 * (0.5 + 0.5 * std::sin(t * 18.0 * kPi + double(li)));
                wProf *= (1.0 + tooth * sstep(0.18, 0.35, t) * (1.0 - sstep(0.80, 0.96, t)));
                double e = wProf - std::abs(v);
                if (e > bestEdge) {
                    bestEdge = e;
                    bestT = t;
                    bestSideSign = (v >= 0) ? 1.0 : -1.0;
                    double mid = std::exp(-std::pow(std::abs(v) / std::max(1.0, radiusPx * 0.015 * (1.0 - 0.45 * t)), 2.0));
                    double sCoord = t * 6.0 - (std::abs(v) / std::max(1.0, wProf)) * 1.8;
                    double sFrac = sCoord - std::floor(sCoord);
                    double sideV = std::exp(-std::pow(std::min(sFrac, 1.0 - sFrac) / 0.09, 2.0)) * 0.42 * (1.0 - t * 0.5);
                    bestVein = std::max(mid * 0.85, sideV);
                }
            }

            double alpha = sstep(-1.1, 1.25, bestEdge);
            if (alpha <= 1e-4) continue;

            double micro = fbm2(px * 0.06, py * 0.06, seed, 3);
            double fold = (bestSideSign > 0) ? 1.04 : 0.93;
            // 叶尖偏绯红燃橙、掌心偏暖琥珀红（经典鸡爪槭由内向外晕染）
            double grad = lerpd(0.86, 1.15, bestT);
            double shade = aoScale * fold * grad * (0.90 + 0.20 * micro);
            double r = rCol * shade;
            double g = gCol * shade * lerpd(1.18, 0.92, bestT);
            double b = bCol * shade * lerpd(0.95, 1.05, bestT);

            // 明亮的掌状放射脉纹（琥珀金红）
            r = lerpd(r, clampd(rCol * 1.28 + 0.08, 0, 1), bestVein * 0.55);
            g = lerpd(g, clampd(gCol * 1.38 + 0.08, 0, 1), bestVein * 0.48);
            b = lerpd(b, clampd(bCol * 1.20 + 0.04, 0, 1), bestVein * 0.35);

            cv.blend(px, py, clampd(r, 0, 1), clampd(g, 0, 1), clampd(b, 0, 1), alpha);
        }
    }
}

// 绘制一片硕大饱满的心形/三裂大片爬山虎叶（Parthenocissus tricuspidata / Boston Creeper）
// 特征：宽厚心形基缺、饱满主裂+两翼侧肩、立体鼓胀叶肉与微蜡质高光弧面，供攀援石桥/拱门/绝壁与生长魔法使用！
void drawIvyLeaf(Canvas& cv, double bx, double by, double angle, double sizePx,
                 double rCol, double gCol, double bCol, double aoScale, bool glossySheen, uint32_t seed) {
    // 粗实鲜活叶柄
    double px0 = bx - std::cos(angle) * sizePx * 0.28;
    double py0 = by - std::sin(angle) * sizePx * 0.28;
    drawTwig(cv, px0, py0, (px0 + bx) * 0.5, (py0 + by) * 0.5, bx, by, 5.2, 3.6,
             clampd(rCol * 0.58 * aoScale, 0, 1),
             clampd(gCol * 0.62 * aoScale, 0, 1),
             clampd(bCol * 0.50 * aoScale, 0, 1), seed + 23);

    const double ca = std::cos(angle), sa = std::sin(angle);
    const double pad = sizePx * 1.25 + 10.0;
    int x0 = std::max(0, int(bx + ca * sizePx * 0.35 - pad));
    int x1 = std::min(cv.w - 1, int(bx + ca * sizePx * 0.35 + pad));
    int y0 = std::max(0, int(by + sa * sizePx * 0.35 - pad));
    int y1 = std::min(cv.h - 1, int(by + sa * sizePx * 0.35 + pad));

    for (int py = y0; py <= y1; ++py) {
        for (int px = x0; px <= x1; ++px) {
            double rx = px - bx, ry = py - by;
            double lx = rx * ca + ry * sa;
            double ly = -rx * sa + ry * ca;
            double dist = std::hypot(lx, ly);
            if (dist > sizePx * 1.18) continue;

            double theta = std::atan2(ly, lx);
            double a = std::abs(theta); // 0 向前叶尖 -> pi 向后心形叶基

            // 饱满三裂心形轮廓：宽圆底耳 + 明显两侧肩裂 + 丰腴尖顶主裂 + 大齿缘
            double mainLobe = 0.98 * std::exp(-std::pow(a / 0.62, 2.2));
            double sideLobe = 0.72 * std::exp(-std::pow((a - 1.16) / 0.42, 2.0));
            double cordateBase = 0.34 * std::exp(-std::pow((a - 2.15) / 0.55, 2.0));
            double notchBack = 0.32 * std::exp(-std::pow((kPi - a) / 0.42, 2.0));
            double coarseTooth = 0.048 * std::sin(a * 11.0 + seed * 0.23) * (1.0 - sstep(2.1, 2.8, a));
            double outerR = sizePx * (0.28 + std::max({mainLobe, sideLobe, cordateBase}) * 0.72 - notchBack + coarseTooth);
            // 保持叶基圆润包裹不过分收缩
            outerR = std::max(sizePx * 0.14, outerR);

            double distEdge = outerR - dist;
            double alpha = sstep(-1.3, 1.5, distEdge);
            if (alpha <= 1e-4) continue;

            double rn = clampd(dist / std::max(1.0, outerR), 0.0, 1.0);

            // 立体鼓胀叶肉：沿 3 条粗壮掌状主脉（0, ±1.06 rad）与弧形侧脉建立清晰枕状凹凸
            double veinMain0 = std::exp(-std::pow(a * dist / std::max(1.8, sizePx * 0.022 * (1.0 - 0.35 * rn)), 2.0)) * sstep(kPi * 0.62, 0.20, a);
            double veinSideL = std::exp(-std::pow((theta - 1.04) * dist / std::max(1.6, sizePx * 0.017 * (1.0 - 0.3 * rn)), 2.0)) * sstep(0.05, 0.22, rn);
            double veinSideR = std::exp(-std::pow((theta + 1.04) * dist / std::max(1.6, sizePx * 0.017 * (1.0 - 0.3 * rn)), 2.0)) * sstep(0.05, 0.22, rn);
            double primaryVein = std::max({veinMain0, veinSideL * 0.85, veinSideR * 0.85});

            // 二级弧形羽状侧脉
            double latCoord = (rn * 4.8 - std::abs(std::sin(a * 1.4)) * 0.65);
            double latFrac = latCoord - std::floor(latCoord);
            double latDist = std::min(latFrac, 1.0 - latFrac);
            double sideVein = std::exp(-std::pow(latDist / 0.075, 2.0)) * sstep(0.14, 0.30, rn) * (1.0 - sstep(0.84, 0.99, rn)) * 0.58;
            double pillow = std::sin(latFrac * kPi) * 0.10; // 叶脉间鼓胀立体阴影

            double micro = fbm2(px * 0.042, py * 0.042, seed, 3);
            double fold = (theta > 0) ? 1.07 : 0.91;
            double grad = lerpd(0.82, 1.12, rn);
            double edgeDeep = lerpd(1.0, 0.86, std::pow(rn, 2.4));
            double shade = aoScale * fold * grad * edgeDeep * (0.88 + 0.18 * micro + pillow);

            double r = rCol * shade;
            double g = gCol * shade;
            double b = bCol * shade;

            // 鲜活浅翠/暖金主脉与清晰网脉
            double vMix = clampd(primaryVein * 0.82 + sideVein * 0.38, 0.0, 0.85);
            r = lerpd(r, clampd(rCol * 1.46 + 0.10, 0, 1), vMix);
            g = lerpd(g, clampd(gCol * 1.38 + 0.11, 0, 1), vMix);
            b = lerpd(b, clampd(bCol * 1.18 + 0.04, 0, 1), vMix);

            // 微蜡质叶面高光带（让爬山虎大片叶片在阳光和逆光下极具鲜活饱满质感！）
            if (glossySheen) {
                double sx = (lx / sizePx - 0.34);
                double sy = (ly / sizePx + 0.16);
                double spec = std::exp(-(sx * sx * 8.0 + sy * sy * 16.0)) * (0.55 + 0.45 * pillow * 6.0);
                r += spec * 0.18;
                g += spec * 0.21;
                b += spec * 0.16;
            }
            cv.blend(px, py, clampd(r, 0, 1), clampd(g, 0, 1), clampd(b, 0, 1), alpha);
        }
    }
}

// 生成 (0,0) 阔叶绿叶单簇
Canvas makeBroadleafCluster() {
    Canvas cv(kCellSize, kCellSize);
    Rng rng(10007);
    drawTwig(cv, 512, 910, 495, 650, 518, 290, 14.0, 6.0, 0.34, 0.28, 0.19, 11);
    drawTwig(cv, 502, 710, 390, 610, 265, 515, 9.0, 4.5, 0.35, 0.30, 0.20, 22);
    drawTwig(cv, 504, 665, 625, 565, 760, 485, 9.0, 4.5, 0.35, 0.30, 0.20, 33);
    drawTwig(cv, 508, 490, 420, 395, 340, 310, 7.0, 3.8, 0.36, 0.32, 0.21, 44);
    drawTwig(cv, 512, 465, 610, 370, 690, 295, 7.0, 3.8, 0.36, 0.32, 0.21, 55);

    struct LeafSpec { double bx, by, ang, L, W, bend, ao; int layer; };
    std::vector<LeafSpec> leaves = {
        {505, 795, -2.55, 225, 118, 0.18, 0.72, 0}, {516, 790, -0.58, 232, 122, -0.16, 0.74, 0},
        {410, 625,  2.75, 200, 108, 0.15, 0.72, 0}, {615, 600,  0.38, 205, 108, -0.14, 0.75, 0},
        {345, 555, -2.75, 212, 112, 0.20, 0.78, 0}, {685, 535, -0.40, 215, 112, -0.18, 0.79, 0},
        {450, 445, -2.35, 205, 108, 0.12, 0.80, 0}, {580, 435, -0.78, 210, 110, -0.14, 0.81, 0},
        {370, 365, -2.65, 185,  98, 0.18, 0.83, 0}, {650, 345, -0.50, 188,  98, -0.16, 0.84, 0},
        {488, 725, -2.18, 218, 116, 0.14, 0.90, 1}, {528, 710, -0.95, 220, 115, -0.15, 0.91, 1},
        {295, 520, -2.28, 192, 102, 0.12, 0.92, 1}, {735, 495, -0.82, 196, 105, -0.12, 0.93, 1},
        {496, 560, -2.65, 195, 104, 0.18, 0.92, 1}, {526, 550, -0.48, 198, 104, -0.16, 0.94, 1},
        {380, 490, -1.85, 190,  96, -0.10, 0.95, 1}, {640, 470, -1.25, 194,  98,  0.10, 0.96, 1},
        {435, 340, -1.95, 182,  96, 0.12, 0.98, 1}, {585, 325, -1.15, 184,  96, -0.12, 0.99, 1},
        {514, 620, -1.62, 178,  96, 0.10, 1.05, 2}, {492, 475, -1.48, 175,  92, -0.12, 1.08, 2},
        {516, 305, -1.58, 196, 100, 0.06, 1.12, 2}, {475, 395, -2.42, 165,  88,  0.14, 1.04, 2},
        {555, 385, -0.72, 168,  88, -0.14, 1.06, 2}, {418, 690,  2.30, 152,  82,  0.10, 0.88, 1},
    };
    std::stable_sort(leaves.begin(), leaves.end(), [](const LeafSpec& a, const LeafSpec& b) { return a.layer < b.layer; });
    for (size_t i = 0; i < leaves.size(); ++i) {
        const auto& l = leaves[i];
        double tr = rng.range(0.45, 0.56), tg = rng.range(0.63, 0.76), tb = rng.range(0.30, 0.39);
        drawBroadLeaf(cv, l.bx, l.by, l.ang + rng.range(-0.08, 0.08), l.L, l.W, l.bend, tr, tg, tb, l.ao, uint32_t(200 + i * 37));
    }
    Canvas out = cv.fitSafeMargin(42, 1.0);
    out.dilateRGB();
    std::printf("[Atlas] (0,0) Broadleaf coverage = %.1f%%\n", out.coverage() * 100.0);
    return out;
}

// 生成 (1,0) 五瓣樱花单簇（30 朵心缺樱花 + 8 枚花蕾 + 4 片初春嫩绿芽叶，全员严格居内框绝不裁切！）
Canvas makeSakuraCluster() {
    Canvas cv(kCellSize, kCellSize);
    Rng rng(20011);
    drawTwig(cv, 505, 890, 488, 640, 518, 255, 12.0, 4.5, 0.36, 0.24, 0.26, 101);
    drawTwig(cv, 495, 725, 370, 610, 240, 515, 8.5, 3.8, 0.37, 0.25, 0.27, 102);
    drawTwig(cv, 505, 680, 648, 570, 785, 485, 8.5, 3.8, 0.37, 0.25, 0.27, 103);
    drawTwig(cv, 505, 510, 400, 390, 325, 290, 6.8, 3.2, 0.38, 0.26, 0.28, 104);
    drawTwig(cv, 512, 495, 630, 380, 710, 285, 6.8, 3.2, 0.38, 0.26, 0.28, 105);

    // 几片若隐若现的嫩青樱叶衬托粉白花朵的清透生机
    drawBroadLeaf(cv, 445, 742,  2.55, 104, 52,  0.14, 0.56, 0.72, 0.42, 0.88, 701);
    drawBroadLeaf(cv, 588, 720,  0.48, 102, 50, -0.14, 0.58, 0.74, 0.44, 0.90, 702);
    drawBroadLeaf(cv, 330, 375, -2.50,  86, 44,  0.12, 0.60, 0.76, 0.46, 0.94, 703);
    drawBroadLeaf(cv, 705, 360, -0.60,  88, 44, -0.12, 0.60, 0.75, 0.45, 0.95, 704);

    struct Flower { double x, y, r, asp, ao; int layer; };
    std::vector<Flower> flw = {
        {325, 625, 82, 0.88, 0.84, 0}, {705, 600, 84, 0.90, 0.85, 0}, {455, 760, 78, 0.86, 0.82, 0},
        {590, 740, 76, 0.85, 0.84, 0}, {245, 495, 78, 0.82, 0.86, 0}, {778, 472, 80, 0.84, 0.87, 0},
        {362, 345, 82, 0.88, 0.86, 0}, {666, 335, 82, 0.90, 0.88, 0}, {520, 240, 80, 0.88, 0.90, 0},
        {415, 610, 90, 0.95, 0.93, 1}, {615, 595, 90, 0.94, 0.94, 1}, {525, 672, 88, 0.92, 0.91, 1},
        {318, 438, 86, 0.90, 0.95, 1}, {712, 424, 86, 0.90, 0.96, 1}, {440, 460, 92, 0.96, 0.95, 1},
        {595, 445, 90, 0.94, 0.97, 1}, {395, 278, 76, 0.88, 0.96, 1}, {632, 270, 76, 0.88, 0.97, 1},
        {248, 622, 70, 0.82, 0.88, 1}, {784, 588, 70, 0.82, 0.89, 1}, {522, 792, 68, 0.86, 0.87, 1},
        {510, 525, 96, 0.98, 1.00, 2}, {515, 365, 94, 0.96, 1.01, 2}, {455, 315, 74, 0.92, 0.99, 2},
        {580, 320, 74, 0.92, 1.00, 2}, {355, 525, 72, 0.88, 0.98, 2}, {665, 515, 72, 0.88, 0.99, 2},
        {470, 590, 68, 0.92, 0.98, 2}, {565, 595, 66, 0.90, 0.98, 2}, {514, 432, 76, 0.96, 1.02, 2},
    };
    drawBud(cv, 226, 518,  2.70, 21, 0.92, 501); drawBud(cv, 798, 474, -0.35, 21, 0.94, 502);
    drawBud(cv, 315, 275, -2.35, 19, 0.96, 503); drawBud(cv, 720, 268, -0.80, 19, 0.96, 504);
    drawBud(cv, 520, 178, -1.55, 20, 0.98, 505); drawBud(cv, 422, 804,  2.10, 18, 0.86, 506);
    drawBud(cv, 622, 795,  0.80, 18, 0.88, 507); drawBud(cv, 265, 378, -2.60, 18, 0.93, 508);

    for (size_t i = 0; i < flw.size(); ++i) {
        const auto& f = flw[i];
        drawSakuraBlossom(cv, f.x + rng.range(-7, 7), f.y + rng.range(-7, 7),
                          f.r, rng.range(0, 2.0 * kPi), f.asp, rng.range(-0.35, 0.35),
                          f.ao, uint32_t(800 + i * 41));
    }
    Canvas out = cv.fitSafeMargin(42, 1.0);
    out.dilateRGB();
    std::printf("[Atlas] (1,0) Sakura coverage = %.1f%%\n", out.coverage() * 100.0);
    return out;
}

// 生成 (2,0) 高山冷杉针叶单簇
Canvas makeConiferCluster() {
    Canvas cv(kCellSize, kCellSize);
    Rng rng(30013);
    struct Branch { double x0, y0, x1, y1, x2, y2, r0, r2, ao; int needles; double nLen; };
    std::vector<Branch> branches = {
        {512, 910, 504, 560, 514, 165, 13.0, 5.0, 0.96, 76, 132},
        {508, 795, 388, 730, 205, 645,  9.0, 4.0, 0.84, 56, 128},
        {510, 765, 636, 705, 820, 615,  9.0, 4.0, 0.86, 56, 128},
        {508, 632, 368, 552, 195, 455,  8.2, 3.6, 0.92, 54, 120},
        {510, 602, 656, 528, 835, 430,  8.2, 3.6, 0.94, 54, 120},
        {509, 455, 392, 372, 265, 280,  7.0, 3.0, 1.00, 46, 108},
        {512, 430, 628, 348, 758, 260,  7.0, 3.0, 1.02, 46, 108},
    };
    for (size_t b = 0; b < branches.size(); ++b) {
        const auto& br = branches[b];
        for (int i = 0; i < br.needles; ++i) {
            double t = (double(i) + 0.5) / br.needles;
            double it = 1.0 - t;
            double px = it * it * br.x0 + 2 * it * t * br.x1 + t * t * br.x2;
            double py = it * it * br.y0 + 2 * it * t * br.y1 + t * t * br.y2;
            double tx = 2 * it * (br.x1 - br.x0) + 2 * t * (br.x2 - br.x1);
            double ty = 2 * it * (br.y1 - br.y0) + 2 * t * (br.y2 - br.y1);
            double tang = std::atan2(ty, tx);
            double side = (i % 2 == 0) ? 1.0 : -1.0;
            double spread = side * rng.range(0.56, 1.12);
            double nLen = br.nLen * lerpd(1.08, 0.62, t * t) * rng.range(0.84, 1.14);
            double nW = rng.range(5.6, 8.0);
            double ao = br.ao * lerpd(0.80, 1.10, t) * rng.range(0.90, 1.08);
            drawNeedle(cv, px, py, tang + spread, nLen, nW, side * rng.range(-0.10, 0.14), ao, rng.range(0.0, 1.0));
        }
        drawTwig(cv, br.x0, br.y0, br.x1, br.y1, br.x2, br.y2, br.r0, br.r2, 0.30, 0.24, 0.18, uint32_t(2200 + b));
        double tx = 2 * (br.x2 - br.x1), ty = 2 * (br.y2 - br.y1);
        double tang = std::atan2(ty, tx);
        for (int k = -4; k <= 4; ++k) {
            double ang = tang + k * 0.24 + rng.range(-0.04, 0.04);
            drawNeedle(cv, br.x2, br.y2, ang, br.nLen * 0.72 * (1.0 - std::abs(k) * 0.08),
                       6.2, k * 0.02, br.ao * 1.10, rng.range(0.1, 0.8));
        }
    }
    Canvas out = cv.fitSafeMargin(42, 1.0);
    out.dilateRGB();
    std::printf("[Atlas] (2,0) Conifer coverage = %.1f%%\n", out.coverage() * 100.0);
    return out;
}

// 生成 (3,0) 100% 数学周期无缝高清纵裂老树皮（彻底消除 R5 来自 T_Grove 的拉伸接缝！）
Canvas makeSeamlessBark() {
    Canvas cv(kCellSize, kCellSize);
    for (int y = 0; y < kCellSize; ++y) {
        double v = double(y) / kCellSize;
        for (int x = 0; x < kCellSize; ++x) {
            double u = double(x) / kCellSize;

            // 周期域扭曲：形成真实老树皮交错蜿蜒的纵裂纹理，同时严格满足 u=0===u1, v=0===v1
            double warpX = (pfbm2(u, v, 6, 3, 911, 3) - 0.5) * 0.11;
            double warpY = (pfbm2(u + 0.31, v + 0.17, 5, 4, 929, 3) - 0.5) * 0.06;
            double wu = u + warpX;
            double wv = v + warpY;

            // 主纵脊与深槽（提高对比与锐利折角，避免程序噪声显得偏糊）
            double f1 = pfbm2(wu, wv, 18, 4, 1009, 5);
            double ridge1 = 1.0 - std::abs(f1 * 2.0 - 1.0);
            ridge1 = std::pow(clampd(ridge1, 0.0, 1.0), 1.90);

            // 次级纵裂锋利棱线（鳞片状树皮块裂）
            double f2 = pfbm2(wu + 0.43, wv + 0.29, 28, 6, 1213, 4);
            double plate = sstep(0.10, 0.44, std::abs(f2 * 2.0 - 1.0));
            double f3 = pfbm2(wu + 0.17, wv + 0.53, 40, 12, 1303, 3);
            double chip = sstep(0.22, 0.68, std::abs(f3 * 2.0 - 1.0));

            // 横向断纹与皮孔细节（老樱/冷杉/古橡特征）
            double lenticel = pnoise2(wu * 12.0, wv * 52.0, 12, 52, 1451);
            double lentMask = sstep(0.82, 0.94, lenticel) * ridge1;

            // 高频纵丝木纹纤维（近景 1m 依然锐利耐看！）
            double fiber = pfbm2(u + warpX * 0.25, v, 96, 12, 1607, 3);
            double crisp = pfbm2(u, v, 192, 48, 1801, 2);

            double height = clampd(
                ridge1 * 0.56 + plate * 0.24 + chip * 0.14 + (fiber - 0.5) * 0.26 + (crisp - 0.5) * 0.16,
                0.0, 1.0
            );
            // 拉大棱脊与裂缝反差并叠加坡度微浮雕感
            double ridgeSharp = sstep(0.18, 0.86, height);
            double crack = 1.0 - sstep(0.14, 0.40, height);

            // 深裂槽偏暗冷褐，高脊偏温厚灰褐，层次锐利立体
            double r = lerpd(0.10, 0.52, ridgeSharp);
            double g = lerpd(0.08, 0.43, ridgeSharp);
            double b = lerpd(0.06, 0.35, ridgeSharp);

            // 裂缝深处叠加少量暗琥珀内皮色
            r = lerpd(r, 0.19, crack * 0.42);
            g = lerpd(g, 0.10, crack * 0.42);
            b = lerpd(b, 0.06, crack * 0.42);

            // 细腻灰绿地衣斑点（极克制，增进古木岁月感）
            double lichenNoise = pfbm2(u + 0.19, v + 0.61, 12, 12, 2027, 4);
            double lichen = sstep(0.74, 0.86, lichenNoise) * (1.0 - crack);
            r = lerpd(r, 0.36, lichen * 0.40);
            g = lerpd(g, 0.44, lichen * 0.45);
            b = lerpd(b, 0.32, lichen * 0.32);

            // 皮孔微亮横纹
            r += lentMask * 0.10;
            g += lentMask * 0.09;
            b += lentMask * 0.06;

            cv.at(x, y) = {clampd(r, 0.03, 0.90), clampd(g, 0.02, 0.86), clampd(b, 0.02, 0.82), 1.0};
        }
    }
    std::printf("[Atlas] (3,0) Seamless Old Bark generated (100%% torus periodic, 0 seams)\n");
    return cv;
}

// 生成 (0,1) 扇形银杏纯金叶簇（28 片双裂扇叶 + 叉状放射叶脉 + 柔金渐变）
Canvas makeGinkgoCluster() {
    Canvas cv(kCellSize, kCellSize);
    Rng rng(40031);
    drawTwig(cv, 512, 910, 498, 660, 516, 265, 13.0, 5.5, 0.44, 0.36, 0.24, 301);
    drawTwig(cv, 504, 725, 382, 625, 250, 540,  8.5, 4.0, 0.46, 0.38, 0.25, 302);
    drawTwig(cv, 508, 680, 642, 580, 775, 495,  8.5, 4.0, 0.46, 0.38, 0.25, 303);
    drawTwig(cv, 506, 510, 405, 415, 315, 325,  6.8, 3.4, 0.48, 0.39, 0.26, 304);
    drawTwig(cv, 512, 480, 620, 385, 705, 305,  6.8, 3.4, 0.48, 0.39, 0.26, 305);

    struct Fan { double bx, by, ang, r, span, cleft, ao; int layer; };
    std::vector<Fan> fans = {
        // 下层暖蜜琥珀
        {485, 780, -2.50, 148, 1.06, 0.28, 0.78, 0}, {535, 775, -0.62, 152, 1.08, 0.30, 0.80, 0},
        {370, 650,  2.70, 142, 1.04, 0.26, 0.79, 0}, {655, 625,  0.42, 146, 1.06, 0.31, 0.81, 0},
        {295, 560, -2.62, 144, 1.08, 0.28, 0.82, 0}, {730, 535, -0.46, 146, 1.08, 0.29, 0.83, 0},
        {395, 445, -2.30, 140, 1.06, 0.27, 0.84, 0}, {635, 430, -0.82, 142, 1.06, 0.30, 0.85, 0},
        {350, 345, -2.55, 132, 1.04, 0.26, 0.86, 0}, {675, 330, -0.58, 134, 1.04, 0.28, 0.87, 0},
        // 中层明朗鎏金
        {470, 710, -2.10, 146, 1.12, 0.32, 0.92, 1}, {550, 695, -1.02, 148, 1.10, 0.30, 0.93, 1},
        {265, 495, -2.18, 138, 1.08, 0.28, 0.93, 1}, {755, 470, -0.92, 140, 1.08, 0.29, 0.94, 1},
        {495, 575, -2.58, 142, 1.08, 0.27, 0.94, 1}, {530, 565, -0.54, 144, 1.08, 0.30, 0.95, 1},
        {390, 515, -1.80, 138, 1.10, 0.28, 0.96, 1}, {635, 495, -1.32, 140, 1.10, 0.29, 0.97, 1},
        {430, 355, -1.96, 136, 1.08, 0.28, 0.99, 1}, {595, 345, -1.16, 136, 1.08, 0.30, 1.00, 1},
        {445, 730,  2.35, 128, 1.04, 0.26, 0.89, 1}, {585, 715,  0.76, 128, 1.04, 0.28, 0.90, 1},
        // 顶层灿烂纯金迎光扇叶
        {512, 625, -1.62, 138, 1.14, 0.34, 1.04, 2}, {496, 475, -1.48, 136, 1.12, 0.30, 1.06, 2},
        {516, 302, -1.56, 148, 1.16, 0.34, 1.10, 2}, {468, 405, -2.28, 126, 1.08, 0.28, 1.04, 2},
        {562, 398, -0.84, 128, 1.08, 0.30, 1.05, 2}, {518, 222, -1.58, 118, 1.08, 0.32, 1.08, 2},
    };
    for (size_t i = 0; i < fans.size(); ++i) {
        const auto& f = fans[i];
        double rCol = rng.range(0.95, 1.00);
        double gCol = rng.range(0.71, 0.86);
        double bCol = rng.range(0.08, 0.19);
        drawGinkgoLeaf(cv, f.bx, f.by, f.ang + rng.range(-0.10, 0.10), f.r, f.span, f.cleft, rCol, gCol, bCol, f.ao, uint32_t(4000 + i * 29));
    }
    Canvas out = cv.fitSafeMargin(42, 1.0);
    out.dilateRGB();
    std::printf("[Atlas] (0,1) Ginkgo coverage = %.1f%%\n", out.coverage() * 100.0);
    return out;
}

// 生成 (1,1) 掌状鸡爪槭赤红枫叶簇（绯红/朱红/橙红/琥珀自然交织！）
Canvas makeMapleCluster() {
    Canvas cv(kCellSize, kCellSize);
    Rng rng(50051);
    drawTwig(cv, 512, 910, 492, 650, 518, 270, 12.0, 4.5, 0.34, 0.21, 0.18, 401);
    drawTwig(cv, 502, 725, 375, 620, 235, 535,  8.0, 3.6, 0.36, 0.22, 0.19, 402);
    drawTwig(cv, 508, 680, 645, 575, 780, 490,  8.0, 3.6, 0.36, 0.22, 0.19, 403);
    drawTwig(cv, 506, 510, 398, 408, 305, 315,  6.4, 3.0, 0.38, 0.23, 0.20, 404);
    drawTwig(cv, 512, 480, 624, 382, 712, 298,  6.4, 3.0, 0.38, 0.23, 0.20, 405);

    struct MLeaf { double bx, by, ang, r, ao; int lobes, tone, layer; };
    // tone: 0=深酒绯红 1=正绯赤红 2=朱红燃橙 3=琥珀金橙
    std::vector<MLeaf> leaves = {
        {485, 785, -2.55, 146, 0.80, 7, 0, 0}, {538, 778, -0.58, 148, 0.82, 7, 0, 0},
        {362, 645,  2.72, 138, 0.80, 7, 0, 0}, {660, 622,  0.40, 140, 0.82, 7, 1, 0},
        {278, 558, -2.65, 140, 0.84, 7, 1, 0}, {742, 532, -0.45, 142, 0.85, 7, 1, 0},
        {392, 438, -2.32, 138, 0.86, 7, 0, 0}, {638, 422, -0.80, 140, 0.87, 7, 1, 0},
        {338, 338, -2.55, 128, 0.88, 5, 1, 0}, {684, 322, -0.56, 130, 0.89, 5, 2, 0},

        {470, 705, -2.12, 144, 0.92, 7, 1, 1}, {552, 692, -1.00, 146, 0.93, 7, 1, 1},
        {255, 488, -2.16, 134, 0.94, 7, 2, 1}, {762, 462, -0.94, 136, 0.95, 7, 2, 1},
        {496, 570, -2.56, 138, 0.94, 7, 1, 1}, {532, 558, -0.52, 140, 0.95, 7, 2, 1},
        {388, 512, -1.78, 134, 0.97, 7, 2, 1}, {638, 492, -1.34, 136, 0.98, 7, 2, 1},
        {428, 352, -1.96, 134, 1.00, 7, 2, 1}, {598, 342, -1.16, 134, 1.01, 7, 3, 1},
        {448, 738,  2.35, 120, 0.90, 5, 0, 1}, {582, 722,  0.78, 122, 0.91, 5, 1, 1},

        {514, 620, -1.62, 136, 1.03, 7, 2, 2}, {496, 472, -1.48, 134, 1.06, 7, 3, 2},
        {516, 292, -1.56, 142, 1.09, 7, 3, 2}, {462, 405, -2.30, 122, 1.04, 5, 2, 2},
        {566, 398, -0.82, 124, 1.05, 5, 3, 2}, {518, 222, -1.58, 114, 1.08, 5, 3, 2},
    };
    const double palette[4][3] = {
        {0.68, 0.10, 0.09}, // 深酒绯红
        {0.88, 0.17, 0.09}, // 正绯赤红
        {0.96, 0.34, 0.09}, // 朱红燃橙
        {0.98, 0.56, 0.13}, // 琥珀金橙
    };
    for (size_t i = 0; i < leaves.size(); ++i) {
        const auto& l = leaves[i];
        const auto& c = palette[l.tone];
        double r = clampd(c[0] + rng.range(-0.04, 0.04), 0, 1);
        double g = clampd(c[1] + rng.range(-0.03, 0.04), 0, 1);
        double b = clampd(c[2] + rng.range(-0.02, 0.03), 0, 1);
        drawMapleLeaf(cv, l.bx, l.by, l.ang + rng.range(-0.10, 0.10), l.r, l.lobes, r, g, b, l.ao, uint32_t(5000 + i * 31));
    }
    Canvas out = cv.fitSafeMargin(42, 1.0);
    out.dilateRGB();
    std::printf("[Atlas] (1,1) Maple coverage = %.1f%%\n", out.coverage() * 100.0);
    return out;
}

// 生成 (2,1) 大片翠绿爬山虎/常春藤叶簇（或 (3,1) 秋色绯红/琥珀爬山虎叶簇）
Canvas makeIvyCluster(bool autumn) {
    Canvas cv(kCellSize, kCellSize);
    Rng rng(autumn ? 70079 : 60061);

    // 粗实蜿蜒的木质攀援藤茎 + 气生吸盘小须
    double sr = autumn ? 0.36 : 0.32, sg = autumn ? 0.24 : 0.28, sb = autumn ? 0.18 : 0.19;
    drawTwig(cv, 505, 920, 472, 650, 520, 260, 16.0, 7.0, sr, sg, sb, autumn ? 611 : 511);
    drawTwig(cv, 492, 740, 355, 625, 225, 520, 10.5, 5.0, sr, sg, sb, autumn ? 612 : 512);
    drawTwig(cv, 496, 690, 650, 590, 795, 495, 10.5, 5.0, sr, sg, sb, autumn ? 613 : 513);
    drawTwig(cv, 498, 495, 385, 395, 290, 315,  8.2, 4.0, sr, sg, sb, autumn ? 614 : 514);
    drawTwig(cv, 506, 465, 625, 370, 730, 295,  8.2, 4.0, sr, sg, sb, autumn ? 615 : 515);

    // 硕大饱满叶片布局：数量精炼、单叶面积宏大，远近都清晰辨认出“大片爬山虎叶”！
    struct IvySpec { double bx, by, ang, size, ao; int tone, layer; };
    std::vector<IvySpec> leaves = autumn ? std::vector<IvySpec>{
        // 秋色爬山虎（不同排布防止与绿藤对称重复）
        {470, 790, -2.55, 178, 0.78, 0, 0}, {540, 775, -0.60, 182, 0.80, 0, 0},
        {325, 620,  2.78, 172, 0.82, 1, 0}, {695, 590,  0.34, 174, 0.83, 1, 0},
        {320, 370, -2.42, 158, 0.86, 2, 0}, {702, 360, -0.72, 160, 0.87, 4, 0},
        {430, 690, -2.18, 176, 0.92, 1, 1}, {585, 665, -0.92, 180, 0.94, 2, 1},
        {295, 490, -2.18, 164, 0.94, 2, 1}, {725, 470, -0.95, 166, 0.95, 1, 1},
        {488, 535, -1.68, 184, 1.00, 2, 2}, {525, 385, -1.42, 176, 1.04, 3, 2},
        {415, 305, -1.96, 142, 1.02, 3, 2}, {610, 298, -1.16, 146, 1.03, 4, 2},
        {516, 232, -1.56, 134, 1.07, 3, 2},
    } : std::vector<IvySpec>{
        // 翠绿爬山虎
        {475, 792, -2.60, 182, 0.78, 0, 0}, {538, 780, -0.56, 180, 0.80, 0, 0},
        {330, 635,  2.72, 174, 0.81, 0, 0}, {692, 608,  0.40, 176, 0.83, 1, 0},
        {318, 378, -2.46, 160, 0.85, 1, 0}, {704, 365, -0.68, 162, 0.86, 1, 0},
        {435, 695, -2.15, 180, 0.92, 1, 1}, {585, 672, -0.95, 178, 0.94, 2, 1},
        {292, 495, -2.20, 166, 0.94, 2, 1}, {728, 476, -0.90, 166, 0.95, 1, 1},
        {496, 540, -1.54, 186, 1.00, 2, 2}, {516, 388, -1.68, 178, 1.04, 3, 2},
        {412, 308, -1.94, 144, 1.03, 3, 2}, {612, 302, -1.18, 146, 1.05, 3, 2},
        {516, 234, -1.58, 136, 1.08, 3, 2},
    };

    const double greenPal[4][3] = {
        {0.19, 0.42, 0.16}, // 深润常春藤墨绿
        {0.25, 0.52, 0.19}, // 浓郁翡翠爬山虎绿
        {0.31, 0.60, 0.21}, // 明快鲜活翠绿
        {0.40, 0.68, 0.23}, // 迎光新发嫩翠绿
    };
    const double autPal[5][3] = {
        {0.56, 0.09, 0.10}, // 深酒紫红
        {0.82, 0.16, 0.09}, // 绯红赤叶
        {0.92, 0.36, 0.11}, // 铜橙燃红
        {0.96, 0.58, 0.14}, // 琥珀金黄
        {0.58, 0.48, 0.15}, // 经典黄绿转红过渡叶
    };

    for (size_t i = 0; i < leaves.size(); ++i) {
        const auto& l = leaves[i];
        const double* c = autumn ? autPal[l.tone % 5] : greenPal[l.tone % 4];
        double r = clampd(c[0] + rng.range(-0.03, 0.03), 0, 1);
        double g = clampd(c[1] + rng.range(-0.03, 0.03), 0, 1);
        double b = clampd(c[2] + rng.range(-0.02, 0.02), 0, 1);
        drawIvyLeaf(cv, l.bx, l.by, l.ang + rng.range(-0.09, 0.09), l.size, r, g, b, l.ao, true, uint32_t((autumn ? 7000 : 6000) + i * 37));
    }
    Canvas out = cv.fitSafeMargin(38, 1.0);
    out.dilateRGB();
    std::printf("[Atlas] (%d,1) %s coverage = %.1f%%\n", autumn ? 3 : 2, autumn ? "Autumn Ivy" : "Green Ivy", out.coverage() * 100.0);
    return out;
}

// =========================================================================
// 第二部分：黄金角 + Pipe Model + 年轮 ageYears 驱动的真 3D 树木生成器（7 树种 28 Part）
// =========================================================================

struct Vertex {
    float x, y, z;
    float nx, ny, nz;
    float u, v;
    uint32_t flags; // 严格契约：0 = 树皮，1 = 叶片
};
static_assert(sizeof(Vertex) == 36, "Vertex must be 36 bytes");

struct MeshData {
    std::vector<Vertex> verts;
    std::vector<uint32_t> faces;
    int cardCount = 0;
};

struct BranchNode {
    std::vector<Vec3> pts;
    std::vector<double> radii;
    int depth = 0;
    bool isTwigTip = false;
    bool isWhorl = false;
    std::vector<int> children;
};

enum Species {
    SP_Broadleaf = 0,
    SP_SakuraTree = 1,
    SP_GoldenTree = 2,
    SP_Conifer = 3,
    SP_Shrub = 4,
    SP_GinkgoTree = 5, // R6 新增：Part 20..23
    SP_MapleTree = 6,  // R6 新增：Part 24..27
};

struct TreeSpec {
    const char* name;
    Species species;
    int variant;
    uint64_t seed;
    double ageYears;
};

// 4×2 网格安全 UV 内框：padU=0.003 (~12px), padV=0.006 (~12px)，杜绝跨格双线性/mip 渗色（供 LOD1 簇卡使用）
struct UVRect { double u0, v0, u1, v1; };
inline UVRect cellRect(int qx, int qy) {
    const double padU = 0.003;
    const double padV = 0.006;
    return {
        qx * 0.25 + padU,
        qy * 0.50 + padV,
        (qx + 1) * 0.25 - padU,
        (qy + 1) * 0.50 - padV
    };
}

// 从现有 Editor/Landscape/T_RealCanopy.png 实测筛选的“100% 无树枝/无黑边/alpha>=252/mip6>=0.78”实心叶面子块表；
// 按明度由暗到亮排列，供 LOD0 独立 3D 叶片根据冠层内外受光深度与随机扰动采样，做到不改图集也能拥有真实叶脉与丰富叶色层次。
constexpr int kPatchCount = 14;
const UVRect kBroadleafPatches[kPatchCount] = {
    {0.17725, 0.29590, 0.19580, 0.33301}, {0.18018, 0.22754, 0.19873, 0.26465},
    {0.09277, 0.30273, 0.11816, 0.35352}, {0.09033, 0.23145, 0.11279, 0.27637},
    {0.12939, 0.29590, 0.15967, 0.35645}, {0.14990, 0.14355, 0.17822, 0.20020},
    {0.07959, 0.14355, 0.10596, 0.19629}, {0.14209, 0.08105, 0.16260, 0.12207},
    {0.14014, 0.23926, 0.16260, 0.28418}, {0.11670, 0.25488, 0.13525, 0.29199},
    {0.19482, 0.17871, 0.21924, 0.22754}, {0.08398, 0.08789, 0.10547, 0.13086},
    {0.11279, 0.15723, 0.13135, 0.19434}, {0.11670, 0.05566, 0.13721, 0.09668},
};
const UVRect kSakuraPatches[kPatchCount] = {
    {0.32373, 0.30371, 0.33643, 0.32910}, {0.38135, 0.34668, 0.39209, 0.36816},
    {0.32031, 0.18164, 0.33008, 0.20117}, {0.33057, 0.20801, 0.34131, 0.22949},
    {0.40723, 0.19727, 0.41699, 0.21680}, {0.36084, 0.12012, 0.37158, 0.14160},
    {0.40088, 0.11621, 0.41162, 0.13770}, {0.39014, 0.25879, 0.40088, 0.28027},
    {0.37598, 0.12695, 0.38574, 0.14648}, {0.34326, 0.25488, 0.35596, 0.28027},
    {0.35254, 0.16016, 0.36621, 0.18750}, {0.38086, 0.18555, 0.39062, 0.20508},
    {0.37646, 0.21387, 0.38916, 0.23926}, {0.36035, 0.20508, 0.37207, 0.22852},
};
const UVRect kConiferPatches[kPatchCount] = {
    {0.64404, 0.38184, 0.65088, 0.39551}, {0.65674, 0.37207, 0.66357, 0.38574},
    {0.59717, 0.30762, 0.60400, 0.32129}, {0.61328, 0.28320, 0.62109, 0.29883},
    {0.64697, 0.29004, 0.65381, 0.30371}, {0.64209, 0.34277, 0.65088, 0.36035},
    {0.61035, 0.18555, 0.61816, 0.20117}, {0.60596, 0.26855, 0.61279, 0.28223},
    {0.64648, 0.18750, 0.65430, 0.20312}, {0.70605, 0.30078, 0.71387, 0.31641},
    {0.53271, 0.32520, 0.54150, 0.34277}, {0.56885, 0.24121, 0.57568, 0.25488},
    {0.71338, 0.20410, 0.72021, 0.21777}, {0.55225, 0.11816, 0.55908, 0.13184},
};
const UVRect kGinkgoPatches[kPatchCount] = {
    {0.20020, 0.74023, 0.22168, 0.78320}, {0.14062, 0.86914, 0.16602, 0.91992},
    {0.08545, 0.81738, 0.10596, 0.85840}, {0.16650, 0.83105, 0.18896, 0.87598},
    {0.07910, 0.87891, 0.10059, 0.92188}, {0.13672, 0.77734, 0.16602, 0.83594},
    {0.05566, 0.67188, 0.08496, 0.73047}, {0.08301, 0.61328, 0.11816, 0.68359},
    {0.09229, 0.70020, 0.11475, 0.74512}, {0.16455, 0.60059, 0.19092, 0.65332},
    {0.20361, 0.68652, 0.22412, 0.72754}, {0.14014, 0.65918, 0.17627, 0.73145},
    {0.09375, 0.76172, 0.11719, 0.80859}, {0.12793, 0.57227, 0.15332, 0.62305},
};
const UVRect kMaplePatches[kPatchCount] = {
    {0.33984, 0.86914, 0.35938, 0.90820}, {0.41406, 0.79492, 0.43555, 0.83789},
    {0.30908, 0.62012, 0.32764, 0.65723}, {0.43896, 0.73926, 0.45557, 0.77246},
    {0.38818, 0.86230, 0.40869, 0.90332}, {0.34619, 0.81543, 0.36475, 0.85254},
    {0.44092, 0.68652, 0.46143, 0.72754}, {0.42041, 0.61621, 0.44092, 0.65723},
    {0.32568, 0.71387, 0.34619, 0.75488}, {0.33252, 0.64355, 0.36279, 0.70410},
    {0.28760, 0.70215, 0.30811, 0.74316}, {0.36084, 0.74316, 0.39502, 0.81152},
    {0.39893, 0.66309, 0.42725, 0.71973}, {0.36426, 0.55664, 0.38574, 0.59961},
};

inline const UVRect* speciesPatches(Species sp) {
    switch (sp) {
        case SP_SakuraTree: return kSakuraPatches;
        case SP_Conifer:    return kConiferPatches;
        case SP_GinkgoTree: return kGinkgoPatches;
        case SP_MapleTree:  return kMaplePatches;
        default:            return kBroadleafPatches;
    }
}

// 在实心子块内随机镜像/旋转 UV，使每片叶子的叶脉方向各不相同，彻底破除重复感
inline void mapLeafUV(const UVRect& p, double lu, double lv, bool flipU, bool flipV, bool swapUV,
                      float& outU, float& outV) {
    double a = clampd(lu, 0.0, 1.0);
    double b = clampd(lv, 0.0, 1.0);
    if (swapUV) std::swap(a, b);
    if (flipU) a = 1.0 - a;
    if (flipV) b = 1.0 - b;
    outU = float(lerpd(p.u0, p.u1, a));
    outV = float(lerpd(p.v0, p.v1, b));
}

void makeBasis(const Vec3& fwd, Vec3& right, Vec3& up) {
    Vec3 ref = (std::abs(fwd.z) < 0.92) ? Vec3{0, 0, 1} : Vec3{1, 0, 0};
    right = normalize(cross(fwd, ref));
    up = normalize(cross(right, fwd));
}

Vec3 rotateAround(const Vec3& v, const Vec3& axis, double ang) {
    Vec3 k = normalize(axis);
    double c = std::cos(ang), s = std::sin(ang);
    return v * c + cross(k, v) * s + k * (dot(k, v) * (1.0 - c));
}

struct SubCrown {
    Vec3 center;
    double rx, ry, rz;
    int cellX, cellY;
    int cardsLOD0, cardsLOD1;
    double cardSize;
    bool droopingStrand;
    bool flatLayerPad; // 鸡爪槭平展云片叶层标记
};

struct TreeSkeleton {
    std::vector<BranchNode> branches;
    std::vector<SubCrown> crowns;
    double baseRadiusRaw = 0.04;
};

TreeSkeleton buildSkeleton(const TreeSpec& spec) {
    TreeSkeleton sk;
    Rng rng(spec.seed);
    const double age01 = clampd((spec.ageYears - 5.0) / 100.0, 0.05, 1.0);
    const double woodScale = (spec.species == SP_Shrub)
        ? lerpd(0.85, 1.25, clampd((spec.ageYears - 4.0) / 18.0, 0.0, 1.0))
        : lerpd(0.92, 1.48, age01);
    const Vec3 sunBias = normalize({0.25, -0.35, 0.90});

    auto addBranch = [&](const std::vector<Vec3>& pts, int depth, bool tip, bool whorl = false) -> int {
        BranchNode b;
        b.pts = pts;
        b.radii.assign(pts.size(), 0.005);
        b.depth = depth;
        b.isTwigTip = tip;
        b.isWhorl = whorl;
        sk.branches.push_back(std::move(b));
        return int(sk.branches.size()) - 1;
    };

    auto growCurve = [&](Vec3 start, Vec3 dir, double totalLen, int segs, double curl,
                         double phototropism, double droop, double minZ = -10.0) -> std::vector<Vec3> {
        std::vector<Vec3> pts;
        pts.reserve(segs + 1);
        pts.push_back(start);
        Vec3 cur = start;
        Vec3 d = normalize(dir);
        for (int i = 1; i <= segs; ++i) {
            double t = double(i) / segs;
            Vec3 jitter{rng.range(-curl, curl), rng.range(-curl, curl), rng.range(-curl * 0.55, curl * 0.65)};
            Vec3 target = d + jitter + sunBias * (phototropism * t) + Vec3{0, 0, -droop * (1.0 - t * 1.15)};
            d = normalize(target);
            cur += d * (totalLen / segs);
            if (cur.z < minZ) cur.z = minZ;
            pts.push_back(cur);
        }
        return pts;
    };

    auto samplePolyline = [](const std::vector<Vec3>& pts, double t, Vec3& tangent) -> Vec3 {
        if (pts.size() < 2) { tangent = {0, 0, 1}; return pts.empty() ? Vec3{} : pts[0]; }
        double f = clampd(t, 0.0, 1.0) * double(pts.size() - 1);
        size_t i = std::min(pts.size() - 2, size_t(std::floor(f)));
        double u = f - double(i);
        tangent = normalize(pts[i + 1] - pts[i]);
        return pts[i] * (1.0 - u) + pts[i + 1] * u;
    };

    if (spec.species == SP_Broadleaf) {
        double trunkLen = lerpd(0.42, 0.50, age01);
        Vec3 trunkDir = normalize({rng.range(-0.08, 0.08), rng.range(-0.08, 0.08), 1.0});
        std::vector<Vec3> trunkPts;
        double sAmp = rng.range(0.032, 0.068) * lerpd(0.85, 1.30, age01);
        double sAng = rng.range(0, 2 * kPi);
        for (int i = 0; i <= 10; ++i) {
            double t = double(i) / 10.0;
            double sw = std::sin(t * kPi * 1.45) * sAmp;
            double sw2 = std::sin(t * kPi * 2.1 + 0.8) * sAmp * 0.35;
            trunkPts.push_back({
                trunkDir.x * trunkLen * t + std::cos(sAng) * sw - std::sin(sAng) * sw2,
                trunkDir.y * trunkLen * t + std::sin(sAng) * sw + std::cos(sAng) * sw2,
                -0.025 + (trunkLen + 0.025) * t
            });
        }
        int trunkIdx = addBranch(trunkPts, 0, false);

        int mainCount = (spec.variant == 0) ? 6 : 7;
        double phi0 = rng.range(0, 2 * kPi);
        Vec3 topTan; Vec3 topPos = samplePolyline(trunkPts, 1.0, topTan);
        auto leaderPts = growCurve(topPos, normalize({rng.range(-0.18, 0.18), rng.range(-0.18, 0.18), 1.0}),
                                   lerpd(0.28, 0.34, age01), 5, 0.20, 0.18, 0.0);
        int leaderIdx = addBranch(leaderPts, 1, false);
        sk.branches[trunkIdx].children.push_back(leaderIdx);
        sk.crowns.push_back({leaderPts.back(), 0.20, 0.20, 0.16, 0, 0, 46, 15, 0.155, false, false});

        for (int i = 0; i < mainCount; ++i) {
            double hT = lerpd(0.55, 0.96, double(i) / std::max(1, mainCount - 1));
            // 打散主枝方位角并交错长度，避免俯视形成整齐十字四臂
            double az = phi0 + i * kGoldenAngle + rng.range(-0.34, 0.34);
            double elev = lerpd(0.40, 0.84, double(i) / std::max(1, mainCount - 1)) + rng.range(-0.12, 0.12);
            Vec3 baseTan; Vec3 baseP = samplePolyline(trunkPts, hT, baseTan);
            Vec3 dir = normalize({std::cos(az) * std::cos(elev), std::sin(az) * std::cos(elev), std::sin(elev)});
            double bLen = lerpd(0.32, 0.44, 1.0 - 0.35 * double(i) / mainCount) * lerpd(0.95, 1.18, age01) * rng.range(0.84, 1.16);
            auto bPts = growCurve(baseP, dir, bLen, 6, 0.24, 0.14, 0.06);
            int bIdx = addBranch(bPts, 1, false);
            sk.branches[trunkIdx].children.push_back(bIdx);

            int subCount = (spec.variant == 0) ? 3 : 4;
            for (int j = 0; j < subCount; ++j) {
                double st = lerpd(0.34, 0.94, double(j) / std::max(1, subCount - 1));
                Vec3 sTan; Vec3 sP = samplePolyline(bPts, st, sTan);
                // 拉宽分叉角至 45°~75°（填补主枝间的 45° 对角楔形空隙！）
                double saz = az + ((j % 2 == 0) ? 1.0 : -1.0) * rng.range(0.68, 1.30);
                double selev = rng.range(0.26, 0.78);
                Vec3 sDir = normalize({std::cos(saz) * std::cos(selev), std::sin(saz) * std::cos(selev), std::sin(selev)});
                auto sPts = growCurve(sP, sDir, rng.range(0.16, 0.25), 3, 0.22, 0.12, 0.02);
                int sIdx = addBranch(sPts, 2, true);
                sk.branches[bIdx].children.push_back(sIdx);
                if (j < 3 || spec.variant == 0) {
                    sk.crowns.push_back({sPts.back(), rng.range(0.14, 0.19), rng.range(0.14, 0.19), rng.range(0.11, 0.15),
                                         0, 0, (spec.variant == 0) ? 15 : 13, 5, 0.150, false, false});
                }
            }
            sk.crowns.push_back({bPts.back(), rng.range(0.17, 0.22), rng.range(0.17, 0.22), rng.range(0.13, 0.16),
                                 0, 0, 19, 6, 0.160, false, false});
        }
        for (int j = 0; j < 4; ++j) {
            double saz = phi0 + 1.3 + j * kGoldenAngle;
            Vec3 sTan; Vec3 sP = samplePolyline(leaderPts, lerpd(0.25, 0.88, j / 3.0), sTan);
            auto sPts = growCurve(sP, normalize({std::cos(saz) * 0.82, std::sin(saz) * 0.82, 0.56}), rng.range(0.16, 0.24), 3, 0.20, 0.12, 0.0);
            int sIdx = addBranch(sPts, 2, true);
            sk.branches[leaderIdx].children.push_back(sIdx);
            if (j < 3) sk.crowns.push_back({sPts.back(), 0.16, 0.16, 0.13, 0, 0, 18, 6, 0.145, false, false});
        }
    } else if (spec.species == SP_SakuraTree) {
        // 樱花横展飘逸：抬高主干与下枝起点，严格把最底垂枝与花串抬高至 z >= 0.24，彻底消除擦镜头问题！
        double trunkLen = lerpd(0.44, 0.50, age01);
        double leanAz = rng.range(0, 2 * kPi);
        double leanAmt = rng.range(0.06, 0.11);
        std::vector<Vec3> trunkPts;
        for (int i = 0; i <= 9; ++i) {
            double t = double(i) / 9.0;
            double curve = std::sin(t * kPi * 1.15) * leanAmt * 0.65 + t * t * leanAmt * 0.75;
            trunkPts.push_back({std::cos(leanAz) * curve, std::sin(leanAz) * curve, -0.025 + (trunkLen + 0.025) * t});
        }
        int trunkIdx = addBranch(trunkPts, 0, false);

        int mainCount = (spec.variant == 0) ? 6 : 7;
        double phi0 = rng.range(0, 2 * kPi);
        for (int i = 0; i < mainCount; ++i) {
            double hT = lerpd(0.68, 0.98, double(i) / std::max(1, mainCount - 1));
            double az = phi0 + i * kGoldenAngle + rng.range(-0.18, 0.18);
            double elev = lerpd(0.32, 0.66, double(i) / std::max(1, mainCount - 1)) + rng.range(-0.06, 0.06);
            Vec3 baseTan; Vec3 baseP = samplePolyline(trunkPts, hT, baseTan);
            Vec3 dir = normalize({std::cos(az) * std::cos(elev), std::sin(az) * std::cos(elev), std::sin(elev)});
            double bLen = lerpd(0.40, 0.54, 1.0 - 0.30 * double(i) / mainCount) * lerpd(0.95, 1.12, age01);
            auto bPts = growCurve(baseP, dir, bLen, 7, 0.20, 0.12, 0.07, 0.31);
            int bIdx = addBranch(bPts, 1, false);
            sk.branches[trunkIdx].children.push_back(bIdx);

            int subCount = (spec.variant == 0) ? 3 : 4;
            for (int j = 0; j < subCount; ++j) {
                double st = lerpd(0.38, 0.95, double(j) / std::max(1, subCount - 1));
                Vec3 sTan; Vec3 sP = samplePolyline(bPts, st, sTan);
                double saz = az + ((j % 2 == 0) ? 1.0 : -1.0) * rng.range(0.48, 0.92);
                double selev = rng.range(0.16, 0.48);
                Vec3 sDir = normalize({std::cos(saz) * std::cos(selev), std::sin(saz) * std::cos(selev), std::sin(selev)});
                auto sPts = growCurve(sP, sDir, rng.range(0.18, 0.26), 4, 0.18, 0.10, 0.06, 0.31);
                int sIdx = addBranch(sPts, 2, true);
                sk.branches[bIdx].children.push_back(sIdx);
                sk.crowns.push_back({sPts.back(), rng.range(0.15, 0.21), rng.range(0.15, 0.21), rng.range(0.09, 0.12),
                                     1, 0, (spec.variant == 0) ? 15 : 13, 5, 0.152, false, false});
                // 枝梢仅在较高处垂挂精致短花串，确保净空优美
                if (j >= subCount - 2 && sPts.back().z > 0.36) {
                    sk.crowns.push_back({sPts.back() + Vec3{0, 0, -0.05}, 0.04, 0.04, 0.08,
                                         1, 0, 5, 1, 0.068, true, false});
                }
            }
            sk.crowns.push_back({bPts.back(), 0.18, 0.18, 0.10, 1, 0, 18, 6, 0.155, false, false});
        }
        Vec3 topTan; Vec3 topP = samplePolyline(trunkPts, 1.0, topTan);
        auto cPts = growCurve(topP, {0.06, -0.04, 1.0}, 0.26, 4, 0.18, 0.14, 0.02);
        int cIdx = addBranch(cPts, 1, true);
        sk.branches[trunkIdx].children.push_back(cIdx);
        // 樱花中央穹顶补足 4 根放射嫩枝，消除俯视图中心裸露辐条空洞！
        for (int j = 0; j < 4; ++j) {
            double saz = phi0 + 0.8 + j * kGoldenAngle;
            Vec3 sTan; Vec3 sP = samplePolyline(cPts, lerpd(0.28, 0.88, j / 3.0), sTan);
            auto sPts = growCurve(sP, normalize({std::cos(saz) * 0.78, std::sin(saz) * 0.78, 0.56}),
                                  rng.range(0.18, 0.26), 3, 0.20, 0.12, 0.04, 0.31);
            int sIdx = addBranch(sPts, 2, true);
            sk.branches[cIdx].children.push_back(sIdx);
        }
        sk.crowns.push_back({cPts.back(), 0.24, 0.24, 0.13, 1, 0, 44, 14, 0.155, false, false});
    } else if (spec.species == SP_GoldenTree) {
        double trunkLen = lerpd(0.48, 0.56, age01);
        double swAz = rng.range(0, 2 * kPi), swAmp = rng.range(0.025, 0.055);
        std::vector<Vec3> trunkPts;
        for (int i = 0; i <= 11; ++i) {
            double t = double(i) / 11.0;
            double sw = std::sin(t * kPi * 1.6) * swAmp;
            trunkPts.push_back({std::cos(swAz) * sw, std::sin(swAz) * sw, -0.025 + (trunkLen + 0.025) * t});
        }
        int trunkIdx = addBranch(trunkPts, 0, false);

        Vec3 topTan; Vec3 topP = samplePolyline(trunkPts, 1.0, topTan);
        auto leaderPts = growCurve(topP, {rng.range(-0.10, 0.10), rng.range(-0.10, 0.10), 1.0}, 0.34, 6, 0.16, 0.22, 0.0);
        int leaderIdx = addBranch(leaderPts, 1, false);
        sk.branches[trunkIdx].children.push_back(leaderIdx);
        sk.crowns.push_back({leaderPts.back(), 0.16, 0.16, 0.19, 0, 0, 40, 16, 0.145, false, false});

        int mainCount = (spec.variant == 0) ? 5 : 6;
        double phi0 = rng.range(0, 2 * kPi);
        for (int i = 0; i < mainCount; ++i) {
            double hT = lerpd(0.48, 0.96, double(i) / std::max(1, mainCount - 1));
            double az = phi0 + i * kGoldenAngle + rng.range(-0.18, 0.18);
            double elev = lerpd(0.62, 0.98, double(i) / std::max(1, mainCount - 1));
            Vec3 baseTan; Vec3 baseP = samplePolyline(trunkPts, hT, baseTan);
            Vec3 dir = normalize({std::cos(az) * std::cos(elev), std::sin(az) * std::cos(elev), std::sin(elev)});
            double bLen = lerpd(0.36, 0.28, double(i) / std::max(1, mainCount - 1)) * lerpd(0.95, 1.15, age01);
            auto bPts = growCurve(baseP, dir, bLen, 6, 0.18, 0.22, 0.0);
            int bIdx = addBranch(bPts, 1, false);
            sk.branches[trunkIdx].children.push_back(bIdx);
            for (int j = 0; j < 3; ++j) {
                Vec3 sTan; Vec3 sP = samplePolyline(bPts, lerpd(0.45, 0.92, double(j) / 2.0), sTan);
                double saz = az + ((j % 2 == 0) ? 1.0 : -1.0) * rng.range(0.45, 0.85);
                double selev = rng.range(0.45, 0.88);
                auto sPts = growCurve(sP, normalize({std::cos(saz) * std::cos(selev), std::sin(saz) * std::cos(selev), std::sin(selev)}),
                                      rng.range(0.15, 0.22), 3, 0.18, 0.18, 0.0);
                int sIdx = addBranch(sPts, 2, true);
                sk.branches[bIdx].children.push_back(sIdx);
                sk.crowns.push_back({sPts.back(), 0.13, 0.13, 0.15, 0, 0, 14, 6, 0.145, false, false});
            }
            sk.crowns.push_back({bPts.back(), 0.15, 0.15, 0.17, 0, 0, 18, 6, 0.150, false, false});
        }
        for (int j = 0; j < 3; ++j) {
            double saz = phi0 + 0.9 + j * kGoldenAngle;
            Vec3 sTan; Vec3 sP = samplePolyline(leaderPts, lerpd(0.32, 0.78, j / 2.0), sTan);
            auto sPts = growCurve(sP, normalize({std::cos(saz) * 0.55, std::sin(saz) * 0.55, 0.84}), rng.range(0.14, 0.20), 3, 0.16, 0.18, 0.0);
            int sIdx = addBranch(sPts, 2, true);
            sk.branches[leaderIdx].children.push_back(sIdx);
            sk.crowns.push_back({sPts.back(), 0.14, 0.14, 0.15, 0, 0, 16, 5, 0.142, false, false});
        }
    } else if (spec.species == SP_Conifer) {
        std::vector<Vec3> trunkPts;
        double leanX = rng.range(-0.025, 0.025), leanY = rng.range(-0.025, 0.025);
        for (int i = 0; i <= 16; ++i) {
            double t = double(i) / 16.0;
            double sw = std::sin(t * kPi) * 0.015;
            trunkPts.push_back({leanX * t + sw, leanY * t - sw * 0.5, -0.025 + 1.005 * t});
        }
        int trunkIdx = addBranch(trunkPts, 0, false);

        int tiers = (spec.variant == 0) ? 8 : 9;
        double phi0 = rng.range(0, 2 * kPi);
        for (int tier = 0; tier < tiers; ++tier) {
            double v = double(tier) / std::max(1, tiers - 1);
            double hT = lerpd(0.22, 0.88, v);
            double tierRad = lerpd(0.32, 0.085, std::pow(v, 0.82)) * lerpd(0.95, 1.15, age01);
            int bCount = (v < 0.45) ? 6 : (v < 0.78 ? 5 : 4);
            Vec3 baseTan; Vec3 baseP = samplePolyline(trunkPts, hT, baseTan);
            for (int k = 0; k < bCount; ++k) {
                double az = phi0 + tier * kGoldenAngle + (double(k) / bCount) * 2.0 * kPi + rng.range(-0.14, 0.14);
                double startDroop = lerpd(-0.30, 0.12, v);
                double tipLift = lerpd(0.18, 0.30, v);
                std::vector<Vec3> bPts{baseP};
                for (int s = 1; s <= 4; ++s) {
                    double st = double(s) / 4.0;
                    double r = tierRad * st;
                    double dz = tierRad * (startDroop * st + tipLift * st * st * st);
                    bPts.push_back(baseP + Vec3{std::cos(az) * r, std::sin(az) * r, dz});
                }
                int bIdx = addBranch(bPts, 1, true, true);
                sk.branches[trunkIdx].children.push_back(bIdx);
                // R6 迁移至 (2,0) 高山冷杉针叶单簇
                int c0 = (spec.variant == 0) ? 4 : 3;
                int c1 = (spec.variant == 0) ? 5 : 4;
                sk.crowns.push_back({bPts[2], tierRad * 0.34, tierRad * 0.34, 0.055, 2, 0, c0, 2, lerpd(0.15, 0.10, v), false, false});
                sk.crowns.push_back({bPts.back(), tierRad * 0.38, tierRad * 0.38, 0.060, 2, 0, c1, 2, lerpd(0.16, 0.10, v), false, false});
            }
        }
        sk.crowns.push_back({trunkPts.back() + Vec3{0, 0, -0.03}, 0.055, 0.055, 0.11, 2, 0, 16, 6, 0.105, false, false});
        sk.crowns.push_back({trunkPts[trunkPts.size() - 2], 0.085, 0.085, 0.06, 2, 0, 12, 4, 0.110, false, false});
    } else if (spec.species == SP_GinkgoTree) {
        // R6 全新银杏：挺拔通直塔阔伞形主干 + 层叠横展微上翘主枝 + 满树 (0,1) 纯金扇形银杏叶！
        double trunkLen = lerpd(0.82, 0.90, age01);
        double swAz = rng.range(0, 2 * kPi), swAmp = rng.range(0.015, 0.035);
        std::vector<Vec3> trunkPts;
        for (int i = 0; i <= 14; ++i) {
            double t = double(i) / 14.0;
            double sw = std::sin(t * kPi * 1.4) * swAmp;
            trunkPts.push_back({std::cos(swAz) * sw, std::sin(swAz) * sw, -0.025 + (trunkLen + 0.025) * t});
        }
        int trunkIdx = addBranch(trunkPts, 0, false);

        int tiers = (spec.variant == 0) ? 5 : 6;
        double phi0 = rng.range(0, 2 * kPi);
        for (int tier = 0; tier < tiers; ++tier) {
            double v = double(tier) / std::max(1, tiers - 1); // 0 下层宽展 -> 1 上层伞尖
            double hT = lerpd(0.36, 0.90, v);
            int bCount = (v < 0.45) ? 4 : 3;
            Vec3 baseTan; Vec3 baseP = samplePolyline(trunkPts, hT, baseTan);
            // 银杏经典塔阔伞形：中下层阔朗层叠横展，上层轻盈收尖，留出透气金光缝隙且严控三角面预算！
            double reachScale = lerpd(1.18, 0.42, std::pow(v, 0.92));
            double bBaseLen = 0.38 * reachScale * lerpd(0.95, 1.12, age01);
            for (int k = 0; k < bCount; ++k) {
                double az = phi0 + tier * kGoldenAngle + (double(k) / bCount) * 2.0 * kPi + rng.range(-0.20, 0.20);
                double elev = lerpd(0.18, 0.62, v) + rng.range(-0.06, 0.06);
                Vec3 dir = normalize({std::cos(az) * std::cos(elev), std::sin(az) * std::cos(elev), std::sin(elev)});
                auto bPts = growCurve(baseP, dir, bBaseLen * rng.range(0.88, 1.12), 5, 0.16, 0.16, 0.03, 0.24);
                int bIdx = addBranch(bPts, 1, false);
                sk.branches[trunkIdx].children.push_back(bIdx);

                int subCount = 2;
                for (int j = 0; j < subCount; ++j) {
                    Vec3 sTan; Vec3 sP = samplePolyline(bPts, lerpd(0.46, 0.88, double(j)), sTan);
                    double saz = az + ((j % 2 == 0) ? 1.0 : -1.0) * rng.range(0.46, 0.88);
                    double selev = lerpd(0.24, 0.66, v);
                    auto sPts = growCurve(sP, normalize({std::cos(saz) * std::cos(selev), std::sin(saz) * std::cos(selev), std::sin(selev)}),
                                          rng.range(0.12, 0.18), 3, 0.16, 0.16, 0.0, 0.24);
                    int sIdx = addBranch(sPts, 2, true);
                    sk.branches[bIdx].children.push_back(sIdx);
                    sk.crowns.push_back({sPts.back(), 0.145, 0.145, 0.088, 0, 1, (spec.variant == 0) ? 9 : 8, 3, 0.162, false, true});
                }
                sk.crowns.push_back({bPts.back(), 0.165, 0.165, 0.098, 0, 1, (spec.variant == 0) ? 11 : 10, 4, 0.168, false, true});
            }
        }
        // 顶部金灿灿圆伞冠
        sk.crowns.push_back({trunkPts.back() + Vec3{0, 0, 0.05}, 0.18, 0.18, 0.13, 0, 1, 22, 8, 0.162, false, false});
    } else if (spec.species == SP_MapleTree) {
        // R6 全新鸡爪槭红枫：苍劲优雅 S 弯低分叉曲干 + 广展层叠水平枝条 + 层次通透的 (1,1) 赤红掌状枫叶云片！
        double trunkLen = lerpd(0.35, 0.42, age01);
        double leanAz = rng.range(0, 2 * kPi);
        double sAmp = rng.range(0.055, 0.095) * lerpd(0.88, 1.24, age01);
        std::vector<Vec3> trunkPts;
        for (int i = 0; i <= 10; ++i) {
            double t = double(i) / 10.0;
            double sw = std::sin(t * kPi * 1.35) * sAmp + t * t * sAmp * 0.45;
            trunkPts.push_back({
                std::cos(leanAz) * sw - std::sin(leanAz) * std::sin(t * kPi * 2.0) * sAmp * 0.30,
                std::sin(leanAz) * sw + std::cos(leanAz) * std::sin(t * kPi * 2.0) * sAmp * 0.30,
                -0.025 + (trunkLen + 0.025) * t
            });
        }
        int trunkIdx = addBranch(trunkPts, 0, false);

        int mainCount = (spec.variant == 0) ? 6 : 7;
        double phi0 = rng.range(0, 2 * kPi);
        for (int i = 0; i < mainCount; ++i) {
            double hT = lerpd(0.54, 0.98, double(i) / std::max(1, mainCount - 1));
            // 鸡爪槭打散主枝方位角 + 随机不等长，彻底消除正顶俯视“十字 `+` 四臂”！
            double az = phi0 + i * kGoldenAngle + rng.range(-0.36, 0.36);
            double elev = lerpd(0.16, 0.58, double(i) / std::max(1, mainCount - 1)) + rng.range(-0.06, 0.06);
            Vec3 baseTan; Vec3 baseP = samplePolyline(trunkPts, hT, baseTan);
            Vec3 dir = normalize({std::cos(az) * std::cos(elev), std::sin(az) * std::cos(elev), std::sin(elev)});
            double bLen = lerpd(0.40, 0.54, 1.0 - 0.32 * double(i) / mainCount) * lerpd(0.95, 1.14, age01) * rng.range(0.80, 1.16);
            auto bPts = growCurve(baseP, dir, bLen, 7, 0.22, 0.14, 0.07, 0.24);
            int bIdx = addBranch(bPts, 1, false);
            sk.branches[trunkIdx].children.push_back(bIdx);

            int subCount = (spec.variant == 0) ? 3 : 4;
            for (int j = 0; j < subCount; ++j) {
                double st = lerpd(0.28, 0.94, double(j) / std::max(1, subCount - 1));
                Vec3 sTan; Vec3 sP = samplePolyline(bPts, st, sTan);
                // 宽幅 45°~76° 斜向填冠分枝，让红枫层叠云片连续饱满环绕主干！
                double saz = az + ((j % 2 == 0) ? 1.0 : -1.0) * rng.range(0.70, 1.34);
                double selev = rng.range(0.08, 0.40);
                auto sPts = growCurve(sP, normalize({std::cos(saz) * std::cos(selev), std::sin(saz) * std::cos(selev), std::sin(selev)}),
                                      rng.range(0.18, 0.27), 4, 0.20, 0.10, 0.05, 0.24);
                int sIdx = addBranch(sPts, 2, true);
                sk.branches[bIdx].children.push_back(sIdx);
                if (j < 3 || spec.variant == 0) {
                    sk.crowns.push_back({sPts.back(), rng.range(0.17, 0.22), rng.range(0.17, 0.22), rng.range(0.068, 0.095),
                                         1, 1, (spec.variant == 0) ? 15 : 13, 5, 0.158, false, true});
                }
            }
            sk.crowns.push_back({bPts.back(), 0.19, 0.19, 0.082, 1, 1, 18, 5, 0.162, false, true});
        }
        // 中央顶层错落红云 + 4 根中央伞盖红枫嫩枝（填补正顶俯视中心十字辐条空隙！）
        Vec3 topTan; Vec3 topP = samplePolyline(trunkPts, 1.0, topTan);
        auto cPts = growCurve(topP, {0.08, -0.05, 1.0}, 0.28, 4, 0.18, 0.14, 0.02);
        int cIdx = addBranch(cPts, 1, true);
        sk.branches[trunkIdx].children.push_back(cIdx);
        for (int j = 0; j < 4; ++j) {
            double saz = phi0 + 0.7 + j * kGoldenAngle;
            Vec3 sTan; Vec3 sP = samplePolyline(cPts, lerpd(0.26, 0.90, j / 3.0), sTan);
            auto sPts = growCurve(sP, normalize({std::cos(saz) * 0.86, std::sin(saz) * 0.86, 0.36}),
                                  rng.range(0.18, 0.27), 3, 0.22, 0.10, 0.04, 0.25);
            int sIdx = addBranch(sPts, 2, true);
            sk.branches[cIdx].children.push_back(sIdx);
        }
        sk.crowns.push_back({cPts.back(), 0.23, 0.23, 0.095, 1, 1, 36, 15, 0.158, false, true});
    } else if (spec.species == SP_Shrub) {
        // 灌木：外展枝 + 45° 对角填冠次枝 + 中央直立拱冠枝，消除俯视“星形辐条空隙”，呈现饱满连续圆灌木！
        int stemCount = (spec.variant == 0) ? 7 : 9;
        double phi0 = rng.range(0, 2 * kPi);
        for (int i = 0; i < stemCount; ++i) {
            double az = phi0 + i * kGoldenAngle + rng.range(-0.34, 0.34);
            double elev = rng.range(0.28, 0.80);
            Vec3 root{std::cos(az) * rng.range(0.0, 0.022), std::sin(az) * rng.range(0.0, 0.022), -0.04};
            Vec3 dir = normalize({std::cos(az) * std::cos(elev), std::sin(az) * std::cos(elev), std::sin(elev)});
            auto bPts = growCurve(root, dir, rng.range(0.32, 0.50), 5, 0.22, 0.14, 0.08);
            int bIdx = addBranch(bPts, 0, false);
            // 3 根大张角斜向填冠小枝（0.70~1.34 rad）直接交叉补满相邻主枝间的 45° 空洞！
            for (int j = 0; j < 3; ++j) {
                Vec3 sTan; Vec3 sP = samplePolyline(bPts, lerpd(0.26, 0.86, j / 2.0), sTan);
                double saz = az + ((j % 2 == 0) ? 1.0 : -1.0) * rng.range(0.70, 1.34);
                double selev = rng.range(0.18, 0.68);
                auto sPts = growCurve(sP, normalize({std::cos(saz) * std::cos(selev), std::sin(saz) * std::cos(selev), std::sin(selev)}),
                                      rng.range(0.17, 0.27), 3, 0.22, 0.12, 0.05);
                int sIdx = addBranch(sPts, 1, true);
                sk.branches[bIdx].children.push_back(sIdx);
                if (j < 2) {
                    sk.crowns.push_back({sPts.back(), 0.21, 0.21, 0.15, 0, 0, (spec.variant == 0) ? 15 : 13, 4, 0.21, false, false});
                }
            }
            sk.crowns.push_back({bPts.back(), 0.23, 0.23, 0.16, 0, 0, (spec.variant == 0) ? 16 : 14, 5, 0.22, false, false});
        }
        // 中央直立丰满主冠枝 + 水平交叉小枝（填满顶部与内芯圆穹顶）
        int coreStems = (spec.variant == 0) ? 4 : 5;
        for (int i = 0; i < coreStems; ++i) {
            double az = phi0 + 0.52 + i * kGoldenAngle + rng.range(-0.26, 0.26);
            double elev = rng.range(0.86, 1.34);
            Vec3 root{std::cos(az) * rng.range(0.0, 0.018), std::sin(az) * rng.range(0.0, 0.018), -0.03};
            Vec3 dir = normalize({std::cos(az) * std::cos(elev), std::sin(az) * std::cos(elev), std::sin(elev)});
            auto cPts = growCurve(root, dir, rng.range(0.32, 0.45), 4, 0.20, 0.16, 0.04);
            int cIdx = addBranch(cPts, 1, true);
            for (int j = 0; j < 2; ++j) {
                Vec3 sTan; Vec3 sP = samplePolyline(cPts, lerpd(0.34, 0.78, j), sTan);
                double saz = az + ((j == 0) ? 1.0 : -1.0) * rng.range(0.75, 1.38);
                auto sPts = growCurve(sP, normalize({std::cos(saz) * 0.86, std::sin(saz) * 0.86, 0.50}),
                                      rng.range(0.16, 0.24), 3, 0.22, 0.12, 0.04);
                int sIdx = addBranch(sPts, 1, true);
                sk.branches[cIdx].children.push_back(sIdx);
            }
        }
        sk.crowns.push_back({{0, 0, 0.34}, 0.30, 0.30, 0.22, 0, 0, 34, 10, 0.22, false, false});
        sk.crowns.push_back({{0, 0, 0.18}, 0.28, 0.28, 0.13, 0, 0, 26, 8, 0.21, false, false});
    }

    // Pipe Model 截面积守恒（r_parent^2.2 = sum(r_child^2.2)）
    const double pExp = 2.2;
    const double leafTipR = (spec.species == SP_Shrub) ? 0.0068
                          : (spec.species == SP_Conifer) ? 0.0052 : 0.0064;
    const double trunkScale = (spec.species == SP_Shrub) ? woodScale : (woodScale * 0.78);
    for (int i = int(sk.branches.size()) - 1; i >= 0; --i) {
        auto& b = sk.branches[i];
        double rEnd = leafTipR * trunkScale * (b.isTwigTip ? 0.72 : 1.0);
        if (!b.children.empty()) {
            double sumArea = 0.0;
            for (int ch : b.children) sumArea += std::pow(sk.branches[ch].radii.front(), pExp);
            rEnd = std::max(rEnd, std::pow(sumArea, 1.0 / pExp));
        }
        double rStart = rEnd * (b.depth == 0 ? ((spec.species == SP_Conifer || spec.species == SP_GinkgoTree) ? 1.56 : 1.42)
                               : b.depth == 1 ? 1.28 : 1.20);
        if (b.depth == 0 && (spec.species == SP_Conifer || spec.species == SP_GinkgoTree)) {
            double baseR = (spec.species == SP_GinkgoTree ? 0.032 : 0.028) * lerpd(0.86, 1.38, age01);
            double topR = (spec.species == SP_Conifer) ? 0.0025 : 0.0045;
            sk.baseRadiusRaw = baseR;
            for (size_t k = 0; k < b.pts.size(); ++k) {
                double t = double(k) / std::max<size_t>(1, b.pts.size() - 1);
                b.radii[k] = lerpd(baseR, topR, std::pow(t, 0.80));
            }
            continue;
        }
        if (b.depth == 0 && spec.species != SP_Shrub) {
            double minAgeR = 0.028 * lerpd(0.88, 1.42, age01);
            rStart = std::max(rStart, minAgeR);
            sk.baseRadiusRaw = rStart;
        } else if (b.depth == 0) {
            sk.baseRadiusRaw = rStart;
        }
        for (size_t k = 0; k < b.pts.size(); ++k) {
            double t = double(k) / std::max<size_t>(1, b.pts.size() - 1);
            b.radii[k] = lerpd(rStart, rEnd, std::pow(t, 0.86));
        }
    }
    return sk;
}

// 用平行传输标架（Bishop Frame）挤出平滑渐细圆管，R6 采样 (3,0) 无缝老树皮
void emitBranchTube(MeshData& out, const BranchNode& b, int radialSegs, bool addButtress, uint64_t seed) {
    if (b.pts.size() < 2) return;
    Rng rng(seed);
    const double buttressPhase = rng.range(0, 2 * kPi);
    const int buttressLobes = rng.rangeInt(4, 6);
    const UVRect bark = cellRect(3, 0);

    std::vector<double> arc(b.pts.size(), 0.0);
    for (size_t i = 1; i < b.pts.size(); ++i) arc[i] = arc[i - 1] + len(b.pts[i] - b.pts[i - 1]);

    std::vector<Vec3> tangs(b.pts.size()), rights(b.pts.size()), ups(b.pts.size());
    for (size_t i = 0; i < b.pts.size(); ++i) {
        if (i == 0) tangs[i] = normalize(b.pts[1] - b.pts[0]);
        else if (i + 1 == b.pts.size()) tangs[i] = normalize(b.pts[i] - b.pts[i - 1]);
        else tangs[i] = normalize(b.pts[i + 1] - b.pts[i - 1]);
    }
    makeBasis(tangs[0], rights[0], ups[0]);
    for (size_t i = 1; i < b.pts.size(); ++i) {
        Vec3 axis = cross(tangs[i - 1], tangs[i]);
        double s = len(axis);
        if (s > 1e-6) {
            double ang = std::atan2(s, clampd(dot(tangs[i - 1], tangs[i]), -1.0, 1.0));
            rights[i] = normalize(rotateAround(rights[i - 1], axis, ang));
        } else {
            rights[i] = rights[i - 1];
        }
        ups[i] = normalize(cross(rights[i], tangs[i]));
    }

    auto wrapBarkV = [&](double s) -> double {
        double p = std::fmod(s / 0.28, 2.0);
        if (p < 0) p += 2.0;
        double tri = (p <= 1.0) ? p : (2.0 - p);
        return lerpd(bark.v0, bark.v1, tri);
    };
    auto wrapBarkU = [&](double frac) -> double {
        double p = std::fmod(frac, 1.0);
        if (p < 0) p += 1.0;
        double tri = (p <= 0.5) ? (p * 2.0) : (2.0 - p * 2.0);
        return lerpd(bark.u0, bark.u1, tri);
    };

    const uint32_t baseV = uint32_t(out.verts.size());
    const int ringCols = radialSegs + 1;
    for (size_t i = 0; i < b.pts.size(); ++i) {
        double t = double(i) / std::max<size_t>(1, b.pts.size() - 1);
        double vv = wrapBarkV(arc[i]);
        for (int j = 0; j < ringCols; ++j) {
            double uf = double(j) / radialSegs;
            double ang = uf * 2.0 * kPi;
            double rad = b.radii[i];
            if (addButtress && t < 0.22) {
                double flare = std::pow(1.0 - t / 0.22, 1.85);
                double lobe = 0.5 + 0.5 * std::cos(ang * buttressLobes + buttressPhase);
                rad *= 1.0 + flare * (0.28 + 0.58 * lobe);
            }
            Vec3 radialDir = normalize(rights[i] * std::cos(ang) + ups[i] * std::sin(ang));
            Vec3 pos = b.pts[i] + radialDir * rad;
            if (addButtress && i == 0) pos.z = -0.04;
            out.verts.push_back({float(pos.x), float(pos.y), float(pos.z),
                                 float(radialDir.x), float(radialDir.y), float(radialDir.z),
                                 float(wrapBarkU(uf)), float(vv), 0u});
        }
    }

    for (size_t i = 0; i + 1 < b.pts.size(); ++i) {
        for (int j = 0; j < radialSegs; ++j) {
            uint32_t i0 = baseV + uint32_t(i * size_t(ringCols) + size_t(j));
            uint32_t i1 = i0 + 1;
            uint32_t i2 = i0 + uint32_t(ringCols);
            uint32_t i3 = i2 + 1;
            auto pushTri = [&](uint32_t a, uint32_t bIdx, uint32_t c) {
                const auto& va = out.verts[a]; const auto& vb = out.verts[bIdx]; const auto& vc = out.verts[c];
                Vec3 gn = cross(Vec3{vb.x - va.x, vb.y - va.y, vb.z - va.z}, Vec3{vc.x - va.x, vc.y - va.y, vc.z - va.z});
                Vec3 vn{va.nx + vb.nx + vc.nx, va.ny + vb.ny + vc.ny, va.nz + vb.nz + vc.nz};
                if (dot(gn, vn) < 0) std::swap(bIdx, c);
                out.faces.push_back(a); out.faces.push_back(bIdx); out.faces.push_back(c);
            };
            pushTri(i0, i2, i3);
            pushTri(i0, i3, i1);
        }
    }
}

void emitCurvedLeafCard(MeshData& out, const Vec3& center, double w, double h,
                        double yaw, double pitch, double roll, double camber,
                        const UVRect& rect, const Vec3& subCrownCenter, bool highDetail,
                        std::vector<std::pair<uint32_t, uint32_t>>* cardRanges = nullptr) {
    const double cy = std::cos(yaw), sy = std::sin(yaw);
    const double cp = std::cos(pitch), sp = std::sin(pitch);
    const double cr = std::cos(roll), sr = std::sin(roll);
    auto xform = [&](const Vec3& p) -> Vec3 {
        double x1 = p.x * cr + p.z * sr, y1 = p.y, z1 = -p.x * sr + p.z * cr;
        double x2 = x1, y2 = y1 * cp - z1 * sp, z2 = y1 * sp + z1 * cp;
        return {center.x + x2 * cy - y2 * sy, center.y + x2 * sy + y2 * cy, center.z + z2};
    };

    const int gx = highDetail ? 3 : 2;
    const int gy = highDetail ? 3 : 2;
    const uint32_t base = uint32_t(out.verts.size());
    for (int j = 0; j < gy; ++j) {
        double tv = double(j) / (gy - 1);
        for (int i = 0; i < gx; ++i) {
            double tu = double(i) / (gx - 1);
            double lx = (tu - 0.5) * w;
            double ly = (0.5 - tv) * h;
            double dx = (tu - 0.5) * 2.0, dy = (tv - 0.5) * 2.0;
            double lz = camber * (1.0 - dx * dx * 0.72 - dy * dy * 0.65) - std::abs(dx) * camber * 0.35;
            Vec3 wp = xform({lx, ly, lz});
            Vec3 fromSub = normalize(wp - subCrownCenter, {0, 0, 1});
            Vec3 n = normalize(fromSub * 0.75 + Vec3{0, 0, 0.25});
            out.verts.push_back({float(wp.x), float(wp.y), float(wp.z),
                                 float(n.x), float(n.y), float(n.z),
                                 float(lerpd(rect.u0, rect.u1, tu)), float(lerpd(rect.v0, rect.v1, tv)), 1u});
        }
    }
    if (cardRanges) cardRanges->push_back({base, uint32_t(out.verts.size())});
    for (int j = 0; j + 1 < gy; ++j) {
        for (int i = 0; i + 1 < gx; ++i) {
            uint32_t a = base + uint32_t(j * gx + i), b = a + 1, c = a + uint32_t(gx), d = c + 1;
            out.faces.push_back(a); out.faces.push_back(c); out.faces.push_back(d);
            out.faces.push_back(a); out.faces.push_back(d); out.faces.push_back(b);
        }
    }
    ++out.cardCount;
}

struct BuiltLOD {
    MeshData mesh;
    std::vector<std::pair<uint32_t, uint32_t>> cardRanges;
};

// 安全添加叶片三角面：校验绕序与目标叶片法线一致，确保 TwoSidedSign 在相邻折面间不反向花脸
inline void pushLeafTri(MeshData& out, uint32_t a, uint32_t b, uint32_t c, const Vec3& refN) {
    const auto& va = out.verts[a];
    const auto& vb = out.verts[b];
    const auto& vc = out.verts[c];
    Vec3 gn = cross(Vec3{vb.x - va.x, vb.y - va.y, vb.z - va.z},
                    Vec3{vc.x - va.x, vc.y - va.y, vc.z - va.z});
    if (dot(gn, refN) < 0.0) std::swap(b, c);
    out.faces.push_back(a);
    out.faces.push_back(b);
    out.faces.push_back(c);
}

// 沿着已有枝干生长真实三级细枝嫩梢（仅用于 LOD0），让每一片独立 3D 叶子都有真实木质着生支点
struct TwigSpur {
    std::vector<Vec3> pts;
    std::vector<double> radii;
    double length = 0.0;
    double outer01 = 0.5;
    double tier01 = 0.5;
    bool isWhorlSide = false;
};

inline Vec3 samplePts(const std::vector<Vec3>& pts, double t, Vec3& tangent) {
    if (pts.size() < 2) { tangent = {0, 0, 1}; return pts.empty() ? Vec3{} : pts[0]; }
    double f = clampd(t, 0.0, 1.0) * double(pts.size() - 1);
    size_t i = std::min(pts.size() - 2, size_t(std::floor(f)));
    double u = f - double(i);
    tangent = normalize(pts[i + 1] - pts[i], {0, 0, 1});
    return pts[i] * (1.0 - u) + pts[i + 1] * u;
}

inline double polylineLength(const std::vector<Vec3>& pts) {
    double s = 0.0;
    for (size_t i = 1; i < pts.size(); ++i) s += len(pts[i] - pts[i - 1]);
    return s;
}

// 计算冠层整体包围中心与各子冠参考中心，用于“0.55 子冠球面法线 + 0.45 叶片折面法线”双层立体光照融合
inline Vec3 nearestCrownRef(const std::vector<SubCrown>& crowns, const Vec3& crownAvg, const Vec3& p) {
    if (crowns.empty()) return crownAvg;
    double bestD2 = 1e30;
    Vec3 best = crownAvg;
    for (const auto& c : crowns) {
        Vec3 d = p - c.center;
        double d2 = dot(d, d);
        if (d2 < bestD2) { bestD2 = d2; best = c.center; }
    }
    return best * 0.72 + crownAvg * 0.28;
}

// 将单叶局部坐标系（x 沿叶轴从叶柄指向叶尖，y 横向左右叶翼，z 垂直叶面）变换至世界空间
struct LeafXform {
    Vec3 origin, ax, ay, az;
    Vec3 apply(double lx, double ly, double lz) const {
        return origin + ax * lx + ay * ly + az * lz;
    }
    Vec3 applyDir(const Vec3& d) const {
        return ax * d.x + ay * d.y + az * d.z;
    }
};

inline LeafXform makeLeafXform(const Vec3& origin, const Vec3& fwdDir, double rollRad) {
    Vec3 ax = normalize(fwdDir, {1, 0, 0});
    Vec3 ref = (std::abs(ax.z) < 0.90) ? Vec3{0, 0, 1} : Vec3{1, 0, 0};
    Vec3 ay0 = normalize(cross(ref, ax));
    Vec3 az0 = normalize(cross(ax, ay0));
    double cr = std::cos(rollRad), sr = std::sin(rollRad);
    return {origin, ax, ay0 * cr + az0 * sr, -ay0 * sr + az0 * cr};
}

// 1) 阔叶 / 鎏金圣树 / 灌木：饱满平滑穹拱微杯曲面卵叶（7 顶点，6 三角面，圆润厚边软法线杜绝折纸硬棱！）
void emit3DOvateLeaf(MeshData& out, const Vec3& basePos, const Vec3& fwdDir, double rollRad,
                     double lengthL, double aspectMul, double vFoldRad, double tipDroop,
                     double midArch, double sideBend, double twistRad, double asymL, double asymR,
                     const UVRect& patch, bool flipU, bool flipV, bool swapUV,
                     const Vec3& subCrownCenter, std::vector<std::pair<uint32_t, uint32_t>>* ranges) {
    const double halfW = lengthL * 0.34 * aspectMul;
    // 温和微杯穹拱替代生硬 V-fold 折痕：叶翼柔和下抱制造饱满肉感厚度而非硬折纸飞机
    const double cupZ1 = -halfW * std::sin(vFoldRad * 0.45);
    const double cupZ2 = -halfW * 0.55 * std::sin(vFoldRad * 0.42);
    LeafXform xf = makeLeafXform(basePos, fwdDir, rollRad);

    auto tw = [&](double x, double y, double z) -> Vec3 {
        double a = twistRad * (x / std::max(1e-5, lengthL));
        double ca = std::cos(a), sa = std::sin(a);
        return xf.apply(x, y * ca - z * sa, y * sa + z * ca);
    };

    const Vec3 p[7] = {
        tw(0.0,               0.0,                                    0.0),
        tw(0.30 * lengthL,   -halfW * 0.98 * asymL,                   midArch * 0.86 + cupZ1),
        tw(0.42 * lengthL,    sideBend * lengthL * 0.12,              midArch * 1.12),
        tw(0.30 * lengthL,    halfW * 0.98 * asymR,                   midArch * 0.86 + cupZ1),
        tw(0.68 * lengthL,   -halfW * 0.82 * asymL + sideBend * lengthL * 0.42, midArch * 0.62 - tipDroop * 0.32 + cupZ2),
        tw(0.68 * lengthL,    halfW * 0.82 * asymR + sideBend * lengthL * 0.42, midArch * 0.62 - tipDroop * 0.32 + cupZ2),
        tw(lengthL,           sideBend * lengthL,                     -tipDroop),
    };
    const double uvC[7][2] = {
        {0.50, 0.92}, {0.16, 0.60}, {0.50, 0.56}, {0.84, 0.60},
        {0.24, 0.28}, {0.76, 0.28}, {0.50, 0.06},
    };
    const int tris[6][3] = {
        {0, 2, 1}, {0, 3, 2}, {1, 2, 4}, {2, 3, 5}, {2, 5, 4}, {4, 5, 6},
    };

    Vec3 surfN[7];
    Vec3 mainN = normalize(xf.az, {0, 0, 1});
    for (int t = 0; t < 6; ++t) {
        int a = tris[t][0], b = tris[t][1], c = tris[t][2];
        Vec3 fn = normalize(cross(p[b] - p[a], p[c] - p[a]), mainN);
        if (dot(fn, mainN) < 0.0) fn = -fn;
        surfN[a] += fn; surfN[b] += fn; surfN[c] += fn;
    }

    const uint32_t baseV = uint32_t(out.verts.size());
    for (int i = 0; i < 7; ++i) {
        Vec3 fromSub = normalize(p[i] - subCrownCenter, {0, 0, 1});
        Vec3 ln = normalize(surfN[i], mainN);
        // R7.1 治本软法线：0.84 子冠柔化体积法线 + 0.16 平滑穹拱法线，彻底消除折纸三角形明暗突变！
        Vec3 n = normalize(fromSub * 0.84 + ln * 0.16, fromSub);
        float u = 0, v = 0;
        mapLeafUV(patch, uvC[i][0], uvC[i][1], flipU, flipV, swapUV, u, v);
        out.verts.push_back({float(p[i].x), float(p[i].y), float(p[i].z),
                             float(n.x), float(n.y), float(n.z), u, v, 1u});
    }
    if (ranges) ranges->push_back({baseV, uint32_t(out.verts.size())});
    for (int t = 0; t < 6; ++t) {
        pushLeafTri(out, baseV + tris[t][0], baseV + tris[t][1], baseV + tris[t][2], mainN);
    }
    ++out.cardCount;
}

// 2) 银杏：真实 3D 平滑微穹双裂扇形银杏叶（10 顶点，8 三角面，圆润厚边软法线杜绝黄纸飞机折棱！）
void emit3DGinkgoFanLeaf(MeshData& out, const Vec3& basePos, const Vec3& fwdDir, double rollRad,
                         double rad, double halfSpan, double cleftDepth, double pleatAmp, double droop,
                         Rng& rng, const UVRect& patch, bool flipU, bool flipV, bool swapUV,
                         const Vec3& subCrownCenter, std::vector<std::pair<uint32_t, uint32_t>>* ranges) {
    LeafXform xf = makeLeafXform(basePos, fwdDir, rollRad);
    const double relAng[9] = {-1.00, -0.74, -0.46, -0.18, 0.00, 0.18, 0.46, 0.74, 1.00};
    const double relRad[9] = { 0.88,  1.00,  1.05,  0.98, 1.0 - cleftDepth, 0.98, 1.05, 1.00, 0.88};
    // 抛弃锯齿手风琴交替褶皱，改用柔和连贯的圆弧微穹起伏
    const double relDome[9] = {-0.38, -0.10,  0.14,  0.04, -0.06,  0.04,  0.14, -0.10, -0.38};

    Vec3 p[10];
    double uvC[10][2];
    p[0] = xf.apply(0.0, 0.0, pleatAmp * 0.18);
    uvC[0][0] = 0.50; uvC[0][1] = 0.92;
    for (int k = 0; k < 9; ++k) {
        double a = relAng[k] * halfSpan + rng.range(-0.032, 0.032);
        double rr = rad * relRad[k] * rng.range(0.95, 1.05);
        double zz = pleatAmp * relDome[k] + rng.range(-pleatAmp * 0.12, pleatAmp * 0.12) - droop * (0.40 + 0.60 * std::cos(a * 0.75));
        p[k + 1] = xf.apply(std::cos(a) * rr, std::sin(a) * rr, zz);
        uvC[k + 1][0] = 0.50 + 0.44 * std::sin(a);
        uvC[k + 1][1] = clampd(0.88 - 0.80 * std::cos(a) * relRad[k], 0.04, 0.94);
    }

    Vec3 mainN = normalize(xf.az, {0, 0, 1});
    Vec3 surfN[10];
    for (int k = 1; k <= 8; ++k) {
        Vec3 fn = normalize(cross(p[k] - p[0], p[k + 1] - p[0]), mainN);
        if (dot(fn, mainN) < 0.0) fn = -fn;
        surfN[0] += fn; surfN[k] += fn; surfN[k + 1] += fn;
    }

    const uint32_t baseV = uint32_t(out.verts.size());
    for (int i = 0; i < 10; ++i) {
        Vec3 fromSub = normalize(p[i] - subCrownCenter, {0, 0, 1});
        // R7.1：0.85 子冠体积法线 + 0.15 扇面弧度法线，让黄金扇叶厚润丝滑
        Vec3 n = normalize(fromSub * 0.85 + normalize(surfN[i], mainN) * 0.15, fromSub);
        float u = 0, v = 0;
        mapLeafUV(patch, uvC[i][0], uvC[i][1], flipU, flipV, swapUV, u, v);
        out.verts.push_back({float(p[i].x), float(p[i].y), float(p[i].z),
                             float(n.x), float(n.y), float(n.z), u, v, 1u});
    }
    if (ranges) ranges->push_back({baseV, uint32_t(out.verts.size())});
    for (int k = 1; k <= 8; ++k) {
        pushLeafTri(out, baseV, baseV + uint32_t(k), baseV + uint32_t(k + 1), mainN);
    }
    ++out.cardCount;
}

// 3) 鸡爪槭红枫：丰盈平滑穹拱五裂掌叶（10 顶点，8 三角面，圆润掌裂 + 柔顺微垂消除尖刺折纸感！）
void emit3DMapleLeaf(MeshData& out, const Vec3& basePos, const Vec3& fwdDir, double rollRad,
                     double rad, double cupDepth, Rng& rng, const UVRect& patch,
                     bool flipU, bool flipV, bool swapUV, const Vec3& subCrownCenter,
                     std::vector<std::pair<uint32_t, uint32_t>>* ranges) {
    LeafXform xf = makeLeafXform(basePos, fwdDir, rollRad);
    // 略微收饱满裂口（0.46..0.52），呈现自然厚润红枫而非锐利纸星飞镖！
    const double baseAng[9] = {-1.76, -1.24, -0.78, -0.36, 0.00, 0.36, 0.78, 1.24, 1.76};
    const double baseRad[9] = { 0.62,  0.46,  0.90,  0.50, 1.00, 0.50, 0.90, 0.46, 0.62};

    const Vec3 palmLocal{rad * 0.24, 0.0, cupDepth * 0.35};
    Vec3 p[10];
    double uvC[10][2];
    p[0] = xf.apply(palmLocal.x, palmLocal.y, palmLocal.z);
    uvC[0][0] = 0.50; uvC[0][1] = 0.50;
    for (int k = 0; k < 9; ++k) {
        bool isTip = ((k % 2) == 0);
        double a = baseAng[k] + rng.range(-0.06, 0.06);
        double rr = rad * baseRad[k] * rng.range(isTip ? 0.88 : 0.92, isTip ? 1.12 : 1.08);
        // 平滑柔和穹拱下垂，禁止相邻裂尖大幅反向翘折出硬三角形！
        double zz = isTip ? (-cupDepth * 0.55 + rng.range(-0.06, 0.05) * rad)
                          : (-cupDepth * 0.12 + rng.range(-0.03, 0.04) * rad);
        double lx = palmLocal.x + std::cos(a) * rr;
        double ly = palmLocal.y + std::sin(a) * rr;
        p[k + 1] = xf.apply(lx, ly, zz);
        uvC[k + 1][0] = clampd(0.50 + 0.44 * std::sin(a) * baseRad[k], 0.05, 0.95);
        uvC[k + 1][1] = clampd(0.50 - 0.44 * std::cos(a) * baseRad[k], 0.05, 0.95);
    }

    Vec3 mainN = normalize(xf.az, {0, 0, 1});
    Vec3 surfN[10];
    for (int k = 1; k <= 8; ++k) {
        Vec3 fn = normalize(cross(p[k] - p[0], p[k + 1] - p[0]), mainN);
        if (dot(fn, mainN) < 0.0) fn = -fn;
        surfN[0] += fn; surfN[k] += fn; surfN[k + 1] += fn;
    }

    const uint32_t baseV = uint32_t(out.verts.size());
    for (int i = 0; i < 10; ++i) {
        Vec3 fromSub = normalize(p[i] - subCrownCenter, {0, 0, 1});
        // R7.1：0.86 子冠体积软法线 + 0.14 平滑穹拱，彻底消灭红枫折纸明暗块！
        Vec3 n = normalize(fromSub * 0.86 + normalize(surfN[i], mainN) * 0.14, fromSub);
        float u = 0, v = 0;
        mapLeafUV(patch, uvC[i][0], uvC[i][1], flipU, flipV, swapUV, u, v);
        out.verts.push_back({float(p[i].x), float(p[i].y), float(p[i].z),
                             float(n.x), float(n.y), float(n.z), u, v, 1u});
    }
    if (ranges) ranges->push_back({baseV, uint32_t(out.verts.size())});
    for (int k = 1; k <= 8; ++k) {
        pushLeafTri(out, baseV, baseV + uint32_t(k), baseV + uint32_t(k + 1), mainN);
    }
    ++out.cardCount;
}

// 4) 吉野樱：重叠圆润蓬松五瓣微碗樱花（16 顶点，10 三角面，软瓣相接绝无放射尖楔纸缝！）
void emit3DSakuraBlossom(MeshData& out, const Vec3& centerPos, const Vec3& normalDir, double rotRad,
                         double rad, double cupH, Rng& rng, const UVRect& patch,
                         const UVRect& heartPatch, bool flipU, bool flipV,
                         const Vec3& subCrownCenter, std::vector<std::pair<uint32_t, uint32_t>>* ranges) {
    Vec3 az = normalize(normalDir, {0, 0, 1});
    Vec3 ref = (std::abs(az.z) < 0.90) ? Vec3{0, 0, 1} : Vec3{1, 0, 0};
    Vec3 ax = normalize(cross(ref, az));
    Vec3 ay = normalize(cross(az, ax));
    auto xf = [&](double lx, double ly, double lz) {
        return centerPos + ax * lx + ay * ly + az * lz;
    };

    Vec3 p[16];
    float uvU[16], uvV[16];
    p[0] = xf(0.0, 0.0, -cupH * 0.25);
    (void)heartPatch;
    mapLeafUV(patch, 0.50, 0.50, flipU, flipV, false, uvU[0], uvV[0]);

    for (int pet = 0; pet < 5; ++pet) {
        double a = rotRad + double(pet) * (2.0 * kPi / 5.0) + rng.range(-0.05, 0.05);
        double pr = rad * rng.range(0.94, 1.06);
        double flut = rng.range(-0.05, 0.06) * cupH;
        // 放宽瓣宽至 ±0.61 rad，相邻花瓣轻柔相接成饱满花碗，杜绝 V 形纸屑缺缝！
        double aL = a - 0.61, aM = a, aR = a + 0.61;
        double rSide = pr * rng.range(0.90, 0.95);
        double rMid = pr * rng.range(1.00, 1.05);
        int bi = 1 + pet * 3;
        p[bi + 0] = xf(std::cos(aL) * rSide, std::sin(aL) * rSide, cupH * 0.88 + flut);
        p[bi + 1] = xf(std::cos(aM) * rMid,  std::sin(aM) * rMid,  cupH + flut * 0.8);
        p[bi + 2] = xf(std::cos(aR) * rSide, std::sin(aR) * rSide, cupH * 0.88 + flut * 0.9);
        mapLeafUV(patch, 0.50 + 0.36 * std::cos(aL), 0.50 + 0.36 * std::sin(aL), flipU, flipV, false, uvU[bi + 0], uvV[bi + 0]);
        mapLeafUV(patch, 0.50 + 0.43 * std::cos(aM), 0.50 + 0.43 * std::sin(aM), flipU, flipV, false, uvU[bi + 1], uvV[bi + 1]);
        mapLeafUV(patch, 0.50 + 0.36 * std::cos(aR), 0.50 + 0.36 * std::sin(aR), flipU, flipV, false, uvU[bi + 2], uvV[bi + 2]);
    }

    Vec3 surfN[16];
    for (int pet = 0; pet < 5; ++pet) {
        int bi = 1 + pet * 3;
        Vec3 fn1 = normalize(cross(p[bi + 0] - p[0], p[bi + 1] - p[0]), az);
        if (dot(fn1, az) < 0.0) fn1 = -fn1;
        surfN[0] += fn1; surfN[bi + 0] += fn1; surfN[bi + 1] += fn1;
        Vec3 fn2 = normalize(cross(p[bi + 1] - p[0], p[bi + 2] - p[0]), az);
        if (dot(fn2, az) < 0.0) fn2 = -fn2;
        surfN[0] += fn2; surfN[bi + 1] += fn2; surfN[bi + 2] += fn2;
    }

    const uint32_t baseV = uint32_t(out.verts.size());
    for (int i = 0; i < 16; ++i) {
        Vec3 fromSub = normalize(p[i] - subCrownCenter, {0, 0, 1});
        // R7.1：0.86 子冠绒球软法线 + 0.14 微碗法线，呈现吉卜力云团樱花厚度感！
        Vec3 n = normalize(fromSub * 0.86 + normalize(surfN[i], az) * 0.14, fromSub);
        out.verts.push_back({float(p[i].x), float(p[i].y), float(p[i].z),
                             float(n.x), float(n.y), float(n.z), uvU[i], uvV[i], 1u});
    }
    if (ranges) ranges->push_back({baseV, uint32_t(out.verts.size())});
    for (int pet = 0; pet < 5; ++pet) {
        uint32_t bi = baseV + uint32_t(1 + pet * 3);
        pushLeafTri(out, baseV, bi + 0, bi + 1, az);
        pushLeafTri(out, baseV, bi + 1, bi + 2, az);
    }
    ++out.cardCount;
}

// 5) 高山冷杉：厚润微弧 3 枚立体针叶束（每束 12 顶点，6 三角面，软法线饱满苍翠！）
void emit3DConiferBundle(MeshData& out, const Vec3& basePos, const Vec3& branchFwd, double bundleAz,
                         double bladeLen, double bladeW, Rng& rng, const UVRect* patches,
                         double tipBias01, const Vec3& subCrownCenter,
                         std::vector<std::pair<uint32_t, uint32_t>>* ranges) {
    const uint32_t baseV = uint32_t(out.verts.size());
    Vec3 bRight, bUp;
    makeBasis(normalize(branchFwd, {1, 0, 0}), bRight, bUp);
    Vec3 radial = normalize(bRight * std::cos(bundleAz) + bUp * std::sin(bundleAz));
    Vec3 tangent = normalize(cross(branchFwd, radial));

    for (int f = 0; f < 3; ++f) {
        double fanAng = (f - 1) * rng.range(0.50, 0.78) + rng.range(-0.14, 0.14);
        double pitchUp = rng.range(0.18, 0.68);
        Vec3 dir = normalize(branchFwd * lerpd(0.42, 0.76, rng.u01()) + radial * (std::cos(fanAng) * 0.72) +
                             tangent * (std::sin(fanAng) * 0.68) + Vec3{0, 0, pitchUp * 0.45});
        double L = bladeLen * rng.range(0.78, 1.20);
        double W = bladeW * rng.range(0.84, 1.22);
        double roll = rng.range(-0.65, 0.65);
        LeafXform xf = makeLeafXform(basePos, dir, roll);
        double fold = W * rng.range(0.16, 0.34);
        double arch = L * rng.range(0.06, 0.18);

        Vec3 p[4] = {
            xf.apply(0.0,       0.0, 0.0),
            xf.apply(0.46 * L, -W,   arch + fold),
            xf.apply(0.46 * L,  W,   arch + fold * 0.65),
            xf.apply(L,         0.0, arch * 0.45 - L * rng.range(-0.14, 0.08)),
        };
        Vec3 mainN = normalize(xf.az, {0, 0, 1});
        Vec3 fn = normalize(cross(p[1] - p[0], p[3] - p[0]) + cross(p[3] - p[0], p[2] - p[0]), mainN);
        if (dot(fn, mainN) < 0.0) fn = -fn;

        int pIdx = clampd(int(std::lround(lerpd(1.0, 12.0, clampd(tipBias01 + rng.range(-0.26, 0.26), 0.0, 1.0)))), 0, kPatchCount - 1);
        const UVRect& patch = patches[pIdx];
        bool fU = (rng.u01() > 0.5), fV = (rng.u01() > 0.5);
        const double uvc[4][2] = {{0.50, 0.90}, {0.15, 0.48}, {0.85, 0.48}, {0.50, 0.08}};
        uint32_t vb = uint32_t(out.verts.size());
        for (int i = 0; i < 4; ++i) {
            Vec3 fromSub = normalize(p[i] - subCrownCenter, {0, 0, 1});
            Vec3 n = normalize(fromSub * 0.82 + fn * 0.18, fromSub);
            float u = 0, v = 0;
            mapLeafUV(patch, uvc[i][0], uvc[i][1], fU, fV, false, u, v);
            out.verts.push_back({float(p[i].x), float(p[i].y), float(p[i].z),
                                 float(n.x), float(n.y), float(n.z), u, v, 1u});
        }
        pushLeafTri(out, vb + 0, vb + 1, vb + 3, mainN);
        pushLeafTri(out, vb + 0, vb + 3, vb + 2, mainN);
    }
    if (ranges) ranges->push_back({baseV, uint32_t(out.verts.size())});
    ++out.cardCount;
}

// 构建真实三级细枝嫩梢（LOD0 专用），使全树所有独立 3D 叶片沿连续木质骨架按黄金角螺旋着生
std::vector<TwigSpur> buildLOD0Twigs(const TreeSpec& spec, const TreeSkeleton& sk, Rng& rng,
                                     std::vector<BranchNode>& extraBarkNodes) {
    std::vector<TwigSpur> twigs;
    const Species sp = spec.species;
    const bool isElder = (spec.variant == 1);

    auto makeSpurPts = [&](Vec3 start, Vec3 dir, double totalLen, int segs, double curl, double droop, double minZ) {
        std::vector<Vec3> pts;
        pts.reserve(segs + 1);
        pts.push_back(start);
        Vec3 cur = start;
        Vec3 d = normalize(dir, {0, 0, 1});
        for (int s = 1; s <= segs; ++s) {
            double t = double(s) / segs;
            Vec3 jit{rng.range(-curl, curl), rng.range(-curl, curl), rng.range(-curl * 0.5, curl * 0.6)};
            d = normalize(d + jit + Vec3{0, 0, -droop * t}, d);
            cur += d * (totalLen / segs);
            if (cur.z < minZ) cur.z = minZ;
            pts.push_back(cur);
        }
        return pts;
    };

    if (sp == SP_Conifer) {
        // 高山冷杉：在每根轮枝左右交错伸出羽状侧枝嫩梢，形成真实云杉层叠针叶枝扇
        for (size_t i = 0; i < sk.branches.size(); ++i) {
            const auto& b = sk.branches[i];
            if (!b.isWhorl) continue;
            double bLen = polylineLength(b.pts);
            double tier01 = clampd((b.pts.front().z - 0.18) / 0.70, 0.0, 1.0);
            twigs.push_back({b.pts, b.radii, bLen, 0.55, tier01, false});

            int pairs = (tier01 < 0.55) ? 3 : (tier01 < 0.82 ? 2 : 1);
            for (int pIdx = 0; pIdx < pairs; ++pIdx) {
                double t = lerpd(0.28, 0.80, double(pIdx) / std::max(1, pairs - 1));
                Vec3 tang; Vec3 baseP = samplePts(b.pts, t, tang);
                double baseAz = std::atan2(tang.y, tang.x);
                for (int side = -1; side <= 1; side += 2) {
                    double saz = baseAz + double(side) * rng.range(0.60, 0.96);
                    double selev = lerpd(-0.10, 0.24, tier01) + rng.range(-0.08, 0.10);
                    Vec3 sDir = normalize({std::cos(saz) * std::cos(selev), std::sin(saz) * std::cos(selev), std::sin(selev)});
                    double sLen = bLen * lerpd(0.46, 0.26, t) * rng.range(0.84, 1.16);
                    auto sPts = makeSpurPts(baseP, sDir, sLen, 2, 0.12, 0.04, 0.08);
                    double r0 = std::max(0.0020, b.radii[std::min(b.radii.size() - 1, size_t(t * (b.radii.size() - 1)))] * 0.62);
                    std::vector<double> rds = {r0, r0 * 0.65, r0 * 0.35};
                    BranchNode bn; bn.pts = sPts; bn.radii = rds; bn.depth = 3; bn.isTwigTip = true;
                    extraBarkNodes.push_back(bn);
                    twigs.push_back({std::move(sPts), std::move(rds), sLen, lerpd(0.45, 0.92, t), tier01, true});
                }
            }
        }
        // 顶梢主干上段补足冷杉塔尖针叶
        if (!sk.branches.empty()) {
            const auto& trunk = sk.branches[0];
            std::vector<Vec3> topPts;
            std::vector<double> topRad;
            for (size_t k = trunk.pts.size() * 3 / 4; k < trunk.pts.size(); ++k) {
                topPts.push_back(trunk.pts[k]);
                topRad.push_back(trunk.radii[k]);
            }
            if (topPts.size() >= 2) twigs.push_back({topPts, topRad, polylineLength(topPts), 0.95, 1.0, false});
        }
        return twigs;
    }

    // 阔叶 / 樱花 / 鎏金 / 银杏 / 红枫 / 灌木：将二级枝与一级外段直接纳入着生骨架，并在其上再生三级嫩梢
    const double minLeafFloor = (sp == SP_SakuraTree) ? 0.31 : (sp == SP_MapleTree ? 0.25 : (sp == SP_GinkgoTree ? 0.25 : (sp == SP_Shrub ? 0.09 : -1.0)));
    for (size_t i = 0; i < sk.branches.size(); ++i) {
        const auto& b = sk.branches[i];
        bool isShrubTwig = (sp == SP_Shrub && b.depth >= 0);
        bool isLeafBranch = isShrubTwig || (b.depth >= 2) || (b.depth == 1 && b.isTwigTip);
        bool isOuterMain = (!isShrubTwig && b.depth == 1 && !b.isTwigTip);
        if (!isLeafBranch && !isOuterMain) continue;

        double bLen = polylineLength(b.pts);
        if (isLeafBranch) {
            double outer = clampd(std::hypot(b.pts.back().x, b.pts.back().y) * 1.45 + b.pts.back().z * 0.45, 0.0, 1.0);
            twigs.push_back({b.pts, b.radii, bLen, outer, clampd(b.pts.back().z, 0.0, 1.0), false});
        }

        // 生长真实三级细枝嫩梢（depth=3，极细 3 边圆管，仅占 ~500..750 面）
        int spurCount = 0;
        if (sp == SP_Shrub) spurCount = (b.depth == 1) ? 2 : (isElder ? 2 : 2);
        else if (sp == SP_GinkgoTree) spurCount = (b.depth == 2) ? 3 : 2;
        else if (sp == SP_MapleTree) spurCount = (b.depth == 2) ? 3 : 2;
        else if (sp == SP_SakuraTree) spurCount = (b.depth == 2) ? 3 : 2;
        else spurCount = (b.depth == 2) ? 3 : 2;

        double phi0 = rng.range(0, 2.0 * kPi);
        for (int s = 0; s < spurCount; ++s) {
            double tStart = isOuterMain ? lerpd(0.55, 0.94, (s + 0.5) / spurCount)
                                        : lerpd(0.24, 0.90, (s + 0.35) / spurCount);
            Vec3 tang; Vec3 baseP = samplePts(b.pts, tStart, tang);
            double bAz = std::atan2(tang.y, tang.x);
            double az = (spurCount == 1) ? (bAz + phi0) : (bAz + ((s % 2 == 0) ? 1.0 : -1.0) * rng.range(0.58, 1.15) + phi0 * 0.08);
            double elev = (sp == SP_MapleTree) ? rng.range(-0.04, 0.28)
                        : (sp == SP_GinkgoTree) ? rng.range(0.18, 0.64)
                        : (sp == SP_SakuraTree) ? rng.range(0.06, 0.44)
                        : (sp == SP_GoldenTree) ? rng.range(0.32, 0.80)
                        : (sp == SP_Shrub) ? rng.range(0.12, 0.68)
                        : rng.range(0.14, 0.72);
            Vec3 sDir = normalize({std::cos(az) * std::cos(elev), std::sin(az) * std::cos(elev), std::sin(elev)});
            double sLen = (sp == SP_GinkgoTree) ? rng.range(0.060, 0.110)
                        : (sp == SP_MapleTree)  ? rng.range(0.085, 0.145)
                        : (sp == SP_SakuraTree) ? rng.range(0.080, 0.140)
                        : (sp == SP_Shrub)      ? rng.range(0.090, 0.155)
                        : rng.range(0.075, 0.135);
            double droop = (sp == SP_SakuraTree || sp == SP_MapleTree) ? 0.09 : 0.03;
            auto sPts = makeSpurPts(baseP, sDir, sLen, 2, 0.22, droop, minLeafFloor);
            double thinMul = (sp == SP_SakuraTree || sp == SP_MapleTree || sp == SP_GinkgoTree) ? 0.42 : 0.50;
            double r0 = std::max(0.0016, b.radii[std::min(b.radii.size() - 1, size_t(tStart * (b.radii.size() - 1)))] * thinMul);
            std::vector<double> rds = {r0, r0 * 0.58, r0 * 0.28};
            BranchNode bn; bn.pts = sPts; bn.radii = rds; bn.depth = 3; bn.isTwigTip = true;
            extraBarkNodes.push_back(bn);
            double zBack = clampd(sPts.back().z, 0.0, 1.0);
            double outer = clampd(std::hypot(sPts.back().x, sPts.back().y) * 1.45 + zBack * 0.42, 0.0, 1.0);
            twigs.push_back({std::move(sPts), std::move(rds), sLen, outer, zBack, false});
        }
    }
    return twigs;
}

BuiltLOD buildTreeLOD(const TreeSpec& spec, const TreeSkeleton& sk, int lod) {
    BuiltLOD res;
    MeshData& md = res.mesh;
    Rng rng(spec.seed + uint64_t(lod * 7919 + 13));
    const bool isLOD0 = (lod == 0);
    const Species sp = spec.species;
    const bool isElder = (spec.variant == 1);

    // 1. 输出木质骨架（LOD0 追加真实三级细枝嫩梢，LOD1 保持轻量主干+一级枝严控 700..1,900 面）
    for (size_t i = 0; i < sk.branches.size(); ++i) {
        const auto& b = sk.branches[i];
        if (!isLOD0 && b.depth >= 2 && sp != SP_Shrub) continue;
        int radSeg = isLOD0 ? (b.depth == 0 ? 9 : b.depth == 1 ? 6 : 4)
                            : (b.depth == 0 ? 6 : (sp == SP_Conifer ? 3 : 4));
        bool buttress = (b.depth == 0 && sp != SP_Shrub);
        emitBranchTube(md, b, radSeg, buttress, spec.seed + i * 31);
    }

    if (!isLOD0) {
        // LOD1：保留饱满轻量 3D 球冠/层叠簇卡，严守 700..1,900 三角面，零 4 分体纸片风车！
        for (size_t cIdx = 0; cIdx < sk.crowns.size(); ++cIdx) {
            const auto& cr = sk.crowns[cIdx];
            const UVRect rect = cellRect(cr.cellX, cr.cellY);
            const int count = cr.cardsLOD1;
            const double sizeMul = 1.38;
            if (cr.droopingStrand) {
                for (int k = 0; k < count; ++k) {
                    double t = double(k) / std::max(1, count - 1);
                    Vec3 p = cr.center + Vec3{rng.range(-0.04, 0.04), rng.range(-0.04, 0.04), -t * 0.085};
                    emitCurvedLeafCard(md, p, cr.cardSize * rng.range(0.78, 1.06) * sizeMul,
                                       cr.cardSize * rng.range(1.02, 1.26) * sizeMul,
                                       rng.range(0, 2 * kPi), rng.range(0.85, 1.42),
                                       rng.range(-0.35, 0.35), 0.018, rect, cr.center, false, &res.cardRanges);
                }
                continue;
            }
            const bool isConifer = (sp == SP_Conifer);
            const bool isFlatPad = cr.flatLayerPad;
            for (int k = 0; k < count; ++k) {
                double u = (double(k) + 0.5) / std::max(1, count);
                double z = 1.0 - 2.0 * u;
                double rxy = std::sqrt(std::max(0.0, 1.0 - z * z));
                double phi = k * kGoldenAngle + rng.range(-0.45, 0.45) + cIdx * 0.9;
                double shell = rng.range(0.35, 1.02);
                Vec3 p{
                    cr.center.x + std::cos(phi) * rxy * cr.rx * shell,
                    cr.center.y + std::sin(phi) * rxy * cr.ry * shell,
                    cr.center.z + z * cr.rz * shell
                };
                if (sp == SP_Shrub) p.z = std::max(0.18, p.z);
                double w = cr.cardSize * rng.range(0.84, 1.24) * sizeMul;
                double h = cr.cardSize * rng.range(0.82, 1.20) * sizeMul;
                emitCurvedLeafCard(md, p, w, h, rng.range(0, 2 * kPi),
                                   (isConifer || isFlatPad) ? rng.range(-0.58, 0.58) : rng.range(-1.25, 1.25),
                                   (isConifer || isFlatPad) ? rng.range(-0.48, 0.48) : rng.range(-1.10, 1.10),
                                   ((isConifer || isFlatPad) ? 0.022 : 0.032) * (w / 0.15),
                                   rect, cr.center, false, &res.cardRanges);
            }
        }
        return res;
    }

    // 2. LOD0 核心升级：生成真实三级细枝嫩梢，并沿着连续节点按黄金角 137.5077° 一片片长出真 3D 独立叶片/花朵/针叶束！
    std::vector<BranchNode> extraTwigs;
    std::vector<TwigSpur> twigs = buildLOD0Twigs(spec, sk, rng, extraTwigs);
    for (size_t i = 0; i < extraTwigs.size(); ++i) {
        emitBranchTube(md, extraTwigs[i], 3, false, spec.seed + 5000 + i * 17);
    }

    Vec3 crownAvg{0, 0, 0};
    for (const auto& c : sk.crowns) crownAvg += c.center;
    if (!sk.crowns.empty()) crownAvg = crownAvg / double(sk.crowns.size());
    else crownAvg = {0, 0, 0.6};

    const UVRect* patches = speciesPatches(sp);
    // R7.1：大幅提升独立小叶密度并缩小单叶 28%~36%，严守全部 LOD0 <= 16,500 tris！
    int targetUnits = 1600;
    switch (sp) {
        case SP_Broadleaf:  targetUnits = isElder ? 2100 : 1780; break; // ×6 tris ≈ 12,800 / 15,500
        case SP_GoldenTree: targetUnits = isElder ? 2020 : 1720; break; // ×6 tris ≈ 12,200 / 14,300
        case SP_Shrub:      targetUnits = isElder ? 1980 : 1680; break; // ×6 tris ≈ 12,900 / 15,400
        case SP_GinkgoTree: targetUnits = isElder ? 1480 : 1320; break; // ×8 tris ≈ 14,200 / 16,350
        case SP_MapleTree:  targetUnits = isElder ? 1640 : 1420; break; // ×8 tris ≈ 13,700 / 16,250
        case SP_SakuraTree: targetUnits = isElder ? 1280 : 1100; break; // ×10 tris ≈ 13,300 / 15,900
        case SP_Conifer:    targetUnits = isElder ? 1720 : 1500; break; // ×6 tris ≈ 13,700 / 15,600
    }

    double totalLen = 0.0;
    for (const auto& tw : twigs) totalLen += std::max(0.02, tw.length);
    if (twigs.empty() || totalLen < 1e-6) return res;

    // 预分配每根细枝叶片数（按长度加权且保证每根至少 4 片，杜绝光秃枝条！）
    std::vector<int> counts(twigs.size(), 0);
    int assigned = 0;
    for (size_t i = 0; i < twigs.size(); ++i) {
        int c = std::max(4, int(std::round(double(targetUnits) * (std::max(0.02, twigs[i].length) / totalLen))));
        counts[i] = c;
        assigned += c;
    }
    // 精确微调至 targetUnits，保证三角面预算可控
    size_t cursor = 0;
    while (assigned > targetUnits && !twigs.empty()) {
        if (counts[cursor] > 4) { --counts[cursor]; --assigned; }
        cursor = (cursor + 1) % twigs.size();
    }
    while (assigned < targetUnits && !twigs.empty()) {
        ++counts[cursor]; ++assigned;
        cursor = (cursor + 1) % twigs.size();
    }

    for (size_t ti = 0; ti < twigs.size(); ++ti) {
        const auto& tw = twigs[ti];
        const int nLeaf = counts[ti];
        const double phiBase = rng.range(0.0, 2.0 * kPi);

        for (int k = 0; k < nLeaf; ++k) {
            // 沿细枝连续黄金角螺旋排布（最后几片收拢至嫩梢顶端 t≈0.98形成自然顶芽叶簇）
            double frac = (double(k) + rng.range(0.08, 0.92)) / double(nLeaf);
            double t = lerpd(0.14, 1.00, std::pow(frac, 0.88));
            Vec3 tang; Vec3 nodeP = samplePts(tw.pts, t, tang);
            double az = phiBase + double(k) * kGoldenAngle + rng.range(-0.26, 0.26);

            Vec3 bRight, bUp;
            makeBasis(tang, bRight, bUp);
            Vec3 radDir = normalize(bRight * std::cos(az) + bUp * std::sin(az));
            double twigR = tw.radii[std::min(tw.radii.size() - 1, size_t(t * (tw.radii.size() - 1)))];

            // 受光外梢与嫩枝端叶片略微偏亮偏小、内膛偏大偏深（符合植物学真实叶龄渐变）
            double outer01 = clampd(tw.outer01 * 0.65 + t * 0.25 + std::hypot(nodeP.x, nodeP.y) * 0.25, 0.0, 1.0);
            double sizeAge = lerpd(1.14, 0.78, t * 0.65 + outer01 * 0.20) * rng.range(0.84, 1.18);
            Vec3 refSub = nearestCrownRef(sk.crowns, crownAvg, nodeP);

            if (sp == SP_Conifer) {
                double bundleAz = az;
                double tipBias = clampd(t * 0.72 + tw.tier01 * 0.30, 0.0, 1.0);
                // R7.1：更紧凑密实、厚润的冷杉针叶束层次
                double lenB = lerpd(0.064, 0.042, tw.tier01) * rng.range(0.84, 1.18);
                double widB = lerpd(0.0125, 0.0085, tw.tier01) * rng.range(0.84, 1.18);
                Vec3 attach = nodeP + radDir * (twigR * 0.75);
                emit3DConiferBundle(md, attach, tang, bundleAz, lenB, widB, rng, patches, tipBias, refSub, &res.cardRanges);
                continue;
            }

            if (sp == SP_SakuraTree) {
                // R7.1：缩小单朵至 0.031，做成前后错落、内暗外亮的饱满柔圆花团（严守 z>=0.24）
                double layerMul = (k % 2 == 0) ? 0.52 : 1.08;
                double pedicelLen = rng.range(0.014, 0.058) * layerMul;
                Vec3 fDir = normalize(radDir * 0.74 + tang * rng.range(-0.18, 0.44) + Vec3{0, 0, rng.range(0.22, 0.78)});
                Vec3 fPos = nodeP + fDir * (twigR + pedicelLen);
                if (fPos.z < 0.255) fPos.z = 0.255;
                double bloomR = 0.031 * sizeAge * rng.range(0.86, 1.16);
                double cupH = bloomR * rng.range(0.10, 0.22);
                Vec3 normDir = normalize(radDir * 0.44 + normalize(fPos - refSub, {0, 0, 1}) * 0.50 +
                                         Vec3{rng.range(-0.32, 0.32), rng.range(-0.32, 0.32), rng.range(0.20, 0.76)});
                int pOuter = clampd(int(std::lround(lerpd(1.0, 13.0, clampd(outer01 * (layerMul < 0.8 ? 0.72 : 1.08) + rng.range(-0.36, 0.36), 0.0, 1.0)))), 0, kPatchCount - 1);
                int pHeart = clampd(rng.rangeInt(0, 3), 0, kPatchCount - 1);
                emit3DSakuraBlossom(md, fPos, normDir, rng.range(0, 2.0 * kPi), bloomR, cupH, rng,
                                    patches[pOuter], patches[pHeart], rng.u01() > 0.5, rng.u01() > 0.5,
                                    refSub, &res.cardRanges);
                continue;
            }

            if (sp == SP_GinkgoTree) {
                // R7.1：缩小单叶 32%（0.054 -> 0.037），内外双层错落成厚实金叶束！
                int clusterMod = k % 3;
                double layerMul = (clusterMod == 0) ? 0.48 : (clusterMod == 1 ? 0.82 : 1.16);
                Vec3 spurPos = nodeP + radDir * (twigR + rng.range(0.008, 0.048) * layerMul);
                Vec3 outDir = normalize(radDir * 0.76 + tang * rng.range(0.10, 0.58) + Vec3{0, 0, rng.range(-0.20, 0.68)});
                double fanR = 0.037 * sizeAge * rng.range(0.84, 1.18);
                double halfSpan = rng.range(0.92, 1.16);
                double cleft = rng.range(0.12, 0.24);
                double pleat = fanR * rng.range(0.05, 0.12);
                double droop = fanR * rng.range(0.02, 0.24);
                double cPos = clampd(outer01 * (clusterMod == 0 ? 0.55 : 1.02) + rng.range(-0.36, 0.34), 0.0, 1.0);
                int pIdx = clampd(int(std::lround(lerpd(0.0, 10.0, cPos))), 0, kPatchCount - 1);
                emit3DGinkgoFanLeaf(md, spurPos, outDir, rng.range(-0.46, 0.46), fanR, halfSpan, cleft, pleat, droop,
                                    rng, patches[pIdx], rng.u01() > 0.5, rng.u01() > 0.5, false, refSub, &res.cardRanges);
                continue;
            }

            if (sp == SP_MapleTree) {
                // R7.1：缩小单叶 34%（0.070 -> 0.046），内外双层叠簇杜绝巨大折纸红星悬在头顶！
                int layerMod = k % 3;
                double layerMul = (layerMod == 0) ? 0.46 : (layerMod == 1 ? 0.80 : 1.15);
                double petiole = rng.range(0.009, 0.058) * layerMul;
                Vec3 leafBase = nodeP + radDir * (twigR + petiole) + Vec3{0, 0, rng.range(-0.020, 0.028)};
                if (leafBase.z < 0.24) leafBase.z = 0.24;
                Vec3 outDir = normalize(radDir * 0.84 + tang * rng.range(0.08, 0.55) + Vec3{0, 0, rng.range(-0.28, 0.36)});
                double mapleR = 0.046 * sizeAge * rng.range(0.84, 1.18);
                double cupD = mapleR * rng.range(0.06, 0.14);
                double colorPos = clampd(outer01 * (layerMod == 0 ? 0.48 : 0.92) + rng.range(-0.42, 0.42), 0.0, 1.0);
                int pIdx = clampd(int(std::lround(colorPos * double(kPatchCount - 1))), 0, kPatchCount - 1);
                emit3DMapleLeaf(md, leafBase, outDir, rng.range(-0.36, 0.36), mapleR, cupD, rng,
                                patches[pIdx], rng.u01() > 0.5, rng.u01() > 0.5, false, refSub, &res.cardRanges);
                continue;
            }

            // 阔叶 / 鎏金圣树 / 灌木：R7.1 缩小 28%~32%，内外双层错落穹拱小叶丛，饱满厚实有层次！
            int layerMod = k % 3;
            double layerMul = (layerMod == 0) ? 0.48 : (layerMod == 1 ? 0.82 : 1.15);
            double petiole = ((sp == SP_Shrub) ? rng.range(0.006, 0.044) : rng.range(0.009, 0.060)) * layerMul;
            Vec3 leafBase = nodeP + radDir * (twigR + petiole) + Vec3{0, 0, rng.range(-0.015, 0.022)};
            if (sp == SP_Shrub && leafBase.z < 0.11) leafBase.z = 0.11;
            Vec3 outDir = normalize(radDir * 0.78 + tang * rng.range(0.12, 0.62) + Vec3{0, 0, rng.range(-0.28, 0.62)});
            double baseLen = (sp == SP_Shrub) ? 0.041 : (sp == SP_GoldenTree ? 0.050 : 0.052);
            double L = baseLen * sizeAge * rng.range(0.84, 1.18);
            double aspect = (sp == SP_Shrub) ? rng.range(0.90, 1.32) : rng.range(0.84, 1.30);
            double vFold = (sp == SP_Shrub) ? rng.range(0.08, 0.24) : rng.range(0.10, 0.28);
            double tipDroop = L * rng.range(-0.04, 0.30);
            double midArch = L * rng.range(0.06, 0.16);
            double sideBend = rng.range(-0.15, 0.15);
            double twist = rng.range(-0.18, 0.18);
            double asymL = rng.range(0.88, 1.12), asymR = rng.range(0.88, 1.12);
            double colorPos = clampd(outer01 * (layerMod == 0 ? 0.45 : 0.88) + rng.range(-0.38, 0.38), 0.0, 1.0);
            int pIdx = clampd(int(std::lround(colorPos * double(kPatchCount - 1))), 0, kPatchCount - 1);
            emit3DOvateLeaf(md, leafBase, outDir, rng.range(-0.78, 0.78), L, aspect, vFold, tipDroop, midArch,
                            sideBend, twist, asymL, asymR, patches[pIdx],
                            rng.u01() > 0.5, rng.u01() > 0.5, rng.u01() > 0.65, refSub, &res.cardRanges);
        }
    }
    return res;
}

// 共享归一化变换，同时对樱花/红枫/银杏严格把最低叶片整卡上抬至 z >= minLeafZ（不压扁单卡、零擦镜头！）
void normalizePair(BuiltLOD& lod0, BuiltLOD& lod1, Species sp, double& outScale) {
    double maxZ = 0.01;
    for (const auto& v : lod0.mesh.verts) maxZ = std::max(maxZ, double(v.z));
    for (const auto& v : lod1.mesh.verts) maxZ = std::max(maxZ, double(v.z));
    outScale = 1.0 / maxZ;

    double minLeafZ = (sp == SP_SakuraTree) ? 0.235 : (sp == SP_MapleTree || sp == SP_GinkgoTree ? 0.18 : -10.0);
    auto apply = [&](BuiltLOD& b) {
        for (auto& v : b.mesh.verts) {
            v.x = float(v.x * outScale);
            v.y = float(v.y * outScale);
            v.z = float(v.z * outScale);
            Vec3 n = normalize({v.nx, v.ny, v.nz}, {0, 0, 1});
            v.nx = float(n.x); v.ny = float(n.y); v.nz = float(n.z);
        }
        if (minLeafZ > 0.0) {
            for (const auto& range : b.cardRanges) {
                float low = 1e9f;
                for (uint32_t i = range.first; i < range.second; ++i) low = std::min(low, b.mesh.verts[i].z);
                if (low < float(minLeafZ)) {
                    float dz = float(minLeafZ) - low;
                    for (uint32_t i = range.first; i < range.second; ++i) b.mesh.verts[i].z += dz;
                }
            }
        }
    };
    apply(lod0);
    apply(lod1);
}

// =========================================================================
// 第三部分：内置透视 Z-buffer 软光栅 360° 多视角转台自审渲染器
// =========================================================================

struct ImageRGB {
    int w, h;
    std::vector<uint8_t> rgb;
    ImageRGB(int W, int H, uint8_t r = 225, uint8_t g = 236, uint8_t b = 248) : w(W), h(H), rgb(size_t(W) * size_t(H) * 3) {
        for (size_t i = 0; i < size_t(W) * size_t(H); ++i) { rgb[i * 3] = r; rgb[i * 3 + 1] = g; rgb[i * 3 + 2] = b; }
    }
    void set(int x, int y, uint8_t r, uint8_t g, uint8_t b) {
        if (x < 0 || y < 0 || x >= w || y >= h) return;
        size_t i = (size_t(y) * size_t(w) + size_t(x)) * 3;
        rgb[i] = r; rgb[i + 1] = g; rgb[i + 2] = b;
    }
};

struct AtlasRGB {
    int w = kAtlasW, h = kAtlasH;
    std::vector<RGBA> px;
    RGBA sampleNearest(double u, double v) const {
        int x = std::max(0, std::min(w - 1, int(clampd(u, 0, 1) * (w - 1))));
        int y = std::max(0, std::min(h - 1, int(clampd(v, 0, 1) * (h - 1))));
        return px[size_t(y) * size_t(w) + size_t(x)];
    }
};

void renderTreeView(ImageRGB& img, const MeshData& md, const AtlasRGB& atlas, Species sp,
                    const Vec3& eye, const Vec3& target, const Vec3& worldUp, double fovDeg,
                    int vpX, int vpY, int vpW, int vpH) {
    for (int y = 0; y < vpH; ++y) {
        double t = double(y) / std::max(1, vpH - 1);
        uint8_t bgR = uint8_t(lerpd(186, 232, t)), bgG = uint8_t(lerpd(210, 236, t)), bgB = uint8_t(lerpd(236, 224, t));
        for (int x = 0; x < vpW; ++x) img.set(vpX + x, vpY + y, bgR, bgG, bgB);
    }

    std::vector<float> zbuf(size_t(vpW) * size_t(vpH), std::numeric_limits<float>::infinity());
    Vec3 fwd = normalize(target - eye);
    Vec3 right = normalize(cross(fwd, worldUp));
    Vec3 up = normalize(cross(right, fwd));
    double tanHalf = std::tan(fovDeg * 0.5 * kPi / 180.0);
    double aspect = double(vpW) / double(vpH);
    Vec3 sunDir = normalize({-0.45, -0.58, 0.68});

    auto tintColor = [&](bool isBark, Vec3 wp) -> Vec3 {
        if (isBark) {
            if (sp == SP_SakuraTree) return {0.72, 0.56, 0.54};
            if (sp == SP_MapleTree)  return {0.70, 0.58, 0.52};
            if (sp == SP_GinkgoTree || sp == SP_GoldenTree) return {0.80, 0.68, 0.56};
            return {0.84, 0.78, 0.72};
        }
        double outer = clampd(wp.z * 0.55 + std::hypot(wp.x, wp.y) * 1.4, 0.0, 1.0);
        if (sp == SP_SakuraTree) {
            // 模拟 M_RealTree 柔桃白 <-> 初绯花心微差（拒绝生硬单色纸屑）
            double petalVar = 0.5 + 0.5 * std::sin(wp.x * 19.0 + wp.y * 23.0 + wp.z * 17.0);
            return {lerpd(0.88, 1.00, outer), lerpd(0.46, 0.74, outer * 0.7 + petalVar * 0.3), lerpd(0.60, 0.84, outer * 0.6 + petalVar * 0.4)};
        }
        if (sp == SP_GoldenTree) return {lerpd(0.95, 1.38, outer), lerpd(0.42, 0.94, outer), lerpd(0.10, 0.24, outer)};
        if (sp == SP_GinkgoTree) {
            // 对齐 M_RealTree 暖蜜金 / 鹅黄 / 嫩琥珀 / 少量初黄橄榄过渡叶，防过曝成荧光柠檬黄！
            double lv = std::sin(wp.x * 21.0 + wp.y * 17.0 - wp.z * 19.0);
            double olive = sstep(0.66, 0.94, -lv) * 0.35;
            double r = lerpd(0.82, 0.98, outer) * lerpd(1.0, 0.76, olive);
            double g = lerpd(0.62, 0.84, outer) * lerpd(1.0, 0.92, olive);
            double b = lerpd(0.28, 0.52, outer) * lerpd(1.0, 0.88, olive);
            return {r, g, b};
        }
        if (sp == SP_MapleTree)  return {lerpd(0.88, 1.06, outer), lerpd(0.80, 0.98, outer), lerpd(0.78, 0.94, outer)};
        if (sp == SP_Conifer)    return {lerpd(0.42, 0.74, outer), lerpd(0.68, 0.96, outer), lerpd(0.48, 0.72, outer)};
        return {lerpd(0.54, 0.88, outer), lerpd(0.72, 1.04, outer), lerpd(0.36, 0.58, outer)};
    };

    auto project = [&](const Vec3& p, double& sx, double& sy, double& cz) -> bool {
        Vec3 d = p - eye;
        cz = dot(d, fwd);
        if (cz <= 0.05) return false;
        double cx = dot(d, right) / (cz * tanHalf * aspect);
        double cy = dot(d, up) / (cz * tanHalf);
        sx = (cx * 0.5 + 0.5) * vpW;
        sy = (0.5 - cy * 0.5) * vpH;
        return true;
    };

    for (size_t i = 0; i + 2 < md.faces.size(); i += 3) {
        const Vertex& v0 = md.verts[md.faces[i]], &v1 = md.verts[md.faces[i + 1]], &v2 = md.verts[md.faces[i + 2]];
        double x0, y0, z0, x1, y1, z1, x2, y2, z2;
        if (!project({v0.x, v0.y, v0.z}, x0, y0, z0) || !project({v1.x, v1.y, v1.z}, x1, y1, z1) || !project({v2.x, v2.y, v2.z}, x2, y2, z2)) continue;
        double area = (x1 - x0) * (y2 - y0) - (x2 - x0) * (y1 - y0);
        if (std::abs(area) < 1e-4) continue;
        double invA = 1.0 / area;

        int minX = std::max(0, int(std::floor(std::min({x0, x1, x2}))));
        int maxX = std::min(vpW - 1, int(std::ceil(std::max({x0, x1, x2}))));
        int minY = std::max(0, int(std::floor(std::min({y0, y1, y2}))));
        int maxY = std::min(vpH - 1, int(std::ceil(std::max({y0, y1, y2}))));
        double iz0 = 1.0 / z0, iz1 = 1.0 / z1, iz2 = 1.0 / z2;
        bool isBark = (v0.flags == 0);

        for (int py = minY; py <= maxY; ++py) {
            for (int px = minX; px <= maxX; ++px) {
                double fx = px + 0.5, fy = py + 0.5;
                double w0 = ((x1 - fx) * (y2 - fy) - (x2 - fx) * (y1 - fy)) * invA;
                double w1 = ((x2 - fx) * (y0 - fy) - (x0 - fx) * (y2 - fy)) * invA;
                double w2 = 1.0 - w0 - w1;
                if (w0 < -1e-4 || w1 < -1e-4 || w2 < -1e-4) continue;
                double iz = w0 * iz0 + w1 * iz1 + w2 * iz2;
                float z = float(1.0 / iz);
                size_t bi = size_t(py) * size_t(vpW) + size_t(px);
                if (z >= zbuf[bi]) continue;

                double u = (w0 * v0.u * iz0 + w1 * v1.u * iz1 + w2 * v2.u * iz2) * z;
                double v = (w0 * v0.v * iz0 + w1 * v1.v * iz1 + w2 * v2.v * iz2) * z;
                RGBA tex = atlas.sampleNearest(u, v);
                if (!isBark && tex.a < 0.35) continue;

                Vec3 n = normalize({(w0 * v0.nx * iz0 + w1 * v1.nx * iz1 + w2 * v2.nx * iz2) * z,
                                    (w0 * v0.ny * iz0 + w1 * v1.ny * iz1 + w2 * v2.ny * iz2) * z,
                                    (w0 * v0.nz * iz0 + w1 * v1.nz * iz1 + w2 * v2.nz * iz2) * z});
                Vec3 wp{(w0 * v0.x * iz0 + w1 * v1.x * iz1 + w2 * v2.x * iz2) * z,
                        (w0 * v0.y * iz0 + w1 * v1.y * iz1 + w2 * v2.y * iz2) * z,
                        (w0 * v0.z * iz0 + w1 * v1.z * iz1 + w2 * v2.z * iz2) * z};
                Vec3 tint = tintColor(isBark, wp);
                double ndl = isBark ? std::max(0.0, dot(n, sunDir)) : (0.5 + 0.5 * dot(n, sunDir));
                double sss = isBark ? 0.0 : std::pow(clampd(dot(-fwd, sunDir), 0.0, 1.0), 2.0) * 0.25;
                double lit = 0.42 + 0.26 * (0.5 + 0.5 * n.z) + (isBark ? 0.72 : 0.65) * ndl + sss;
                zbuf[bi] = z;
                img.set(vpX + px, vpY + py, uint8_t(clampd(tex.r * tint.x * lit, 0, 1) * 255),
                        uint8_t(clampd(tex.g * tint.y * lit, 0, 1) * 255),
                        uint8_t(clampd(tex.b * tint.z * lit, 0, 1) * 255));
            }
        }
    }
}

void writePPM(const std::string& path, const ImageRGB& img) {
    std::ofstream ofs(path, std::ios::binary);
    ofs << "P6\n" << img.w << " " << img.h << "\n255\n";
    ofs.write(reinterpret_cast<const char*>(img.rgb.data()), std::streamsize(img.rgb.size()));
}

void writeRawRGBA(const std::string& path, const AtlasRGB& atlas) {
    std::vector<uint8_t> buf(size_t(atlas.w) * size_t(atlas.h) * 4);
    for (size_t i = 0; i < atlas.px.size(); ++i) {
        buf[i * 4 + 0] = uint8_t(clampd(atlas.px[i].r, 0, 1) * 255.0 + 0.5);
        buf[i * 4 + 1] = uint8_t(clampd(atlas.px[i].g, 0, 1) * 255.0 + 0.5);
        buf[i * 4 + 2] = uint8_t(clampd(atlas.px[i].b, 0, 1) * 255.0 + 0.5);
        buf[i * 4 + 3] = uint8_t(clampd(atlas.px[i].a, 0, 1) * 255.0 + 0.5);
    }
    std::ofstream ofs(path, std::ios::binary);
    ofs.write(reinterpret_cast<const char*>(buf.data()), std::streamsize(buf.size()));
}

void blitCell(AtlasRGB& dst, const Canvas& src, int qx, int qy) {
    for (int y = 0; y < kCellSize; ++y) {
        for (int x = 0; x < kCellSize; ++x) {
            dst.px[size_t(qy * kCellSize + y) * size_t(dst.w) + size_t(qx * kCellSize + x)] = src.at(x, y);
        }
    }
}

} // namespace

int main(int argc, char** argv) {
    if (argc < 4) {
        std::fprintf(stderr, "Usage: %s <out_atlas_raw_4096x2048> <out_bin> <out_dir>\n", argv[0]);
        return 1;
    }
    const std::string atlasRaw = argv[1];
    const std::string outBin = argv[2];
    const std::string outDir = argv[3];

    // 1. 构建或读取 4096×2048（4×2）植物图集：
    // 若传第 4 个参数 "--reuse-atlas"，则直接读取现有 T_RealCanopy.png 的原始 RGBA，确保零改动不破坏 Vines.bin 爬山虎 UV！
    AtlasRGB atlas;
    atlas.px.resize(size_t(atlas.w) * size_t(atlas.h));
    bool reuseAtlas = (argc >= 5 && std::string(argv[4]) == "--reuse-atlas");
    if (reuseAtlas) {
        std::ifstream ifs(atlasRaw, std::ios::binary);
        std::vector<uint8_t> buf(size_t(atlas.w) * size_t(atlas.h) * 4);
        ifs.read(reinterpret_cast<char*>(buf.data()), std::streamsize(buf.size()));
        if (!ifs) {
            std::fprintf(stderr, "Failed to read existing atlas raw RGBA: %s\n", atlasRaw.c_str());
            return 2;
        }
        for (size_t i = 0; i < atlas.px.size(); ++i) {
            atlas.px[i] = {buf[i * 4 + 0] / 255.0, buf[i * 4 + 1] / 255.0,
                           buf[i * 4 + 2] / 255.0, buf[i * 4 + 3] / 255.0};
        }
        std::printf("[Atlas] Reused existing T_RealCanopy RGBA unchanged (%dx%d)\n", atlas.w, atlas.h);
    } else {
        blitCell(atlas, makeBroadleafCluster(), 0, 0);
        blitCell(atlas, makeSakuraCluster(),    1, 0);
        blitCell(atlas, makeConiferCluster(),   2, 0);
        blitCell(atlas, makeSeamlessBark(),     3, 0);
        blitCell(atlas, makeGinkgoCluster(),    0, 1);
        blitCell(atlas, makeMapleCluster(),     1, 1);
        blitCell(atlas, makeIvyCluster(false),  2, 1);
        blitCell(atlas, makeIvyCluster(true),   3, 1);
        writeRawRGBA(atlasRaw, atlas);
    }

    // 2. 定义 14 个原型（7 树种 × 2 变体：壮年 + 古木），生成 28 Part 的 RealTrees.bin ("RTR1")
    const std::vector<TreeSpec> specs = {
        {"Broadleaf_Young",  SP_Broadleaf,  0,  101ULL,  28.0},
        {"Broadleaf_Elder",  SP_Broadleaf,  1,  202ULL,  95.0},
        {"SakuraTree_Young", SP_SakuraTree, 0,  303ULL,  26.0},
        {"SakuraTree_Elder", SP_SakuraTree, 1,  404ULL,  92.0},
        {"GoldenTree_Young", SP_GoldenTree, 0,  505ULL,  30.0},
        {"GoldenTree_Elder", SP_GoldenTree, 1,  606ULL,  98.0},
        {"Conifer_Young",    SP_Conifer,    0,  707ULL,  28.0},
        {"Conifer_Elder",    SP_Conifer,    1,  808ULL,  96.0},
        {"Shrub_Young",      SP_Shrub,      0,  909ULL,   7.0},
        {"Shrub_Elder",      SP_Shrub,      1, 1010ULL,  18.0},
        {"GinkgoTree_Young", SP_GinkgoTree, 0, 1111ULL,  30.0},
        {"GinkgoTree_Elder", SP_GinkgoTree, 1, 1212ULL, 105.0},
        {"MapleTree_Young",  SP_MapleTree,  0, 1313ULL,  25.0},
        {"MapleTree_Elder",  SP_MapleTree,  1, 1414ULL,  88.0},
    };

    std::vector<MeshData> allParts;
    allParts.reserve(specs.size() * 2);
    std::ostringstream meta;
    meta << "{\n  \"format\": \"RTR1\",\n  \"atlasSize\": [4096, 2048],\n  \"atlasLayout\": \"4x2\",\n  \"partCount\": 28,\n  \"prototypes\": [\n";

    std::vector<MeshData> elderLOD0, elderLOD1, youngLOD0;
    for (size_t i = 0; i < specs.size(); ++i) {
        const auto& sp = specs[i];
        TreeSkeleton sk = buildSkeleton(sp);
        BuiltLOD lod0 = buildTreeLOD(sp, sk, 0);
        BuiltLOD lod1 = buildTreeLOD(sp, sk, 1);
        double normScale = 1.0;
        normalizePair(lod0, lod1, sp.species, normScale);
        double baseRadNorm = sk.baseRadiusRaw * normScale;

        float minLeafZ0 = 1e9f;
        for (const auto& v : lod0.mesh.verts) if (v.flags == 1) minLeafZ0 = std::min(minLeafZ0, v.z);
        std::printf("[Tree] %s (age=%.0fyr, baseR=%.4f, minLeafZ=%.3f) | LOD0: %zu verts, %zu tris, %d cards | LOD1: %zu verts, %zu tris, %d cards\n",
                    sp.name, sp.ageYears, baseRadNorm, minLeafZ0,
                    lod0.mesh.verts.size(), lod0.mesh.faces.size() / 3, lod0.mesh.cardCount,
                    lod1.mesh.verts.size(), lod1.mesh.faces.size() / 3, lod1.mesh.cardCount);

        meta << "    {\"index\": " << i
             << ", \"name\": \"" << sp.name << "\""
             << ", \"species\": " << int(sp.species)
             << ", \"variant\": " << sp.variant
             << ", \"ageYears\": " << sp.ageYears
             << ", \"seed\": " << sp.seed
             << ", \"baseRadiusNorm\": " << std::fixed << std::setprecision(5) << baseRadNorm
             << ", \"minLeafZ\": " << std::fixed << std::setprecision(4) << minLeafZ0
             << ", \"lod0Part\": " << (i * 2)
             << ", \"lod1Part\": " << (i * 2 + 1)
             << ", \"lod0Verts\": " << lod0.mesh.verts.size()
             << ", \"lod0Tris\": " << (lod0.mesh.faces.size() / 3)
             << ", \"lod0Cards\": " << lod0.mesh.cardCount
             << ", \"lod1Verts\": " << lod1.mesh.verts.size()
             << ", \"lod1Tris\": " << (lod1.mesh.faces.size() / 3)
             << ", \"lod1Cards\": " << lod1.mesh.cardCount
             << "}" << (i + 1 < specs.size() ? "," : "") << "\n";

        if (sp.variant == 0) youngLOD0.push_back(lod0.mesh);
        else { elderLOD0.push_back(lod0.mesh); elderLOD1.push_back(lod1.mesh); }

        allParts.push_back(std::move(lod0.mesh));
        allParts.push_back(std::move(lod1.mesh));
    }
    meta << "  ]\n}\n";
    {
        std::ofstream mfs(outDir + "/RealTrees_meta.json");
        mfs << meta.str();
    }

    // 3. 写出二进制 RealTrees.bin ("RTR1", 28 Part)
    {
        std::ofstream bfs(outBin, std::ios::binary);
        bfs.write("RTR1", 4);
        uint32_t partCount = uint32_t(allParts.size());
        bfs.write(reinterpret_cast<const char*>(&partCount), 4);
        for (const auto& p : allParts) {
            uint32_t vc = uint32_t(p.verts.size());
            uint32_t ic = uint32_t(p.faces.size());
            bfs.write(reinterpret_cast<const char*>(&vc), 4);
            bfs.write(reinterpret_cast<const char*>(&ic), 4);
            bfs.write(reinterpret_cast<const char*>(p.verts.data()), std::streamsize(vc * sizeof(Vertex)));
            bfs.write(reinterpret_cast<const char*>(p.faces.data()), std::streamsize(ic * sizeof(uint32_t)));
        }
    }

    // 4. 软光栅 360° 转台多视角验收板（7 树种 × 5 视角：正视/斜视45°/正顶俯视/仰视枝干/LOD1 远景）
    const int cw = 216, ch = 176;
    ImageRGB sheet(cw * 5, ch * 7);
    const Species spList[7] = {SP_Broadleaf, SP_SakuraTree, SP_GoldenTree, SP_Conifer, SP_Shrub, SP_GinkgoTree, SP_MapleTree};
    for (int r = 0; r < 7; ++r) {
        const Species sp = spList[r];
        const double dist = (sp == SP_SakuraTree || sp == SP_MapleTree) ? 2.66
                          : (sp == SP_Shrub ? 2.68 : (sp == SP_GinkgoTree ? 2.42 : 2.18));
        const Vec3 mid{0, 0, (sp == SP_Shrub ? 0.36 : 0.48)};
        renderTreeView(sheet, elderLOD0[r], atlas, sp, {0, -dist, 0.56}, mid, {0, 0, 1}, 40, 0 * cw, r * ch, cw, ch);
        renderTreeView(sheet, elderLOD0[r], atlas, sp, {dist * 0.72, -dist * 0.72, 1.05}, mid, {0, 0, 1}, 40, 1 * cw, r * ch, cw, ch);
        renderTreeView(sheet, elderLOD0[r], atlas, sp, {0.0, -0.02, dist * 1.18}, {0, 0, 0.45}, {0, 1, 0}, 40, 2 * cw, r * ch, cw, ch);
        renderTreeView(sheet, elderLOD0[r], atlas, sp, {0.0, -dist * 0.72, 0.10}, {0, 0, 0.52}, {0, 0, 1}, 48, 3 * cw, r * ch, cw, ch);
        renderTreeView(sheet, elderLOD1[r], atlas, sp, {dist * 0.58, -dist * 0.85, 0.68}, mid, {0, 0, 1}, 40, 4 * cw, r * ch, cw, ch);
    }
    writePPM(outDir + "/turntable_raw.ppm", sheet);

    // 5. 壮年 vs 古木剪影对比板（7 树种 × 2 龄正视）
    ImageRGB ageSheet(cw * 7, ch * 2);
    for (int c = 0; c < 7; ++c) {
        const Species sp = spList[c];
        const double dist = (sp == SP_SakuraTree || sp == SP_MapleTree) ? 2.66
                          : (sp == SP_Shrub ? 2.68 : (sp == SP_GinkgoTree ? 2.42 : 2.18));
        const Vec3 mid{0, 0, (sp == SP_Shrub ? 0.36 : 0.48)};
        renderTreeView(ageSheet, youngLOD0[c], atlas, sp, {0, -dist, 0.56}, mid, {0, 0, 1}, 40, c * cw, 0, cw, ch);
        renderTreeView(ageSheet, elderLOD0[c], atlas, sp, {0, -dist, 0.56}, mid, {0, 0, 1}, 40, c * cw, ch, cw, ch);
    }
    writePPM(outDir + "/variants_raw.ppm", ageSheet);

    // 6. R7 强制 0.5m 单枝特写自审图（7 树种 × 2 级近景：左 0.5m 超近叶形/折痕/叶色，右 1.4m 单枝连续螺旋着生）
    const int ccw = 480, cch = 260;
    ImageRGB closeSheet(ccw * 2, cch * 7);
    for (int r = 0; r < 7; ++r) {
        const Species sp = spList[r];
        const MeshData& m = elderLOD0[r];
        // 挑选外中层一簇真实叶片顶点重心作为近景对焦靶心（杜绝盲拍空气）
        Vec3 bestCenter{0.22, -0.22, 0.62};
        double bestScore = -1e9;
        for (size_t vi = 0; vi < m.verts.size(); vi += 13) {
            const auto& v = m.verts[vi];
            if (v.flags != 1) continue;
            // 优先选朝 -Y 侧、中高位、外缘清晰迎光的叶片簇
            double sc = -v.y * 1.6 + v.z * 0.45 - std::abs(v.x) * 0.25;
            if (sp == SP_Shrub) sc = -v.y * 1.8 + (v.z > 0.22 && v.z < 0.65 ? 0.5 : -0.5);
            if (sc > bestScore) { bestScore = sc; bestCenter = {v.x, v.y, v.z}; }
        }
        Vec3 target = bestCenter * 0.86 + Vec3{0, 0, 0.02};
        Vec3 camDir = normalize({0.28, -0.92, 0.16});
        renderTreeView(closeSheet, m, atlas, sp, target + camDir * 0.24, target, {0, 0, 1}, 44, 0, r * cch, ccw, cch);
        renderTreeView(closeSheet, m, atlas, sp, target + camDir * 0.56, target, {0, 0, 1}, 44, ccw, r * cch, ccw, cch);
    }
    writePPM(outDir + "/closeup_raw.ppm", closeSheet);
    std::printf("DONE: %s\n", outBin.c_str());
    return 0;
}
