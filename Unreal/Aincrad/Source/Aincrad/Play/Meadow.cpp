#include "Draw.h"
#include "Plants.h"
#include "../Spatial/Climate.h"

namespace ain::play {
namespace {
using namespace dye;
using namespace ain::plants;

// 为空地局部坐标点查询大世界生态底色与气候参数，保持战斗空地与周边原野根部色调一致
uint32_t localPlantMeta(V localPos, int32_t species, double hueJitter, bool understory) {
    const V wp = localPos + origin;
    const auto h = ain::land::sampleHabitat(wp.x, wp.y);
    uint32_t hue = 5u;
    if (species == UnderstoryShrub) hue = uint32_t(2 + int(hueJitter * 3.0));
    else if (species == Broadleaf) hue = uint32_t(3 + int(hueJitter * 4.0));
    else if (species == MeadowGrass || species == Wildflower) hue = uint32_t(4 + int(hueJitter * 4.0));
    const uint32_t windExp = understory ? 2u : 4u;
    return packMeta(h.groundRGB, hue, windExp, understory);
}

void tree(Model& g, V p, double h, unsigned seed) {
    auto& part = g.w.parts.back();
    const auto first = part.tris.size();
    // A crown grows in whorls from a crooked stem. The shadow is cast by
    // the same leaves and branches that the camera sees.
    double shift = noise(seed) * pi * 2;
    auto stem = [&](double t) { return p + Z * (h * t) + radial(shift + t * 3.8) * (h * .081 * t); };
    for (int j = 0; j < 5; j++) {
        g.line(stem(.16 * j), stem(.16 * (j + 1)), h * (.037 - j * .005), h * (.032 - j * .005), shade(BarkFace, .53), 9);
        V root = p + radial(j * 1.257 + shift) * (h * .111);
        g.line(root - Z * .076, stem(.123), h * .011, h * .031, shade(BarkFace, .44), 5);
    }
    for (int i = 0; i < 11; i++) {
        double t = .31 + .043 * i;
        V d = radial(shift + i * 2.4);
        V branch = stem(t) + d * (h * (.249 - .009 * i)) + Z * (h * .076);
        V twig = branch + d * (h * .088) + Z * (h * (.076 + .102 * noise(seed + i)));
        g.line(stem(t), branch, h * .016, h * .009, shade(BarkFace, .56), 6);
        g.line(branch, twig, h * .009, h * .0021, shade(BarkFace, .59), 6);
        for (int k = 0; k < 4; k++) {
            unsigned a = seed + 23 * i + 351 * k;
            V c = twig + radial(a) * (h * .09) + Z * (h * (.097 * noise(a + 7) - .026));
            double r = h * (.092 + .061 * noise(a + 11));
            int hue = noise(a + 16) > .87 ? Leaf : Green;
            g.ball(c, {r * 1.18, r, r * .77}, shade(hue, .373 + noise(a) * .27), 7, 4, axes(a, .27));
            for (int l = 0; l < 31; l++) {
                double theta = a + l * 2.39996;
                double z = noise(a * 31 + l + 13) * 1.72 - .86;
                V n = radial(theta) * std::sqrt(1 - z * z) + Z * z;
                V u = unit(cross(n, Z)), v = cross(n, u);
                V q = c + n * (r * (.843 + .36 * noise(a * 61 + l)));
                double s = r * (.12 + .164 * noise(a * 83 + l));
                double color = shade(z > .43 ? Leaf : hue, .431 + .28 * noise(a * 31 + l) + z * .15);
                V tip = q + n * (s * .72) + v * (s * .27);
                g.tri(q - u * s, tip, q + v * s, color);
                g.tri(q + v * s, tip, q + u * (s * .76), color);
                g.tri(q + u * (s * .76), tip, q - v * (s * .9), color);
            }
        }
    }
    const uint32_t meta = localPlantMeta(p, Broadleaf, noise(seed + 91), false);
    part.plant(first, p - Z * .18, h, shift, Broadleaf, meta);

    // 同步为空地外围防风林母树递归衍生林下耐阴灌木与林下苔石，同时严格避开战斗区中心与北通道
    for (int sub = 0; sub < 2; ++sub) {
        const double ang = shift + 1.65 + sub * 2.55;
        const double rad = 1.9 + 1.8 * noise(seed + 131 + sub * 17);
        const V sp = p + radial(ang) * rad;
        if (length(flat(sp - Y * 4)) < 15.2 || (sp.y > 12. && std::abs(sp.x) < 7.2)) continue;
        const size_t sf = part.tris.size();
        const int32_t spKind = (sub == 0) ? UnderstoryShrub : ForestRock;
        const double sh = (sub == 0) ? (1.15 + .95 * noise(seed + 173)) : (.35 + .42 * noise(seed + 199));
        g.tri(sp - X * .12, sp + X * .12, sp + Z * .18, shade(sub == 0 ? Green : Rough, .52));
        part.plant(sf, sp - Z * .10, sh, ang, spKind, localPlantMeta(sp, spKind, noise(seed + sub * 41), true));
    }
}

void wildflower(Model& g, V p, double h, unsigned seed) {
    auto& part = g.w.parts.back();
    const auto first = part.tris.size();
    V d = radial(seed * 1.614), c = p + Z * h + d * (.167 * h);
    g.tri(p - d * .007, p + d * .007, c, shade(Green, .78));
    int hue = seed % 7 == 0 ? Pink : seed % 5 == 0 ? Sunflower : Petal;
    for (int i = 0; i < 5; i++) {
        V a = radial(i * 1.256637 + seed), u = cross(a, Z);
        V t = c + a * (h * .12) + Z * (.023 + .018 * std::sin(seed + i));
        g.tri(c, t + u * .021, t - u * .021, shade(hue, .77));
    }
    g.tri(c - X * .023, c + X * .021, c + Z * .028, shade(Sunflower, .92));
    // 将空地野花也登记到 Plants.bin（物种 5），从而获得统一的三维立体簇状花冠与地表根部融合
    part.plant(first, p, h, seed * 1.614, Wildflower, localPlantMeta(p, Wildflower, noise(seed + 53), false));
}

void monument(Model& g, V p, double h, int seed) {
    g.line(p - Z * .23, p + Z * (h * .59), 1.02, .756, shade(Rough, .56), 10);
    g.line(p + Z * (h * .59), p + Z * h, .753, .632, shade(Wall, .56), 10);
    for (double t : {.06, .57, .93}) {
        V q = p + Z * (h * t);
        double r = 1.14 - .31 * t;
        g.line(q, q + Z * .277, r, r, shade(Stone, .65), 10);
        g.line(q + Z * .277, q + Z * .404, r, r * .91, shade(DarkGold, .47), 10);
    }
    for (int k = 0; k < 9; k++) {
        V d = radial(k * 2 * pi / 9. + seed);
        V a = p + Z * (.17 * h) + d * .965;
        V b = p + Z * (.56 * h) + d * .788;
        g.line(a, b, .09, .061, shade(Wall, .7), 6);
    }
}
} // namespace

void scenery(Model& g) {
    using namespace dye;
    g.begin("NorthFields.Court");
    // One continuous worn track, with shallow shoulders, irregular edge
    // stones and a compacted centre. All samples share the same two banks.
    auto verge = [&](int row, double amount) {
        const double y = row * .235;
        const double lateral = .426 * std::sin(y * .43) + .223 * std::sin(y * 1.14);
        const double phase = amount < 0 ? .83 : 4.71;
        const double span = 1.32 + .13 * std::sin(y * 1.11 + phase) + .082 * std::sin(y * 2.63 + phase) + .064 * noise(row * 17 + int(phase * 71));
        return V{lateral + amount * span, y, .011 + .008 * (1. - std::abs(amount))};
    };
    for (int j = -87; j < 151; j++) {
        constexpr double bands[] = {-1., -.81, -.44, .17, .71, 1.};
        for (int i = 0; i < 5; i++) {
            const double l = bands[i], r = bands[i + 1];
            const double tone = .413 + .05 * std::sin(j * .138 + i * .44) + .014 * noise(j * 149 + i);
            g.quad(verge(j, l), verge(j, r), verge(j + 1, r), verge(j + 1, l), shade(Sand, tone));
        }
        for (int side : {-1, 1}) {
            unsigned key = unsigned(j * 31 + side * 77 + 20000);
            for (int n = 0; n < 3; ++n) {
                double size = .013 + .052 * std::pow(noise(key + 71 * n), 2.);
                V p = verge(j, side * (.74 + .48 * noise(key + 56 * n))) + Y * (.28 * noise(key + 41 * n));
                if (inPond(p)) continue;
                g.ball(p + Z * (size * .13), {size * .92, size * .68, size * .29}, shade(Rough, .29 + .24 * noise(key + n)), 5, 3, axes(4 * noise(key + n)));
            }
        }
    }
    for (int j = 0; j < 81; j++) {
        double a = j * 2 * pi / 81;
        double f = 1. + .059 * std::cos(a * 7) + .04 * std::cos(a * 11);
        auto shore = [&](double t) { return V{-5.54 + 2.61 * f * std::cos(t), 3.9 + 5.28 * f * std::sin(t), .0227}; };
        V q = shore(a);
        g.tri({-5.54, 3.9, .0227}, q, shore(a + 2 * pi / 81 + .00024), shade(Pond, .56));
        if (j % 3 == 1) {
            double r = .133 + .263 * noise(341 + j);
            V bed = q + radial(a) * .27;
            g.ball(bed, {r * 1.31, r, r * .7}, shade(Rough, .48), 7, 4, axes(a, .26));
        }
    }
    g.begin("NorthFields.Windbreak");
    for (int j = 0; j < 43; j++) {
        double a = 2 * pi * j / 43. + .031 * std::cos(j * 81.);
        V p = radial(a) * (18.94 + 12.70 * noise(j + 6)) + Y * 4;
        if (p.y > 13. && std::abs(p.x) < 6.32) continue;
        tree(g, p, 6.9 + 10. * noise(j * 6 + 27), 114 + j * 49);
    }
    for (int j = 0; j < 56; j++) {
        double a = 2 * pi * j / 56;
        double r = 41 + 13.66 * noise(144 + j);
        V d = radial(a);
        V p = d * r + Y * 3 - Z * 8.;
        if (d.y > .34 && std::abs(d.x) < .17) continue;
        double h = 7.7 + 8.75 * std::abs(std::cos(j * .371)) + 9.4 * noise(j * 71);
        double width = 3.1 + 4.8 * noise(84 + j);
        g.line(p, p + Z * (h * .71) - d * (h * .067), width * 1.21, width * .883, shade(Rough, .61), 9);
        g.line(p + Z * (h * .71) - d * (h * .067), p + Z * h - d * (h * .13), width * .883, width * .412, shade(Rough, .73), 9);
        g.ball(p + Z * (h * .96) - d * (h * .13), {width * .46, width * .52, .83}, shade(Leaf, .58), 7, 4, axes(a, .26));
    }
    g.begin("NorthFields.Ruins");
    for (int i : {-1, 1})
        for (int j = 0; j < 5; j++) {
            V p{(10.68 + 1.49 * noise(j + 5)) * i, 1.71 + j * 4.5, 0};
            double h = j == 1 || j == 4 ? 7.61 : 1.48 + 4.51 * noise(38 + i * 13 + j);
            monument(g, p, h, 8 + j);
            for (int k = 0; k < 7; k++) {
                double r = .231 + .52 * noise(j * 7 + k + 162);
                V q = p + radial(3.12 * j + 2.71 * k) * (1.31 + 1.56 * noise(k + 18));
                g.ball(q + Z * (.26 * r), {r * .92, r, r * .81}, shade(Rough, .482 + .17 * noise(k * 4 + 21)), 7, 4, axes(k, .48));
            }
        }
    for (int j = -2; j <= 2; j++) {
        V p{j * 4.3, 23., 0};
        double h = std::abs(j) == 2 ? 8.31 : 2.12 + 1.81 * noise(j + 163);
        monument(g, p, h, j);
    }
    g.begin("NorthFields.Bracken");
    // 预取一次空地中心地表底色，避免 44000 次循环重复做地形数值梯度
    const uint32_t courtGroundRGB = ain::land::groundTintRGB(origin.x, origin.y);
    // Leave the central track, the desk and dynamic construction clear.
    for (unsigned i = 0; i < 44000; i++) {
        double a = 6.2831853 * noise(97 * i + 4), r = std::sqrt(noise(i * 491 + 13)) * 20.9;
        V p = radial(a) * r + Y * 4;
        if (inPond(p) || length(p - tray) < .72 || length(flat(p - firewood)) < .54) continue;
        double trail = std::abs(p.x - .426 * std::sin(p.y * .43) - .223 * std::sin(p.y * 1.14));
        if (trail < 1.19 + noise(97 * i + 14) * .51 && noise(i * 9 + 7) > .033) continue;
        double size = (.076 + .278 * noise(i * 16 + 29)) * (.8 + .19 * std::sin(p.x * 1.82 + p.y) + .151 * std::cos(p.x - p.y * 2.44));
        if (trail < 1.42) size *= .28;
        if (i % 21 == 1 && trail > 1.59) wildflower(g, p, size * 1.18 + .097, i);
        auto& part = g.w.parts.back();
        const auto first = part.tris.size();
        for (int j = 0; j < 3; j++) {
            V u = radial(i * 7.18 + 2.39996 * j), v = cross(Z, u);
            V a0 = p + u * (size * .159);
            double spread = .053 * size;
            V mid = a0 + Z * size * .56 + u * size * .19;
            V tip = mid + Z * (size * (.251 + .235 * noise(i * 17 + j))) + u * size * .216 + X * .047;
            int h = noise(i * 113 + 181) > .78 ? Wild : Fern;
            double tone = .463 + noise(31 * i + j) * .262;
            g.quad(a0 - v * spread, a0 + v * spread, mid + v * spread, mid - v * spread, shade(h, tone * .77));
            g.tri(mid - v * spread, mid + v * spread, tip, shade(j == 1 ? Herb : h, tone + .147));
        }
        const uint32_t gHue = uint32_t(4 + int(noise(i * 29 + 7) * 3.99));
        const uint32_t gMeta = packMeta(courtGroundRGB, gHue, trail < 1.8 ? 3u : 4u, r > 15.5);
        part.plant(first, p, size, i * 7.18, MeadowGrass, gMeta);
    }

    // 在石径两缘与遗迹石柱基座缝隙额外追加低矮贴地的嫩青侵入草簇与零星野花，
    // 让“人走过的磨损路径/古老砌石”与自然草苔柔和交融；严格避开路径中心（trail >= 0.92m）保证行走净空。
    auto emitInvasionTuft = [&](V p, double size, double yaw, unsigned key, bool allowFlower) {
        if (inPond(p) || length(p - tray) < .76 || length(flat(p - firewood)) < .58) return;
        auto& part = g.w.parts.back();
        const auto first = part.tris.size();
        for (int j = 0; j < 3; ++j) {
            V u = radial(yaw + 2.39996 * j), v = cross(Z, u);
            V a0 = p + u * (size * .14);
            double spread = .058 * size;
            V mid = a0 + Z * size * .48 + u * size * .22;
            V tip = mid + Z * (size * (.20 + .16 * noise(key + j))) + u * size * .24;
            double tone = .50 + noise(key * 7 + j) * .22;
            g.quad(a0 - v * spread, a0 + v * spread, mid + v * spread, mid - v * spread, shade(Herb, tone * .80));
            g.tri(mid - v * spread, mid + v * spread, tip, shade(Herb, tone + .14));
        }
        // 使用偏湿润翡翠嫩绿（hue 0..3）与低风权（windExp=1, understory=true）体现贴石缝微生态
        const uint32_t invHue = uint32_t(key % 4u);
        part.plant(first, p, size, yaw, MeadowGrass, packMeta(courtGroundRGB, invHue, 1u, true));
        if (allowFlower && (key % 5u == 0u)) {
            wildflower(g, p + radial(yaw + 1.1) * .11, size * 1.12 + .06, key + 97u);
        }
    };

    // (1) 空地小径两侧路缘石缝（y ∈ [-16, 20]，左右错落低矮嫩草）
    for (int j = -64; j <= 80; ++j) {
        const double y = j * .45;
        const double centerX = .426 * std::sin(y * .43) + .223 * std::sin(y * 1.14);
        for (int side : {-1, 1}) {
            const unsigned key = unsigned(j * 41 + side * 89 + 50000);
            if (noise(key) < .38) continue;
            const double off = .98 + .64 * noise(key + 17); // 严格在 [0.98m, 1.62m] 石缘带内，不挡中心
            const V p{centerX + side * off, y + (noise(key + 23) - .5) * .28, .0};
            if (length(flat(p - Y * 4)) > 20.6) continue;
            emitInvasionTuft(p, .085 + .13 * noise(key + 31), noise(key + 37) * 6.2831853, key, true);
        }
    }
    // (2) 遗迹石柱基座周边砖缝侵入嫩草（保持与柱心距离 0.98..1.65m）
    for (int i : {-1, 1}) {
        for (int j = 0; j < 5; ++j) {
            const V base{(10.68 + 1.49 * noise(j + 5)) * i, 1.71 + j * 4.5, 0};
            for (int k = 0; k < 5; ++k) {
                const unsigned key = unsigned(60000 + (i + 1) * 100 + j * 17 + k);
                const double ang = k * 1.256637 + noise(key + 3) * .8;
                const double rad = .98 + .62 * noise(key + 9);
                emitInvasionTuft(base + radial(ang) * rad, .09 + .14 * noise(key + 13), ang, key, k == 0);
            }
        }
    }
}
} // namespace ain::play
