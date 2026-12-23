#pragma once
#include "People/Performance.h"
#include "Play/Plants.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

namespace ain::plants {
struct Grove {
    struct Point { float x, y, z, nx, ny, nz, u, v; };
    struct Part { std::vector<Point> points; std::vector<uint32_t> faces; };
    Part parts[10];

    // M_Grove 顶点色 Alpha 渲染模式编码（由 Dressing.inl::UploadFoliage 完整透传至 VertexColor.A）：
    // 之所以用 5 档模式而非独立材质槽，是为了保证所有植被共享单次合批渲染管线并支持真实 MSM_TwoSidedFoliage。
    static constexpr uint8_t kModeBark = 0u;        // 树干/木质树皮（保留 T_Grove 纹理，关闭 SSS）
    static constexpr uint8_t kModeEmerald = 64u;    // 苍翠古树/松柏/芦苇（提亮原图暗绿 + 翡翠 SSS）
    static constexpr uint8_t kModeFantasy = 128u;   // 樱粉花瀑/鎏金圣树（提取叶片明暗骨架 + 纯彩重染）
    static constexpr uint8_t kModeVelvet = 192u;    // 纯几何丝绒草海/四色花海/下垂花丝/浮莲（UV0.x < -0.5）
    static constexpr uint8_t kModeGlow = 255u;      // 荧光蕈与发光水晶草（呼吸微发光 + 随黄昏增强）

    bool load(const void* data, size_t n) {
        if (!data || n < 4 || std::memcmp(data, "GRV1", 4)) return false;
        const auto* p = static_cast<const unsigned char*>(data) + 4;
        n -= 4;
        Grove temp;
        for (auto& part : temp.parts) {
            uint32_t a, b;
            if (n < 8) return false;
            std::memcpy(&a, p, 4);
            std::memcpy(&b, p + 4, 4);
            p += 8;
            n -= 8;
            if (!a || !b || a > 100000 || b > 600000 || b % 3 || n < a * sizeof(Point) + b * 4) return false;
            part.points.resize(a);
            part.faces.resize(b);
            std::memcpy(part.points.data(), p, a * sizeof(Point));
            p += a * sizeof(Point);
            n -= a * sizeof(Point);
            std::memcpy(part.faces.data(), p, b * 4);
            p += b * 4;
            n -= b * 4;
            for (auto i : part.faces) if (i >= a) return false;
            for (auto q : part.points)
                if (!(std::abs(q.x) < 16 && std::abs(q.y) < 16 && std::abs(q.z) < 16 &&
                      q.u >= 0 && q.u <= 1 && q.v >= 0 && q.v <= 1 &&
                      std::abs(q.nx * q.nx + q.ny * q.ny + q.nz * q.nz - 1) < .01))
                    return false;
        }
        if (n) return false;
        *this = std::move(temp);
        return true;
    }

    // 打包归一化 sRGB 颜色与高 8 位模式/自发光通道至 0xAARRGGBB
    static uint32_t packRGBA(double r, double g, double b, uint8_t a = 0u) {
        auto ch = [](double v) -> uint32_t {
            return uint32_t(std::clamp(int(std::lround(std::clamp(v, 0.0, 1.0) * 255.0)), 0, 255));
        };
        return (uint32_t(a) << 24) | (ch(r) << 16) | (ch(g) << 8) | ch(b);
    }

    static uint32_t packRGB(double r, double g, double b) {
        return packRGBA(r, g, b, 0u);
    }

    // 确定性哈希，用于为每株植被生成互不相同的风场相位、姿态与细腻色差
    static double hash01(double s) {
        double v = std::sin(s * 127.1 + 311.7) * 43758.5453123;
        return v - std::floor(v);
    }

    // 从 meta 解析地表底色（若旧数据未填 meta，则回退至明快吉卜力阳光草地底色）
    static void decodeGround(uint32_t meta, double& gr, double& gg, double& gb) {
        uint32_t rgb = metaGroundRGB(meta);
        if (rgb == 0) rgb = 0x669c3b;
        gr = ((rgb >> 16) & 0xFFu) / 255.0;
        gg = ((rgb >> 8) & 0xFFu) / 255.0;
        gb = (rgb & 0xFFu) / 255.0;
    }

    // 吉卜力 × 梦幻仙境生态色板：整体明快清透，配合 M_Grove MSM_TwoSidedFoliage 呈现鲜活层次
    static void biomePalette(uint32_t hue, int species, double& tr, double& tg, double& tb) {
        if (species == SakuraTree) {
            // 樱粉花瀑古树：饱满温润的粉樱至蔷薇粉渐变（拒绝惨白塑料粉）
            const double t = double(hue & 3u) / 3.0;
            tr = 0.96;
            tg = 0.48 + 0.14 * t;
            tb = 0.64 + 0.12 * t;
            return;
        }
        if (species == GoldenTree) {
            // 鎏金圣树：沉稳雍容的秋枫琥珀至暖流金（拒绝刺眼荧光柠檬黄）
            const double t = double(hue & 3u) / 3.0;
            tr = 0.95;
            tg = 0.50 + 0.16 * (1.0 - t);
            tb = 0.12 + 0.08 * (1.0 - t);
            return;
        }
        if (species == GinkgoTree) {
            // 纯金银杏：明朗灿烂的扇叶纯金黄（回退 Grove.bin 时使用）
            const double t = double(hue & 3u) / 3.0;
            tr = 0.98;
            tg = 0.74 + 0.12 * t;
            tb = 0.14 + 0.08 * t;
            return;
        }
        if (species == MapleTree) {
            // 绯红/朱红/橙红/琥珀鸡爪槭枫树（回退 Grove.bin 时使用）
            const double t = double(hue & 3u) / 3.0;
            tr = 0.92 + 0.06 * t;
            tg = 0.22 + 0.34 * t;
            tb = 0.12 + 0.06 * t;
            return;
        }
        if (species == WetlandReed) {
            const double t = double(hue & 3u) / 3.0;
            tr = 0.42 + 0.14 * t;
            tg = 0.58 + 0.08 * (1.0 - t);
            tb = 0.22 + 0.06 * (1.0 - t);
            return;
        }
        if (species == UnderstoryShrub && hue >= 12u) {
            // 开花灌丛（浮空岛缘与林缘点缀）：温润柔粉樱灌木与暖金灌丛
            const bool goldShrub = (hue & 1u) != 0u;
            tr = goldShrub ? 0.94 : 0.94;
            tg = goldShrub ? 0.62 : 0.48;
            tb = goldShrub ? 0.18 : 0.64;
            return;
        }
        if (hue <= 3) {
            // 湿润迎风谷地 / 溪岸湖湾：浓郁翡翠森林绿
            const double t = hue / 3.0;
            tr = 0.34 + 0.08 * t;
            tg = 0.64 + 0.08 * (1.0 - t);
            tb = 0.24 + 0.06 * t;
        } else if (hue <= 7) {
            // 阳光缓坡草甸 / 混交阔叶：沉稳明快的吉卜力草绿
            const double t = (hue - 4) / 3.0;
            tr = 0.42 + 0.08 * t;
            tg = 0.66 + 0.05 * (1.0 - t);
            tb = 0.22 + 0.04 * (1.0 - t);
        } else if (hue <= 11) {
            // 背风阳坡 / 金绿草坡：温润阳光橄榄金绿
            const double t = (hue - 8) / 3.0;
            tr = 0.54 + 0.10 * t;
            tg = 0.64 - 0.02 * t;
            tb = 0.20 - 0.03 * t;
        } else {
            // 高山松柏：深邃苍劲的松青翡翠绿（彻底告别 R1 荧光薄荷糖色）
            const double t = (hue - 12) / 3.0;
            tr = 0.26 + 0.06 * (1.0 - t);
            tg = 0.52 + 0.08 * (1.0 - t);
            tb = 0.30 + 0.06 * t;
        }
    }

    // ------------------------------------------------------------------
    // 1. 挂载 M_Grove 的全部梦幻植物（物种 0..5, 7..10）统一构建入口
    //    - 乔木（苍翠古树/松柏/樱粉花瀑/鎏金圣树）采用 Grove.bin 高模 + 拱廊倾斜 + 樱粉垂丝；
    //    - 草甸（MeadowGrass）彻底摒弃旧版暗黑刺团贴片，改用纯几何柔美弧弯 3D 丝绒草丛；
    //    - 花海（Wildflower）升级为四色梦幻花海簇，接入 M_Grove 享受次表面透光与行进草浪；
    //    - 水岸（WetlandReed / WaterLily）融合丰茂芦苇与浮水莲叶睡莲；
    //    - 秘境（GlowFlora）生成林下幽蓝/翡翠/暖金微发光荧光蕈与发光水晶草。
    // ------------------------------------------------------------------
    void add(ain::people::Mesh& mesh, int species, ain::V position, double h, double yaw,
             bool detailed, uint32_t meta = 0) const {
        if (species == ForestRock || species < Broadleaf || species >= SpeciesCount || !(h > 0)) return;

        const uint32_t hue = meta ? metaBiomeHue(meta) : (species == Conifer ? 13u : 5u);
        const uint32_t windExp = meta ? metaWindExposure(meta) : (species == UnderstoryShrub ? 2u : 4u);
        const bool flagBit = meta ? metaUnderstory(meta) : false;
        double gr = 0, gg = 0, gb = 0;
        decodeGround(meta, gr, gg, gb);

        const double seed = position.x * 0.37 + position.y * 0.53 + yaw * 1.91;
        const float exposure = 0.56f + 0.11f * float(windExp);
        const float phase = 0.01f + 0.98f * float(hash01(seed + 9.1));

        // 路由纯几何次世代梦幻植被（彻底消除稀疏暗刺团，全员享 MSM_TwoSidedFoliage 与风场）
        if (species == MeadowGrass) {
            addVelvetGrass(mesh, position, h, yaw, detailed, gr, gg, gb, hue, exposure, phase, flagBit, seed);
            return;
        }
        if (species == Wildflower) {
            addFlowerSea(mesh, position, h, yaw, detailed, gr, gg, gb, hue, exposure, phase, flagBit, seed);
            return;
        }
        if (species == WaterLily) {
            addWaterLily(mesh, position, h, yaw, detailed, hue, phase, seed);
            return;
        }
        if (species == GlowFlora) {
            addGlowFlora(mesh, position, h, yaw, detailed, hue, phase, seed);
            return;
        }

        // 乔木 / 灌丛 / 芦苇（使用 Grove.bin 骨架 + 奇幻材质重染 + 垂丝花瀑扩展）
        double tr = 1, tg = 1, tb = 1;
        biomePalette(hue, species, tr, tg, tb);
        const double indiv = 0.94 + 0.12 * hash01(seed + 1.3);
        const double warmShift = (hash01(seed + 4.7) - 0.5) * 0.08;
        tr = std::clamp(tr * indiv + warmShift, 0.0, 1.0);
        tg = std::clamp(tg * indiv + warmShift * 0.35, 0.0, 1.0);
        tb = std::clamp(tb * indiv - warmShift * 0.45, 0.0, 1.0);

        const bool isTree = (species == Broadleaf || species == Conifer || species == SakuraTree ||
                             species == GoldenTree || species == GinkgoTree || species == MapleTree);
        const bool isArchTree = isTree && flagBit; // 乔木的 flagBit 标记为沿青石古道/拱桥的浪漫拱廊树
        const bool isUnderstory = !isTree && flagBit;
        if (isUnderstory) {
            tr *= 0.90;
            tg *= 0.93;
            tb *= 0.95;
        }

        // 对应风场层级：Sakura/Golden/Ginkgo/Maple/Broadleaf -> Tier 0, Conifer -> Tier 1, Shrub -> 3, Reed -> 4
        const int windTier = (species == Conifer) ? 1
                           : (species == UnderstoryShrub) ? 3
                           : (species == WetlandReed) ? 4 : 0;
        const float windTierPhase = float(windTier) + phase;
        const uint8_t foliageMode = (species == SakuraTree || species == GoldenTree ||
                                     species == GinkgoTree || species == MapleTree) ? kModeFantasy : kModeEmerald;

        // 主太阳方向（与晨曦/正午向阳坡一致），驱动树冠外亮内暖立体明暗层次
        const V sunDir = unit({-0.44, -0.62, 0.65});

        auto emitPart = [&](int partIdx, V offset, double subScale, double subYaw,
                            double scaleX, double scaleY, double scaleZ, double zSink,
                            double leanAmt, double leanYaw, uint8_t overrideMode) {
            const auto& part = parts[partIdx];
            const auto start = uint32_t(mesh.vertices.size());
            const double c = std::cos(subYaw), s = std::sin(subYaw);
            const double lx = std::cos(leanYaw) * leanAmt;
            const double ly = std::sin(leanYaw) * leanAmt;
            const bool isBillboard = (partIdx == 1 || partIdx == 3);

            for (const auto& q : part.points) {
                const double z01 = std::clamp(double(q.z), 0.0, 1.0);
                // 拱廊树上半冠优雅弯向古道中线形成浪漫穹顶，同时树根保持稳固不侵占路面
                const double bend = z01 * z01;
                const double qx = q.x * scaleX;
                const double qy = q.y * scaleY;
                const double qz = (q.z - zSink) * scaleZ;

                V point{c * qx - s * qy + lx * bend, s * qx + c * qy + ly * bend, qz};
                V rawNormal = unit({c * (q.nx / scaleX) - s * (q.ny / scaleY),
                                    s * (q.nx / scaleX) + c * (q.ny / scaleY),
                                    q.nz / scaleZ});

                // 半球柔化法线：让双面林冠在背光与侧光下均匀承接天光、SSS 与 Lumen 反弹，杜绝黑炭剪影
                V normal = rawNormal;
                if (isBillboard) {
                    normal = unit(V{point.x * 0.42, point.y * 0.42, 0.94} + rawNormal * 0.18);
                } else if (isTree || species == UnderstoryShrub) {
                    V crownDir = unit(V{point.x, point.y, std::max(0.22, z01 - 0.30) * 1.15});
                    normal = unit(rawNormal * 0.34 + crownDir * 0.40 + V{0, 0, 0.62});
                } else {
                    normal = unit(rawNormal * 0.25 + V{0, 0, 0.96});
                }

                // 严格排除公告牌（Part 1/3）：R1 针叶公告牌边缘 UV 恰好落在 u=0.500 导致误标树皮！
                const bool isBark = isTree && !isBillboard && (q.u >= 0.49f && q.u <= 0.76f && q.v >= 0.74f);
                uint8_t mode = isBark ? kModeBark : overrideMode;
                double cr = 1.0, cg = 1.0, cb = 1.0;

                // 树干法线必须保持真实柱面外法线 rawNormal！
                // 为什么 R1 树干出现刺眼黑褐三角棋盘花脸：
                // 此前把 {0,0,0.62} 与 crownDir 混入了树皮法线，导致 Part 0 中 1,318 个树干三角面与
                // 几何法线反号；UploadFoliage 依据法线翻转绕序后，双面材质 TwoSidedSign 把相邻三角面
                // 的着色法线随机反向，造成明暗棋盘条块。此处对树皮彻底保留纯净外法线。
                if (isBark) {
                    normal = rawNormal;
                    double br = (species == SakuraTree) ? 0.68 : (species == GoldenTree ? 0.74 : 0.84);
                    double bg = (species == SakuraTree) ? 0.52 : (species == GoldenTree ? 0.58 : 0.78);
                    double bb = (species == SakuraTree) ? 0.50 : (species == GoldenTree ? 0.44 : 0.68);
                    const double trunkShade = 0.86 + 0.18 * z01;
                    cr = br * trunkShade;
                    cg = bg * trunkShade;
                    cb = bb * trunkShade;
                    if (z01 < 0.24) {
                        const double wRoot = std::pow(1.0 - z01 / 0.24, 1.35) * 0.48;
                        cr = cr * (1.0 - wRoot) + gr * 0.82 * wRoot;
                        cg = cg * (1.0 - wRoot) + gg * 0.86 * wRoot;
                        cb = cb * (1.0 - wRoot) + gb * 0.78 * wRoot;
                    }
                } else {
                    const double radial = std::hypot(double(q.x), double(q.y));
                    const double outer = std::clamp(z01 * 0.62 + radial * 1.18, 0.0, 1.0);
                    const double sunDot = std::clamp(dot(normal, sunDir) * 0.5 + 0.5, 0.0, 1.0);

                    if (species == SakuraTree) {
                        // 樱粉花瀑：内冠浓郁蔷薇樱红、外冠温柔蜜桃樱粉（严控亮度避免洗白成纸）
                        const double rIn = 0.74, gIn = 0.24, bIn = 0.44;
                        const double rOut = 0.96, gOut = 0.60, bOut = 0.74;
                        const double tMix = std::clamp(outer * 0.68 + sunDot * 0.34, 0.0, 1.0);
                        cr = rIn + (rOut - rIn) * tMix;
                        cg = gIn + (gOut - gIn) * tMix;
                        cb = bIn + (bOut - bIn) * tMix;
                    } else if (species == GoldenTree) {
                        // 鎏金圣树：内冠深沉琥珀枫橙、外冠暖金秋叶（拒绝荧光黄）
                        const double rIn = 0.72, gIn = 0.24, bIn = 0.06;
                        const double rOut = 0.96, gOut = 0.68, bOut = 0.18;
                        const double tMix = std::clamp(outer * 0.68 + sunDot * 0.34, 0.0, 1.0);
                        cr = rIn + (rOut - rIn) * tMix;
                        cg = gIn + (gOut - gIn) * tMix;
                        cb = bIn + (bOut - bIn) * tMix;
                    } else if (species == GinkgoTree) {
                        const double rIn = 0.80, gIn = 0.56, bIn = 0.08;
                        const double rOut = 1.00, gOut = 0.84, bOut = 0.20;
                        const double tMix = std::clamp(outer * 0.68 + sunDot * 0.34, 0.0, 1.0);
                        cr = rIn + (rOut - rIn) * tMix;
                        cg = gIn + (gOut - gIn) * tMix;
                        cb = bIn + (bOut - bIn) * tMix;
                    } else if (species == MapleTree) {
                        const double rIn = 0.68, gIn = 0.12, bIn = 0.08;
                        const double rOut = 0.96, gOut = 0.44, bOut = 0.14;
                        const double tMix = std::clamp(outer * 0.68 + sunDot * 0.34, 0.0, 1.0);
                        cr = rIn + (rOut - rIn) * tMix;
                        cg = gIn + (gOut - gIn) * tMix;
                        cb = bIn + (bOut - bIn) * tMix;
                    } else {
                        // 拉开树冠内外明暗 AO 对比（0.58..1.02），让苍翠古树与松柏拥有饱满立体体积感
                        const double crownAO = isTree ? (0.58 + 0.44 * outer) : (0.76 + 0.28 * z01);
                        const double sunBright = 0.86 + 0.26 * sunDot;
                        cr = tr * crownAO * sunBright + (sunDot - 0.5) * 0.06;
                        cg = tg * crownAO * sunBright + (sunDot - 0.5) * 0.06;
                        cb = tb * crownAO * sunBright - (sunDot - 0.5) * 0.03;
                    }

                    // 灌木与芦苇根部融合地表色，无缝扎根地面
                    const double rootBand = (species == WetlandReed) ? 0.38 : 0.20;
                    if (!isTree && z01 < rootBand) {
                        const double tRoot = 1.0 - z01 / rootBand;
                        const double wRoot = std::pow(tRoot, 1.30) * 0.56;
                        cr = cr * (1.0 - wRoot) + gr * wRoot;
                        cg = cg * (1.0 - wRoot) + gg * wRoot;
                        cb = cb * (1.0 - wRoot) + gb * wRoot;
                    }
                }

                // 分级风动权重（写入 UV1.x）：根部 z01 <= 0.04 严格为 0 锁死地表零滑移
                float windWeight = 0.f;
                const double zLift = std::max(0.0, z01 - 0.04) / 0.96;
                if (zLift > 0.0) {
                    if (isTree) {
                        const double outerBoost = isBark ? 0.40 : (0.92 + 0.52 * std::min(1.0, std::hypot(double(q.x), double(q.y)) * 2.2));
                        windWeight = float(std::pow(zLift, 1.55) * outerBoost * exposure);
                    } else if (species == UnderstoryShrub) {
                        windWeight = float(std::pow(zLift, 1.40) * 0.92 * exposure);
                    } else {
                        windWeight = float(std::pow(zLift, 1.25) * 1.20 * exposure);
                    }
                    windWeight = std::clamp(windWeight, 0.f, 1.5f);
                }

                mesh.add({position + offset + point * (h * subScale), normal, q.u, q.v,
                          packRGBA(cr, cg, cb, mode), windWeight, windTierPhase});
            }
            for (auto i : part.faces) mesh.indices.push_back(start + i);
        };

        if (species == Broadleaf || species == SakuraTree || species == GoldenTree ||
            species == GinkgoTree || species == MapleTree) {
            const double archW = isArchTree ? 1.24 : 1.0;
            const double sx = (0.98 + 0.24 * hash01(seed + 2.1)) * archW;
            const double sy = (0.98 + 0.24 * hash01(seed + 5.7)) * archW;
            // 拱廊树沿 yaw 方向优雅微倾（0.18*h），左右对望在青石古道高空形成浪漫花冠穹顶
            const double lean = isArchTree ? 0.20 : 0.03;
            emitPart(detailed ? 0 : 1, {}, 1.0, yaw, sx, sy, 1.0, 0.0, lean, yaw, foliageMode);

            // 移除 R3/R4 的 2.7m 大号平直垂枝面片（在 dream_materialize 高空俯瞰中显露硬切矩形/大三角穿帮），
            // 直接保留 Grove.bin Part 0 原生 5,065 面柔美镂空树冠，保证樱粉与鎏金古树与阔叶古树同样通透灵动。
            (void)isArchTree;
        } else if (species == Conifer) {
            const double sx = 0.94 + 0.22 * hash01(seed + 3.1);
            emitPart(detailed ? 2 : 3, {}, 1.0, yaw, sx, sx, 1.06, 0.0, 0.0, yaw, kModeEmerald);
        } else if (species == UnderstoryShrub) {
            // 林下/林缘丰满灌丛：偶发樱粉/金黄开花灌木变体（hue>=12），增加林缘诗意
            const uint8_t shrubMode = (hue >= 12u) ? kModeFantasy : kModeEmerald;
            const double sx = 1.76 + 0.36 * hash01(seed + 6.3);
            const double sy = 1.46 + 0.32 * hash01(seed + 8.4);
            emitPart(detailed ? 0 : 1, {}, 1.0, yaw, sx, sy, 1.44, 0.38, 0.0, yaw, shrubMode);
            if (detailed && h > 1.20) {
                const double a2 = yaw + 1.85;
                emitPart(1, {std::cos(a2) * h * 0.24, std::sin(a2) * h * 0.24, -0.04},
                         0.82, yaw + 2.15, 1.48, 1.38, 1.24, 0.34, 0.0, yaw, shrubMode);
            }
        } else if (species == WetlandReed) {
            // 水岸与溪边芦苇：融合多束高挑带穗芦苇，随水岸清风成片弯折
            const int primary = (hash01(seed + 2.9) > 0.28) ? 9 : (hash01(seed + 7.2) > 0.5 ? 5 : 7);
            emitPart(primary, {}, 1.0, yaw, 0.90, 0.90, 1.18, 0.02, 0.11, yaw + 0.6, kModeEmerald);
            if (detailed) {
                for (int b = 0; b < 2; ++b) {
                    const double ang = yaw + 2.094 * (b + 1) + 0.45 * hash01(seed + b * 3.7);
                    const double dist = h * (0.14 + 0.09 * hash01(seed + b * 6.1));
                    const int subPart = (b == 0) ? 7 : 9;
                    emitPart(subPart, {std::cos(ang) * dist, std::sin(ang) * dist, -0.02},
                             0.82 + 0.22 * hash01(seed + b * 9.3), ang + 1.2,
                             0.92, 0.92, 1.10, 0.02, 0.15, ang + 0.5, kModeEmerald);
                }
            }
        }
    }

    // ------------------------------------------------------------------
    // 2. 挂载 M_Land 的不透明林下苔石（物种 6 = ForestRock）
    //    顶点高 8 位严格置 0，确保 UploadOpaque 清零 Alpha，绝不触发 M_Land 自发光。
    // ------------------------------------------------------------------
    void addOpaque(ain::people::Mesh& mesh, int species, ain::V position, double h, double yaw,
                   bool detailed, uint32_t meta = 0) const {
        if (species != ForestRock || !(h > 0)) return;
        double gr = 0, gg = 0, gb = 0;
        decodeGround(meta, gr, gg, gb);
        const bool understory = meta ? metaUnderstory(meta) : false;
        const double seed = position.x * 0.41 + position.y * 0.67 + yaw * 2.13;

        const int sides = detailed ? 7 : 5;
        const double rx = h * (0.96 + 0.54 * hash01(seed + 1.7));
        const double ry = h * (0.64 + 0.42 * hash01(seed + 3.9));
        const double rz = h * (0.36 + 0.24 * hash01(seed + 6.1));
        const double cYaw = std::cos(yaw), sYaw = std::sin(yaw);
        auto localToWorld = [&](V lp) {
            return position + V{cYaw * lp.x - sYaw * lp.y, sYaw * lp.x + cYaw * lp.y, lp.z};
        };

        std::vector<V> ringBot(sides), ringMid(sides), ringTop(sides);
        for (int i = 0; i < sides; ++i) {
            const double a = i * (2.0 * ain::pi / sides) + (hash01(seed + i * 5.3) - 0.5) * 0.38;
            const double radJ = 0.64 + 0.58 * hash01(seed + i * 11.7);
            const double ca = std::cos(a), sa = std::sin(a);
            ringBot[i] = localToWorld({ca * rx * radJ * 1.18, sa * ry * radJ * 1.18, -rz * 0.44});
            ringMid[i] = localToWorld({ca * rx * radJ, sa * ry * radJ, rz * (0.28 + 0.26 * hash01(seed + i * 17.1))});
            ringTop[i] = localToWorld({ca * rx * radJ * 0.52 + rx * 0.14, sa * ry * radJ * 0.48 - ry * 0.08,
                                       rz * (0.64 + 0.30 * hash01(seed + i * 23.3))});
        }
        const V apex = localToWorld({rx * 0.16, -ry * 0.10, rz * 0.94});

        const double dark = understory ? 0.82 : 0.94;
        const uint32_t baseCol = packRGB((0.21 * 0.58 + gr * 0.42) * dark,
                                         (0.23 * 0.58 + gg * 0.42) * dark,
                                         (0.20 * 0.58 + gb * 0.42) * dark);
        const uint32_t sideCol = packRGB(0.26 * dark, 0.27 * dark, 0.26 * dark);
        const uint32_t mossTopCol = packRGB((0.23 * 0.52 + gr * 0.48) * dark,
                                            (0.30 * 0.46 + gg * 0.54) * dark,
                                            (0.21 * 0.52 + gb * 0.48) * dark);

        auto addRockTri = [&](V a, V b, V c, uint32_t ca, uint32_t cb, uint32_t cc) {
            V n = unit(cross(b - a, c - a));
            if (length(n) < 0.5) return;
            auto uvOf = [&](V p) {
                return std::pair<double, double>{(p.x + p.z * 0.5) * 0.45, (p.y + p.z * 0.5) * 0.45};
            };
            auto [ua, va] = uvOf(a);
            auto [ub, vb] = uvOf(b);
            auto [uc, vc] = uvOf(c);
            uint32_t i0 = mesh.add({a, n, ua, va, ca, 4.f, 0.90f});
            uint32_t i1 = mesh.add({b, n, ub, vb, cb, 4.f, 0.90f});
            uint32_t i2 = mesh.add({c, n, uc, vc, cc, 4.f, 0.90f});
            mesh.tri(i0, i1, i2);
        };

        for (int i = 0; i < sides; ++i) {
            const int j = (i + 1) % sides;
            addRockTri(ringBot[i], ringBot[j], ringMid[j], baseCol, baseCol, sideCol);
            addRockTri(ringBot[i], ringMid[j], ringMid[i], baseCol, sideCol, sideCol);
            addRockTri(ringMid[i], ringMid[j], ringTop[j], sideCol, sideCol, mossTopCol);
            addRockTri(ringMid[i], ringTop[j], ringTop[i], sideCol, mossTopCol, mossTopCol);
            addRockTri(ringTop[i], ringTop[j], apex, mossTopCol, mossTopCol, mossTopCol);
        }
    }

private:
    // ------------------------------------------------------------------
    // 漫山遍野的柔美丰茂丝绒草海（彻底干掉黑刺团！）
    // 每簇由 4~8 片宽柔弧弯 3D 草叶交错构成：
    // - 法线统一偏向天空（彻底消除背光暗面与小黑刺）；
    // - 根部平滑承接地表暖绿，中段明快翡翠草绿，叶梢透出阳光嫩金绿；
    // - UV0.x < -0.5 绕过旧图集稀疏锯齿，享 MSM_TwoSidedFoliage 与 Tier 2 行进草浪！
    // ------------------------------------------------------------------
    static void addVelvetGrass(ain::people::Mesh& mesh, V position, double h, double yaw,
                               bool detailed, double gr, double gg, double gb,
                               uint32_t hue, float exposure, float phase, bool understory, double seed) {
        const int blades = detailed ? 8 : 4;
        const float tierPhase = 2.0f + phase; // Tier 2 行进草浪

        // 沉稳温润的吉卜力草原丝绒色彩（与 Broadleaf/M_Land 物理线性反照率 0.04~0.20 对齐，杜绝荧光黄绿）：
        double midR = 0.24, midG = 0.41, midB = 0.14;
        double tipR = 0.38, tipG = 0.52, tipB = 0.20;
        if (hue <= 3u) {
            // 溪谷湿岸：浓郁翡翠青草
            midR = 0.18; midG = 0.40; midB = 0.17;
            tipR = 0.30; tipG = 0.52; tipB = 0.22;
        } else if (hue >= 8u) {
            // 阳坡暖草甸：温润阳光金绿草海
            midR = 0.30; midG = 0.43; midB = 0.15;
            tipR = 0.44; tipG = 0.54; tipB = 0.22;
        }
        if (understory) {
            midR *= 0.80; midG *= 0.85; midB *= 0.86;
            tipR *= 0.80; tipG *= 0.85; tipB *= 0.86;
        }
        const double jitter = 0.94 + 0.12 * hash01(seed + 1.9);
        const uint32_t colRoot = packRGBA(std::min(1.0, gr * 0.68), std::min(1.0, gg * 0.72), std::min(1.0, gb * 0.64), kModeVelvet);
        const uint32_t colMid = packRGBA(midR * jitter, midG * jitter, midB * jitter, kModeVelvet);
        const uint32_t colTip = packRGBA(tipR * jitter, tipG * jitter, tipB * jitter, kModeVelvet);

        // 展宽半径使草丛连片成毯，绝不稀疏成孤立点
        const double tuftSpan = h * (detailed ? 0.68 : 0.82);

        for (int b = 0; b < blades; ++b) {
            const double ang = yaw + b * (2.0 * ain::pi / blades) + (hash01(seed + b * 4.3) - 0.5) * 0.52;
            const double ca = std::cos(ang), sa = std::sin(ang);
            const V out{ca, sa, 0.0};
            const V side{-sa, ca, 0.0};

            const double offR = tuftSpan * (0.14 + 0.76 * hash01(seed + b * 7.1));
            const double bh = h * (0.76 + 0.42 * hash01(seed + b * 11.3));
            const double bw = std::clamp(bh * (detailed ? 0.145 : 0.20), 0.045, 0.13);
            const double arch = bh * (0.48 + 0.34 * hash01(seed + b * 13.7));

            const V base = position + out * offR - V{0, 0, 0.02};
            const V mid = base + out * (arch * 0.38) + V{0, 0, bh * 0.58};
            const V tip = base + out * arch + V{0, 0, bh * 0.96};

            // 统一偏向天空的柔化法线，让阳光丝滑铺过整片草坡，彻底告别黑点与生硬折线
            const V nBase = unit(V{out.x * 0.12, out.y * 0.12, 0.99});
            const V nMid = unit(V{out.x * 0.22, out.y * 0.22, 0.97});
            const V nTip = unit(V{out.x * 0.32, out.y * 0.32, 0.94});

            const float wMid = std::clamp(0.46f * exposure, 0.f, 1.4f);
            const float wTip = std::clamp(1.18f * exposure, 0.f, 1.5f);

            uint32_t i0 = mesh.add({base - side * bw, nBase, -1.9, 0.0, colRoot, 0.f, tierPhase});
            uint32_t i1 = mesh.add({base + side * bw, nBase, -1.1, 0.0, colRoot, 0.f, tierPhase});
            uint32_t i2 = mesh.add({mid - side * (bw * 0.62), nMid, -1.9, 0.55, colMid, wMid, tierPhase});
            uint32_t i3 = mesh.add({mid + side * (bw * 0.62), nMid, -1.1, 0.55, colMid, wMid, tierPhase});
            uint32_t i4 = mesh.add({tip, nTip, -1.5, 1.0, colTip, wTip, tierPhase});
            mesh.quad(i0, i1, i3, i2);
            mesh.tri(i2, i3, i4);
        }
    }

    // ------------------------------------------------------------------
    // 成片梦幻四色花海簇（薰衣草紫 / 樱粉波斯菊 / 金盏黄 / 星辰蓝）
    // 挂 M_Grove 纯几何通道（UV0.x < -0.5），同步随草原风浪摇曳并透出柔和花瓣次表面光！
    // ------------------------------------------------------------------
    static void addFlowerSea(ain::people::Mesh& mesh, V position, double h, double yaw,
                             bool detailed, double gr, double gg, double gb,
                             uint32_t hue, float exposure, float phase, bool understory, double seed) {
        const float tierPhase = 2.0f + phase; // 与草甸同步行进风浪
        const int colorGroup = int(hue & 3u); // 0=薰衣草紫, 1=樱粉, 2=金盏黄, 3=星辰蓝

        double pr = 0.98, pg = 0.62, pb = 0.80;
        double tr = 1.00, tg = 0.88, tb = 0.95;
        double cr = 1.00, cg = 0.84, cb = 0.30;
        if (colorGroup == 0) {
            // 浓郁薰衣草紫花海
            pr = 0.48; pg = 0.26; pb = 0.80;
            tr = 0.70; tg = 0.52; tb = 0.92;
            cr = 0.88; cg = 0.78; cb = 0.96;
        } else if (colorGroup == 1) {
            // 温润樱粉波斯菊花海
            pr = 0.88; pg = 0.32; pb = 0.54;
            tr = 0.96; tg = 0.62; tb = 0.76;
            cr = 0.94; cg = 0.74; cb = 0.22;
        } else if (colorGroup == 2) {
            // 沉稳金盏黄花海
            pr = 0.92; pg = 0.54; pb = 0.08;
            tr = 0.96; tg = 0.78; tb = 0.28;
            cr = 0.82; cg = 0.34; cb = 0.06;
        } else {
            // 宝石星辰蓝矢车菊花海
            pr = 0.20; pg = 0.44; pb = 0.86;
            tr = 0.48; tg = 0.72; tb = 0.96;
            cr = 0.90; cg = 0.92; cb = 0.98;
        }

        const double shade = understory ? 0.88 : 1.0;
        const uint32_t petalBase = packRGBA(pr * shade, pg * shade, pb * shade, kModeVelvet);
        const uint32_t petalTip = packRGBA(tr * shade, tg * shade, tb * shade, kModeVelvet);
        const uint32_t centerCol = packRGBA(cr * shade, cg * shade, cb * shade, kModeVelvet);
        const uint32_t stemBot = packRGBA(gr * 0.94, gg * 0.98, gb * 0.90, kModeVelvet);
        const uint32_t stemTop = packRGBA(0.32 * shade, 0.62 * shade, 0.24 * shade, kModeVelvet);

        const int stems = detailed ? 6 : 3;
        const V upNorm{0.0, 0.0, 1.0};

        for (int k = 0; k < stems; ++k) {
            const double ang = yaw + k * 2.39996 + hash01(seed + k * 4.3) * 0.55;
            const double offR = h * (0.18 + 0.75 * hash01(seed + k * 7.1));
            const double sh = h * (0.68 + 0.44 * hash01(seed + k * 9.7));
            const V dir{std::cos(ang), std::sin(ang), 0.0};
            const V side{-dir.y, dir.x, 0.0};
            const V base = position + dir * offR - V{0, 0, 0.02};
            const V head = base + V{0, 0, sh} + dir * (sh * 0.22);
            const double stemW = std::clamp(sh * 0.032, 0.010, 0.024);
            const float wHead = std::clamp(0.95f * exposure, 0.f, 1.45f);

            // 纤柔花茎（根部 w=0 锁地）
            uint32_t s0 = mesh.add({base - side * stemW, upNorm, -1.9, 0.0, stemBot, 0.f, tierPhase});
            uint32_t s1 = mesh.add({base + side * stemW, upNorm, -1.1, 0.0, stemBot, 0.f, tierPhase});
            uint32_t s2 = mesh.add({head, upNorm, -1.5, 0.6, stemTop, wHead, tierPhase});
            mesh.tri(s0, s1, s2);

            if (colorGroup == 0) {
                // 薰衣草：修长多层饱满紫穗，远看成片如梦似幻
                const double spLen = std::clamp(sh * 0.44, 0.11, 0.26);
                const double spW = spLen * 0.34;
                const V spTop = head + V{0, 0, spLen} + dir * (spLen * 0.15);
                const V spMid = head + V{0, 0, spLen * 0.48} + dir * (spLen * 0.06);
                const float wTop = std::clamp(1.18f * exposure, 0.f, 1.5f);
                for (int plane = 0; plane < 2; ++plane) {
                    const V axisW = (plane == 0) ? side : dir;
                    uint32_t a0 = mesh.add({head - axisW * (spW * 0.6), upNorm, -1.9, 0.5, petalBase, wHead, tierPhase});
                    uint32_t a1 = mesh.add({head + axisW * (spW * 0.6), upNorm, -1.1, 0.5, petalBase, wHead, tierPhase});
                    uint32_t a2 = mesh.add({spMid - axisW * spW, upNorm, -1.9, 0.8, petalBase, wTop, tierPhase});
                    uint32_t a3 = mesh.add({spMid + axisW * spW, upNorm, -1.1, 0.8, petalBase, wTop, tierPhase});
                    uint32_t a4 = mesh.add({spTop, upNorm, -1.5, 1.0, petalTip, wTop, tierPhase});
                    mesh.quad(a0, a1, a3, a2);
                    mesh.tri(a2, a3, a4);
                }
            } else {
                // 樱粉 / 金盏黄 / 星辰蓝：舒展饱满的立体花盘（远近皆能构成鲜明花海色彩）
                const int petals = detailed ? 5 : 4;
                const double pLen = std::clamp(sh * 0.28, 0.065, 0.165);
                const double pWid = pLen * 0.54;
                const float wTip = std::clamp(1.12f * exposure, 0.f, 1.5f);
                uint32_t cIdx = mesh.add({head + V{0, 0, 0.01}, upNorm, -1.5, 0.7, centerCol, wHead, tierPhase});
                for (int j = 0; j < petals; ++j) {
                    const double pa = ang + j * (2.0 * ain::pi / petals);
                    const V pd{std::cos(pa), std::sin(pa), 0.0};
                    const V pu{-pd.y, pd.x, 0.0};
                    const V nP = unit(V{pd.x * 0.25, pd.y * 0.25, 0.96});
                    const V pL = head + pd * (pLen * 0.52) + pu * pWid + V{0, 0, pLen * 0.16};
                    const V pR = head + pd * (pLen * 0.52) - pu * pWid + V{0, 0, pLen * 0.16};
                    const V pT = head + pd * pLen + V{0, 0, pLen * 0.24};
                    uint32_t iL = mesh.add({pL, nP, -1.9, 0.82, petalBase, wHead, tierPhase});
                    uint32_t iR = mesh.add({pR, nP, -1.1, 0.82, petalBase, wHead, tierPhase});
                    uint32_t iT = mesh.add({pT, nP, -1.5, 1.0, petalTip, wTip, tierPhase});
                    mesh.tri(cIdx, iL, iT);
                    mesh.tri(cIdx, iT, iR);
                }
            }
        }
    }

    // ------------------------------------------------------------------
    // 浮水莲叶与睡莲花（L4 翡翠湖湾浅滩与 L3 碧潭静水岸线）
    // 使用 Tier 5 柔和随波微漾，带清润水泽光泽与粉白睡莲花冠。
    // ------------------------------------------------------------------
    static void addWaterLily(ain::people::Mesh& mesh, V position, double h, double yaw,
                             bool detailed, uint32_t hue, float phase, double seed) {
        const float tierPhase = 5.0f + phase; // Tier 5 轻柔水波微漾
        const int pads = detailed ? (2 + int(hash01(seed + 1.7) * 2.4)) : 1;
        const V upNorm{0.0, 0.0, 1.0};

        for (int p = 0; p < pads; ++p) {
            const double ang = yaw + p * 2.25 + hash01(seed + p * 3.9) * 0.6;
            const double off = (p == 0) ? 0.0 : h * (0.78 + 0.52 * hash01(seed + p * 6.1));
            const double rad = h * (0.48 + 0.28 * hash01(seed + p * 8.3));
            const V center = position + V{std::cos(ang) * off, std::sin(ang) * off, 0.03 + 0.008 * p};

            const uint32_t padInner = packRGBA(0.14, 0.38, 0.18, kModeVelvet);
            const uint32_t padOuter = packRGBA(0.24, 0.54, 0.22, kModeVelvet);
            const float wPad = 0.55f;

            // 带经典 V 形缺口的圆形莲叶（8~10 扇）
            const int segs = detailed ? 9 : 6;
            const double gap = 0.42;
            const uint32_t cVert = mesh.add({center, upNorm, -1.5, 0.35, padInner, wPad, tierPhase});
            for (int s = 0; s < segs; ++s) {
                const double a0 = ang + gap * 0.5 + (2.0 * ain::pi - gap) * (double(s) / segs);
                const double a1 = ang + gap * 0.5 + (2.0 * ain::pi - gap) * (double(s + 1) / segs);
                const V p0 = center + V{std::cos(a0) * rad, std::sin(a0) * rad, 0.015};
                const V p1 = center + V{std::cos(a1) * rad, std::sin(a1) * rad, 0.015};
                uint32_t v0 = mesh.add({p0, upNorm, -1.9, 0.75, padOuter, wPad, tierPhase});
                uint32_t v1 = mesh.add({p1, upNorm, -1.1, 0.75, padOuter, wPad, tierPhase});
                mesh.tri(cVert, v0, v1);
            }

            // 主莲叶上绽放立体粉白/金芯睡莲花
            if (p == 0 && (hue & 1u) == 0u) {
                const V fCenter = center + V{0, 0, 0.05};
                const double fR = rad * 0.52;
                const uint32_t fCore = packRGBA(1.00, 0.86, 0.32, kModeVelvet);
                const uint32_t fBase = packRGBA(0.98, 0.62, 0.78, kModeVelvet);
                const uint32_t fTip = packRGBA(1.00, 0.94, 0.97, kModeVelvet);
                const int petals = detailed ? 7 : 5;
                uint32_t fc = mesh.add({fCenter, upNorm, -1.5, 0.7, fCore, wPad, tierPhase});
                for (int j = 0; j < petals; ++j) {
                    const double pa = ang + j * (2.0 * ain::pi / petals);
                    const V pd{std::cos(pa), std::sin(pa), 0.0};
                    const V pu{-pd.y, pd.x, 0.0};
                    const V tip = fCenter + pd * fR + V{0, 0, fR * 0.68};
                    const V mL = fCenter + pd * (fR * 0.55) + pu * (fR * 0.32) + V{0, 0, fR * 0.25};
                    const V mR = fCenter + pd * (fR * 0.55) - pu * (fR * 0.32) + V{0, 0, fR * 0.25};
                    uint32_t iL = mesh.add({mL, upNorm, -1.9, 0.85, fBase, wPad, tierPhase});
                    uint32_t iR = mesh.add({mR, upNorm, -1.1, 0.85, fBase, wPad, tierPhase});
                    uint32_t iT = mesh.add({tip, upNorm, -1.5, 1.0, fTip, wPad * 1.15f, tierPhase});
                    mesh.tri(fc, iL, iT);
                    mesh.tri(fc, iT, iR);
                }
            }
        }
    }

    // ------------------------------------------------------------------
    // 林下与崖壁石缝幽蓝/翡翠/暖金微发光荧光蕈与发光水晶草（L7/L3/L1 秘境点睛）
    // 使用 kModeGlow (A=255) + UV0.x < -0.5，白天呈通透晶莹冷暖色，黄昏绽放呼吸荧光！
    // ------------------------------------------------------------------
    static void addGlowFlora(ain::people::Mesh& mesh, V position, double h, double yaw,
                             bool detailed, uint32_t hue, float phase, double seed) {
        const float tierPhase = 5.0f + phase;
        const int palette = int(hue % 3u); // 0=幽蓝星辉, 1=翡翠灵光, 2=暖金流萤
        double rG = 0.28, gG = 0.86, bG = 1.00;
        double rRim = 0.68, gRim = 0.96, bRim = 1.00;
        if (palette == 1) {
            rG = 0.24; gG = 0.96; bG = 0.68;
            rRim = 0.68; gRim = 1.00; bRim = 0.86;
        } else if (palette == 2) {
            rG = 1.00; gG = 0.76; bG = 0.30;
            rRim = 1.00; gRim = 0.92; bRim = 0.62;
        }

        const uint32_t glowMain = packRGBA(rG, gG, bG, kModeGlow);
        const uint32_t glowRim = packRGBA(rRim, gRim, bRim, kModeGlow);
        const uint32_t stemCol = packRGBA(rG * 0.45 + 0.22, gG * 0.45 + 0.25, bG * 0.45 + 0.28, kModeVelvet);

        const bool isCrystalGrass = (hue >= 8u);
        if (isCrystalGrass) {
            // 发光水晶草：从苔石缝斜射而出的半透明多面水晶叶簇
            const int shards = detailed ? 6 : 3;
            for (int k = 0; k < shards; ++k) {
                const double ang = yaw + k * (2.0 * ain::pi / shards) + hash01(seed + k * 4.7) * 0.4;
                const V dir{std::cos(ang), std::sin(ang), 0.0};
                const V side{-dir.y, dir.x, 0.0};
                const double sh = h * (0.68 + 0.52 * hash01(seed + k * 7.3));
                const double sw = std::clamp(sh * 0.16, 0.035, 0.095);
                const V base = position + dir * (h * 0.18 * hash01(seed + k * 2.9)) - V{0, 0, 0.03};
                const V mid = base + dir * (sh * 0.22) + V{0, 0, sh * 0.56};
                const V tip = base + dir * (sh * 0.44) + V{0, 0, sh};
                const V n = unit(V{dir.x * 0.3, dir.y * 0.3, 0.95});
                uint32_t i0 = mesh.add({base - side * sw, n, -1.9, 0.0, stemCol, 0.f, tierPhase});
                uint32_t i1 = mesh.add({base + side * sw, n, -1.1, 0.0, stemCol, 0.f, tierPhase});
                uint32_t i2 = mesh.add({mid - side * (sw * 0.72), n, -1.9, 0.6, glowMain, 0.25f, tierPhase});
                uint32_t i3 = mesh.add({mid + side * (sw * 0.72), n, -1.1, 0.6, glowMain, 0.25f, tierPhase});
                uint32_t i4 = mesh.add({tip, n, -1.5, 1.0, glowRim, 0.48f, tierPhase});
                mesh.quad(i0, i1, i3, i2);
                mesh.tri(i2, i3, i4);
            }
            return;
        }

        // 荧光蕈丛：3~5 株错落高矮的弧柄荧光伞菌，菌盖通透发光、菌柄温润半透
        const int caps = detailed ? 5 : 2;
        for (int k = 0; k < caps; ++k) {
            const double ang = yaw + k * 2.15 + hash01(seed + k * 5.1) * 0.6;
            const double off = (k == 0) ? 0.0 : h * (0.28 + 0.52 * hash01(seed + k * 8.9));
            const double mh = h * (k == 0 ? 1.05 : (0.52 + 0.45 * hash01(seed + k * 11.7)));
            const double capR = mh * (0.44 + 0.18 * hash01(seed + k * 13.3));
            const double stemR = std::clamp(capR * 0.16, 0.015, 0.045);

            const V dir{std::cos(ang), std::sin(ang), 0.0};
            const V side{-dir.y, dir.x, 0.0};
            const V base = position + dir * off - V{0, 0, 0.03};
            const V neck = base + dir * (mh * 0.16) + V{0, 0, mh * 0.78};
            const V apex = neck + V{0, 0, capR * 0.56};
            const V upNorm{0.0, 0.0, 1.0};

            // 纤柔弯曲菌柄（十字两片，根部 w=0 锁地）
            for (int p = 0; p < 2; ++p) {
                const V ax = (p == 0) ? side : dir;
                uint32_t b0 = mesh.add({base - ax * stemR, upNorm, -1.9, 0.0, stemCol, 0.f, tierPhase});
                uint32_t b1 = mesh.add({base + ax * stemR, upNorm, -1.1, 0.0, stemCol, 0.f, tierPhase});
                uint32_t t0 = mesh.add({neck - ax * (stemR * 0.72), upNorm, -1.9, 0.65, glowMain, 0.18f, tierPhase});
                uint32_t t1 = mesh.add({neck + ax * (stemR * 0.72), upNorm, -1.1, 0.65, glowMain, 0.18f, tierPhase});
                mesh.quad(b0, b1, t1, t0);
            }

            // 发光穹顶菌盖（6 瓣伞顶 + 微亮外缘，从仰视与俯视皆晶莹剔透）
            const int segs = detailed ? 6 : 4;
            uint32_t topIdx = mesh.add({apex, upNorm, -1.5, 1.0, glowRim, 0.26f, tierPhase});
            uint32_t underIdx = mesh.add({neck + V{0, 0, capR * 0.06}, V{0, 0, -1}, -1.5, 0.7, glowRim, 0.22f, tierPhase});
            for (int s = 0; s < segs; ++s) {
                const double a0 = ang + s * (2.0 * ain::pi / segs);
                const double a1 = ang + (s + 1) * (2.0 * ain::pi / segs);
                const V rim0 = neck + V{std::cos(a0) * capR, std::sin(a0) * capR, -capR * 0.08};
                const V rim1 = neck + V{std::cos(a1) * capR, std::sin(a1) * capR, -capR * 0.08};
                const V n0 = unit(V{std::cos(a0) * 0.45, std::sin(a0) * 0.45, 0.88});
                const V n1 = unit(V{std::cos(a1) * 0.45, std::sin(a1) * 0.45, 0.88});
                uint32_t r0 = mesh.add({rim0, n0, -1.9, 0.88, glowMain, 0.26f, tierPhase});
                uint32_t r1 = mesh.add({rim1, n1, -1.1, 0.88, glowMain, 0.26f, tierPhase});
                mesh.tri(topIdx, r0, r1);
                mesh.tri(underIdx, r1, r0);
            }
        }
    }
};

// ----------------------------------------------------------------------
// 真 3D 树木资产库（Art/People/RealTrees.bin，RTR1 格式）：
// 之所以与旧版 Grove.bin 解耦并独立加载，是为了彻底淘汰 4 分体十字纸片树，
// 改用 Golden Angle + Pipe Model 生成的 5 类植物共 10 套基因变体（Young/Elder）× 双 LOD 真 3D 骨架；
// 同时保留 Grove.bin 作为 VisionOS 未打包或异常缺失时的安全回退路径。
// ----------------------------------------------------------------------
struct RealTreeLibrary {
    struct Vertex {
        float x, y, z;       // 局部米制归一化坐标，Z 向上，高度 [0, 1]，板根底环埋至负值锁地
        float nx, ny, nz;    // 树皮为平滑 Bishop 圆管外法线；叶片为球面外法线
        float u, v;          // T_RealCanopy 四象限 UV（树皮已在 (1,1) 格内折返平铺）
        uint32_t flags;      // 严格 0 = 树皮，1 = 叶片
    };
    static_assert(sizeof(Vertex) == 36, "RealTrees.bin 顶点结构体必须严格对齐 36 字节");

    struct Part {
        std::vector<Vertex> verts;
        std::vector<uint32_t> indices;
    };

    static constexpr uint32_t kPartCount = 28u;
    static constexpr uint32_t kLegacyPartCount = 20u;
    // M_RealTree VertexColor.A 模式字节（由 UploadFoliage 线性透传）：
    // <0.12 为树皮（关 SSS、强制不透明）；[0.12,0.62) 为物理绿叶防荧光；>=0.62 为樱粉/鎏金/银杏/红枫/开花重染通道。
    static constexpr uint8_t kModeBark = 0u;
    static constexpr uint8_t kModeFoliage = 64u;
    static constexpr uint8_t kModeBlossom = 192u;

    Part parts[kPartCount];
    uint32_t loadedPartCount = 0u;
    bool loaded = false;

    // 由 RealTrees.bin + M_RealTree 接管的 7 类真 3D 树与灌木；其余草花/水生/荧光/苔石维持原管线
    static bool handlesSpecies(int species) {
        return species == Broadleaf || species == SakuraTree || species == GoldenTree ||
               species == Conifer || species == UnderstoryShrub ||
               species == GinkgoTree || species == MapleTree;
    }

    // 读取并严格校验 RTR1 二进制文件（支持新版 partCount=28，向后兼容旧版 partCount=20），
    // 防止损坏或截断资产触发越界与非单位法线导致渲染花脸。
    bool load(const void* data, size_t n) {
        if (!data || n < 8 || std::memcmp(data, "RTR1", 4) != 0) return false;
        const auto* p = static_cast<const unsigned char*>(data) + 4;
        n -= 4;

        uint32_t count = 0;
        std::memcpy(&count, p, 4);
        p += 4;
        n -= 4;
        if (count != kPartCount && count != kLegacyPartCount) return false;

        RealTreeLibrary temp;
        for (uint32_t pi = 0; pi < count; ++pi) {
            if (n < 8) return false;
            uint32_t vc = 0, ic = 0;
            std::memcpy(&vc, p, 4);
            std::memcpy(&ic, p + 4, 4);
            p += 8;
            n -= 8;
            const size_t vBytes = size_t(vc) * sizeof(Vertex);
            const size_t iBytes = size_t(ic) * sizeof(uint32_t);
            if (!vc || !ic || vc > 100000u || ic > 600000u || (ic % 3u) != 0u || n < vBytes + iBytes) {
                return false;
            }
            auto& part = temp.parts[pi];
            part.verts.resize(vc);
            part.indices.resize(ic);
            std::memcpy(part.verts.data(), p, vBytes);
            p += vBytes;
            n -= vBytes;
            std::memcpy(part.indices.data(), p, iBytes);
            p += iBytes;
            n -= iBytes;

            for (uint32_t idx : part.indices) {
                if (idx >= vc) return false;
            }
            for (const auto& q : part.verts) {
                const float n2 = q.nx * q.nx + q.ny * q.ny + q.nz * q.nz;
                if (!(std::isfinite(q.x) && std::isfinite(q.y) && std::isfinite(q.z) &&
                      std::abs(q.x) < 4.0f && std::abs(q.y) < 4.0f && std::abs(q.z) < 4.0f &&
                      q.u >= 0.0f && q.u <= 1.0f && q.v >= 0.0f && q.v <= 1.0f &&
                      std::isfinite(n2) && std::abs(n2 - 1.0f) < 0.02f &&
                      q.flags <= 1u)) {
                    return false;
                }
            }
        }
        if (n != 0) return false;
        temp.loadedPartCount = count;
        temp.loaded = true;
        *this = std::move(temp);
        return true;
    }

    // 向 Patch 网格写入一株真 3D 树木/灌木（双基因变体随机选取 + 物理色阶 + 锁地风场 UV1）
    void addRealTree(ain::people::Mesh& mesh, int species, ain::V position, double h, double yaw,
                     bool detailed, uint32_t meta = 0) const {
        if (!loaded || !handlesSpecies(species) || !(h > 0.0)) return;

        // 物种到 RTR1 原型基址（每物种紧挨 Young/Elder 两套基因变体，每变体占 LOD0/LOD1 两个 Part）；
        // 若仍载入旧版 20-part 文件，则将银杏/红枫安全映射至 GoldenTree 骨架以防越界。
        int protoBase = 0;
        const bool hasExtended = (loadedPartCount >= kPartCount);
        switch (species) {
            case Broadleaf:       protoBase = 0; break;  // parts 0..3
            case SakuraTree:      protoBase = 2; break;  // parts 4..7
            case GoldenTree:      protoBase = 4; break;  // parts 8..11
            case Conifer:         protoBase = 6; break;  // parts 12..15
            case UnderstoryShrub: protoBase = 8; break;  // parts 16..19
            case GinkgoTree:      protoBase = hasExtended ? 10 : 4; break; // parts 20..23
            case MapleTree:       protoBase = hasExtended ? 12 : 4; break; // parts 24..27
            default: return;
        }

        const uint32_t hue = meta ? metaBiomeHue(meta) : (species == Conifer ? 13u : 5u);
        const uint32_t windExp = meta ? metaWindExposure(meta) : (species == UnderstoryShrub ? 2u : 4u);
        const bool flagBit = meta ? metaUnderstory(meta) : false;
        double gr = 0.0, gg = 0.0, gb = 0.0;
        Grove::decodeGround(meta, gr, gg, gb);

        const double seed = position.x * 0.37 + position.y * 0.53 + yaw * 1.91;
        // 确定性哈希在 Young 与 Elder 基因变体间自然随机切换，保持同一种群“混乱中有序”且多帧零跳变
        const int variant = (Grove::hash01(seed + 13.7) >= 0.48) ? 1 : 0;
        const int partIdx = (protoBase + variant) * 2 + (detailed ? 0 : 1);
        const auto& part = parts[partIdx];

        const bool isShrub = (species == UnderstoryShrub);
        const bool isArchTree = !isShrub && flagBit; // 古道两侧拱廊树标记
        const bool isUnderstory = isShrub && flagBit;

        // 物理风场层级（必须与 build_real_tree.py 中 M_RealTree WPO 的 tier 阈值完全对应）：
        // 0 = 阔叶/樱花/鎏金乔木，1 = 冷杉，3 = 灌木
        const int windTier = (species == Conifer) ? 1 : (isShrub ? 3 : 0);
        const float exposure = 0.56f + 0.11f * float(windExp);
        const float phase = 0.01f + 0.98f * float(Grove::hash01(seed + 9.1));
        const float windTierPhase = float(windTier) + phase;

        // 真 3D 骨架本身已按真实树种比例归一化，仅施加克制的个体自然差异；
        // 严禁沿用旧版假灌木的 zSink=0.38 / sx=1.76 拉伸 hack。
        double scaleX = 1.0, scaleY = 1.0, scaleZ = 1.0;
        double leanAmt = 0.0;
        if (species == Conifer) {
            const double s = 0.92 + 0.18 * Grove::hash01(seed + 3.1);
            scaleX = s;
            scaleY = s;
            scaleZ = 1.02;
            leanAmt = isArchTree ? 0.14 : 0.0;
        } else if (isShrub) {
            const double s = 0.92 + 0.22 * Grove::hash01(seed + 6.3);
            scaleX = s;
            scaleY = s * (0.94 + 0.12 * Grove::hash01(seed + 8.4));
            scaleZ = 0.92 + 0.16 * Grove::hash01(seed + 4.2);
            leanAmt = 0.0;
        } else {
            const double archW = isArchTree ? 1.08 : 1.0;
            scaleX = (0.93 + 0.16 * Grove::hash01(seed + 2.1)) * archW;
            scaleY = (0.93 + 0.16 * Grove::hash01(seed + 5.7)) * archW;
            scaleZ = 1.0;
            // 古道拱廊树保持柔和微倾 0.14，左右合抱形成浪漫花冠穹顶且不侵占石板路面
            leanAmt = isArchTree ? 0.14 : 0.02;
        }

        const double c = std::cos(yaw), s = std::sin(yaw);
        const double lx = c * leanAmt;
        const double ly = s * leanAmt;
        const V sunDir = unit({-0.44, -0.62, 0.65});

        // 确定性个体明暗与暖冷微差，让整片森林在统一色板内自然呼吸
        const double indiv = 0.94 + 0.12 * Grove::hash01(seed + 1.3);
        const double warmShift = (Grove::hash01(seed + 4.7) - 0.5) * 0.06;
        const double hue01 = double(hue & 3u) / 3.0;
        const double broadHue01 = std::clamp(double(hue) / 11.0, 0.0, 1.0);
        const double coniferHue01 = std::clamp((double(hue) - 12.0) / 3.0, 0.0, 1.0);
        const bool blossomShrub = isShrub && (hue >= 12u);
        const bool goldShrub = (hue & 1u) != 0u;

        const auto start = uint32_t(mesh.vertices.size());
        mesh.vertices.reserve(mesh.vertices.size() + part.verts.size());
        mesh.indices.reserve(mesh.indices.size() + part.indices.size());

        for (const auto& q : part.verts) {
            const double z01 = std::clamp(double(q.z), 0.0, 1.0);
            const double bend = z01 * z01; // 根部 z01=0 处弯矩严格为零，保证扎根稳固
            const double qx = double(q.x) * scaleX;
            const double qy = double(q.y) * scaleY;
            const double qz = double(q.z) * scaleZ;

            const V point{c * qx - s * qy + lx * bend,
                          s * qx + c * qy + ly * bend,
                          qz};
            // 仅做旋转与逆转置缩放归一化：保留树皮平滑 Bishop 圆管法线与叶片球面外法线，
            // 避免像旧版那样向树皮混入朝上分量引发绕序反号花脸。
            const V normal = unit({c * (double(q.nx) / scaleX) - s * (double(q.ny) / scaleY),
                                   s * (double(q.nx) / scaleX) + c * (double(q.ny) / scaleY),
                                   double(q.nz) / scaleZ});

            const bool isBark = (q.flags == 0u);
            uint8_t mode = kModeBark;
            double cr = 1.0, cg = 1.0, cb = 1.0;

            if (isBark) {
                mode = kModeBark;
                const double br = (species == SakuraTree) ? 0.74 : (species == GoldenTree ? 0.80 : 0.84);
                const double bg = (species == SakuraTree) ? 0.60 : (species == GoldenTree ? 0.64 : 0.78);
                const double bb = (species == SakuraTree) ? 0.58 : (species == GoldenTree ? 0.50 : 0.68);
                const double trunkShade = 0.86 + 0.18 * z01;
                cr = br * trunkShade;
                cg = bg * trunkShade;
                cb = bb * trunkShade;
                if (isUnderstory) {
                    cr *= 0.90;
                    cg *= 0.92;
                    cb *= 0.94;
                }
                // 树根近地段柔和融地表色，消除插地生硬接缝
                if (z01 < 0.24) {
                    const double wRoot = std::pow(1.0 - z01 / 0.24, 1.35) * 0.48;
                    cr = cr * (1.0 - wRoot) + gr * 0.82 * wRoot;
                    cg = cg * (1.0 - wRoot) + gg * 0.86 * wRoot;
                    cb = cb * (1.0 - wRoot) + gb * 0.78 * wRoot;
                }
            } else {
                // R7.1 治本拉开树冠内暗外亮层次（0.38..1.08），彻底消除 mat_f210 扁平均亮发粉的纸糊感：
                // 提高 outer 径向/高度梯度权重并通过 smoothstep 塑造深邃内膛暗部与通透受光外梢。
                const double radial = std::hypot(double(q.x), double(q.y));
                const double outer = std::clamp(z01 * 0.52 + radial * 1.18 - 0.16, 0.0, 1.0);
                const double sunDot = std::clamp(dot(normal, sunDir) * 0.5 + 0.5, 0.0, 1.0);
                const double tLin = std::clamp(outer * 0.66 + sunDot * 0.34, 0.0, 1.0);
                const double tMix = tLin * tLin * (3.0 - 2.0 * tLin);

                if (species == SakuraTree) {
                    // 柔粉至深蔷薇阴影：拉大内膛暗绯与外冠柔白初桃粉反差，杜绝远看发平发粉！
                    mode = kModeBlossom;
                    const double gShift = (hue01 - 0.5) * 0.06;
                    cr = 0.48 + (0.96 - 0.48) * tMix;
                    cg = 0.22 + (0.58 - 0.22) * tMix + gShift * 0.6;
                    cb = 0.34 + (0.72 - 0.34) * tMix + gShift * 0.4;
                    cr = std::clamp(cr, 0.46, 0.98);
                    cg = std::clamp(cg, 0.20, 0.62);
                    cb = std::clamp(cb, 0.30, 0.74);
                } else if (species == GoldenTree) {
                    // 深琥珀暗膛至暖鎏金外梢
                    mode = kModeBlossom;
                    const double warmHue = (hue01 - 0.5) * 0.06;
                    cr = 0.44 + (0.99 - 0.44) * tMix;
                    cg = 0.22 + (0.74 - 0.22) * tMix + warmHue;
                    cb = 0.05 + (0.22 - 0.05) * tMix;
                    cr = std::clamp(cr, 0.42, 1.00);
                    cg = std::clamp(cg, 0.20, 0.76);
                    cb = std::clamp(cb, 0.04, 0.24);
                } else if (species == GinkgoTree) {
                    // 纯金银杏：保持中性暖白不抹掉原图层次，但将明度由扁平 0.88..1.00 拉开至 0.38..1.06 雕刻饱满球冠体积！
                    mode = kModeBlossom;
                    if (hasExtended) {
                        const double lum = std::clamp(0.38 + 0.68 * tMix, 0.38, 1.00);
                        const double warm = (hue01 - 0.5) * 0.04;
                        cr = std::clamp(lum + 0.02, 0.38, 1.00);
                        cg = std::clamp(lum - 0.01 + warm, 0.35, 0.98);
                        cb = std::clamp(lum - 0.06, 0.30, 0.94);
                    } else {
                        const double goldShift = (hue01 - 0.5) * 0.05;
                        cr = std::clamp(0.46 + 0.54 * tMix, 0.46, 1.00);
                        cg = std::clamp(0.32 + 0.52 * tMix + goldShift, 0.30, 0.86);
                        cb = std::clamp(0.06 + 0.16 * tMix, 0.05, 0.24);
                    }
                } else if (species == MapleTree) {
                    // 鸡爪槭红枫：内膛深沉酒绯暗部（0.38）-> 外梢燃红琥珀亮冠（1.06），保留 hasExtended 原图多色阶！
                    mode = kModeBlossom;
                    if (hasExtended) {
                        const double lum = std::clamp(0.38 + 0.68 * tMix, 0.38, 1.00);
                        const double warm = (hue01 - 0.5) * 0.05;
                        cr = std::clamp(lum + 0.02, 0.38, 1.00);
                        cg = std::clamp(lum - 0.02 + warm * 0.5, 0.34, 0.98);
                        cb = std::clamp(lum - 0.06 - warm * 0.3, 0.30, 0.94);
                    } else {
                        const double vTone = std::clamp(hue01 * 0.58 + tMix * 0.42, 0.0, 1.0);
                        const double ao = 0.42 + 0.62 * tMix;
                        cr = std::clamp(((vTone < 0.5) ? (0.86 + 0.24 * vTone) : (0.98 + 0.04 * (vTone - 0.5))) * ao, 0.36, 1.00);
                        cg = std::clamp(((vTone < 0.5) ? (0.20 + 0.28 * vTone) : (0.34 + 0.60 * vTone - 0.30)) * ao, 0.10, 0.82);
                        cb = std::clamp((0.14 + 0.04 * vTone) * ao, 0.06, 0.22);
                    }
                } else if (blossomShrub) {
                    // 开花灌丛：同步拉开内暗外亮层次
                    mode = kModeBlossom;
                    if (goldShrub) {
                        cr = 0.42 + 0.58 * tMix;
                        cg = 0.24 + 0.48 * tMix;
                        cb = 0.05 + 0.16 * tMix;
                    } else {
                        cr = 0.46 + 0.52 * tMix;
                        cg = 0.20 + 0.40 * tMix;
                        cb = 0.30 + 0.42 * tMix;
                    }
                } else if (species == Conifer) {
                    // 沉稳高山松青：深邃幽冷林膛（0.40）至受光翡翠针梢（1.08）
                    mode = kModeFoliage;
                    const double crownShade = 0.40 + 0.68 * tMix;
                    const double baseR = 0.62 + 0.08 * (1.0 - coniferHue01);
                    const double baseG = 0.76 + 0.08 * (1.0 - coniferHue01);
                    const double baseB = 0.64 + 0.08 * coniferHue01;
                    cr = std::clamp(baseR * crownShade * indiv + warmShift * 0.5, 0.22, 0.80);
                    cg = std::clamp(baseG * crownShade * indiv + warmShift * 0.3, 0.30, 0.92);
                    cb = std::clamp(baseB * crownShade * indiv - warmShift * 0.4, 0.24, 0.80);
                } else if (isShrub) {
                    // 普通灌木深润森绿：拉开内膛暗部与圆顶受光弧面
                    mode = kModeFoliage;
                    const double crownShade = 0.42 + 0.64 * tMix;
                    const double underDim = isUnderstory ? 0.90 : 1.0;
                    cr = std::clamp((0.52 + 0.08 * broadHue01) * crownShade * indiv * underDim + warmShift * 0.5, 0.20, 0.68);
                    cg = std::clamp((0.68 - 0.02 * broadHue01) * crownShade * indiv * underDim + warmShift * 0.3, 0.28, 0.82);
                    cb = std::clamp((0.40 - 0.03 * broadHue01) * crownShade * indiv * underDim - warmShift * 0.3, 0.16, 0.54);
                    if (z01 < 0.20) {
                        const double wRoot = std::pow(1.0 - z01 / 0.20, 1.30) * 0.40;
                        cr = cr * (1.0 - wRoot) + std::min(0.72, gr * 0.90) * wRoot;
                        cg = cg * (1.0 - wRoot) + std::min(0.84, gg * 0.96) * wRoot;
                        cb = cb * (1.0 - wRoot) + std::min(0.56, gb * 0.86) * wRoot;
                    }
                } else {
                    // Broadleaf 阔叶林：深翡翠树膛（0.39）-> 温润阳光橄榄翠梢（1.07）
                    mode = kModeFoliage;
                    const double crownShade = 0.39 + 0.68 * tMix;
                    const double baseR = 0.56 + 0.11 * broadHue01;
                    const double baseG = 0.72 + 0.07 * (1.0 - broadHue01);
                    const double baseB = 0.42 + 0.09 * (1.0 - broadHue01);
                    cr = std::clamp(baseR * crownShade * indiv + warmShift * 0.6, 0.20, 0.74);
                    cg = std::clamp(baseG * crownShade * indiv + warmShift * 0.3, 0.28, 0.88);
                    cb = std::clamp(baseB * crownShade * indiv - warmShift * 0.4, 0.16, 0.60);
                }
            }

            // 分级风动权重（写入 UV1.x）：根部 z01 <= 0.04 严格为 0 锁地零滑移，树梢渐增
            float windWeight = 0.f;
            const double zLift = std::max(0.0, z01 - 0.04) / 0.96;
            if (zLift > 0.0) {
                if (isShrub) {
                    windWeight = float(std::pow(zLift, 1.40) * 0.90 * exposure);
                } else {
                    const double outerBoost = isBark
                        ? 0.38
                        : (0.90 + 0.48 * std::min(1.0, std::hypot(double(q.x), double(q.y)) * 1.4));
                    windWeight = float(std::pow(zLift, 1.55) * outerBoost * exposure);
                }
                windWeight = std::clamp(windWeight, 0.f, 1.5f);
            }

            mesh.add({position + point * h, normal, double(q.u), double(q.v),
                      Grove::packRGBA(cr, cg, cb, mode), windWeight, windTierPhase});
        }
        for (uint32_t idx : part.indices) {
            mesh.indices.push_back(start + idx);
        }
    }
};

// ----------------------------------------------------------------------
// 世界 3D 贴岩爬山虎/悬垂藤帘资产库（LocalProof/Stream/Vines.bin，RTR1 格式）：
// 与 RealTrees.bin 完全复用 36B Vertex 结构体与 M_RealTree 主材质（零新增着色器采样器），
// 按 5 个地标独立分 Part，便于 Dressing.inl 将每组藤蔓严格绑定进《起始之城》三态波前裁决。
// ----------------------------------------------------------------------
struct VineLibrary {
    using Vertex = RealTreeLibrary::Vertex;
    struct Part {
        std::vector<Vertex> verts;
        std::vector<uint32_t> indices;
        ain::V center{};   // 局部米制包围球中心（供波前裁决使用）
        double radius = 0.0;
    };

    std::vector<Part> parts;
    bool loaded = false;

    bool load(const void* data, size_t n) {
        if (!data || n < 8 || std::memcmp(data, "RTR1", 4) != 0) return false;
        const auto* p = static_cast<const unsigned char*>(data) + 4;
        n -= 4;

        uint32_t count = 0;
        std::memcpy(&count, p, 4);
        p += 4;
        n -= 4;
        if (count == 0u || count > 32u) return false;

        VineLibrary temp;
        temp.parts.resize(count);
        for (uint32_t pi = 0; pi < count; ++pi) {
            if (n < 8) return false;
            uint32_t vc = 0, ic = 0;
            std::memcpy(&vc, p, 4);
            std::memcpy(&ic, p + 4, 4);
            p += 8;
            n -= 8;
            const size_t vBytes = size_t(vc) * sizeof(Vertex);
            const size_t iBytes = size_t(ic) * sizeof(uint32_t);
            if (vc > 400000u || ic > 1500000u || (ic % 3u) != 0u || n < vBytes + iBytes) {
                return false;
            }
            auto& part = temp.parts[pi];
            part.verts.resize(vc);
            part.indices.resize(ic);
            if (vBytes) std::memcpy(part.verts.data(), p, vBytes);
            p += vBytes;
            n -= vBytes;
            if (iBytes) std::memcpy(part.indices.data(), p, iBytes);
            p += iBytes;
            n -= iBytes;

            for (uint32_t idx : part.indices) {
                if (idx >= vc) return false;
            }
            ain::V lo{1e30, 1e30, 1e30}, hi{-1e30, -1e30, -1e30};
            for (const auto& q : part.verts) {
                const float n2 = q.nx * q.nx + q.ny * q.ny + q.nz * q.nz;
                if (!(std::isfinite(q.x) && std::isfinite(q.y) && std::isfinite(q.z) &&
                      std::abs(q.x) < 12000.0f && std::abs(q.y) < 12000.0f && std::abs(q.z) < 12000.0f &&
                      q.u >= 0.0f && q.u <= 1.0f && q.v >= 0.0f && q.v <= 1.0f &&
                      std::isfinite(n2) && std::abs(n2 - 1.0f) < 0.05f &&
                      q.flags <= 1u)) {
                    return false;
                }
                lo.x = std::min(lo.x, double(q.x)); lo.y = std::min(lo.y, double(q.y)); lo.z = std::min(lo.z, double(q.z));
                hi.x = std::max(hi.x, double(q.x)); hi.y = std::max(hi.y, double(q.y)); hi.z = std::max(hi.z, double(q.z));
            }
            if (vc > 0u) {
                part.center = (lo + hi) * 0.5;
                part.radius = ain::length(hi - lo) * 0.5;
            }
        }
        if (n != 0) return false;
        temp.loaded = true;
        *this = std::move(temp);
        return true;
    }

    // 构建单个地标藤蔓 Part 的运行时渲染网格；offset 用于世界坐标->局部坐标对齐（若烘焙已为局部坐标则传零）
    void buildPartMesh(size_t partIdx, ain::people::Mesh& out, ain::V offset = {}) const {
        if (!loaded || partIdx >= parts.size()) return;
        const auto& part = parts[partIdx];
        if (part.verts.empty() || part.indices.empty()) return;

        const auto start = uint32_t(out.vertices.size());
        out.vertices.reserve(out.vertices.size() + part.verts.size());
        out.indices.reserve(out.indices.size() + part.indices.size());
        const double partSeed = double(partIdx) * 19.7;
        for (const auto& q : part.verts) {
            const ain::V pos{double(q.x) + offset.x, double(q.y) + offset.y, double(q.z) + offset.z};
            const ain::V normal = ain::unit({double(q.nx), double(q.ny), double(q.nz)});
            const bool isBark = (q.flags == 0u);
            uint8_t mode = RealTreeLibrary::kModeBark;
            double cr = 0.80, cg = 0.72, cb = 0.62;
            float windW = 0.f;
            const float phase = 0.01f + 0.98f * float(Grove::hash01(pos.x * 0.21 + pos.y * 0.33 + partSeed));
            const float tierPhase = 3.0f + phase; // 灌木级轻柔微风，贴岩稳固不穿模

            if (isBark) {
                mode = RealTreeLibrary::kModeBark;
                cr = 0.78;
                cg = 0.68;
                cb = 0.56;
                windW = 0.02f;
            } else {
                // 区分 (2,1) 翠绿爬山虎与 (3,1) 秋绯爬山虎：u >= 0.75 为秋绯格；
                // 按 #94 契约：秋绯用 kModeBlossom + 中性暖白保留原图多色层次，翠绿用 kModeFoliage + 明润绿白。
                const bool autumn = (q.u >= 0.75f);
                const double jitter = 0.92 + 0.12 * Grove::hash01(pos.x * 0.47 + pos.y * 0.59 + pos.z * 0.31);
                if (autumn) {
                    mode = RealTreeLibrary::kModeBlossom;
                    cr = std::clamp(0.96 * jitter, 0.88, 1.00);
                    cg = std::clamp(0.91 * jitter, 0.84, 0.98);
                    cb = std::clamp(0.85 * jitter, 0.78, 0.94);
                } else {
                    mode = RealTreeLibrary::kModeFoliage;
                    cr = std::clamp(0.86 * jitter, 0.76, 0.96);
                    cg = std::clamp(0.94 * jitter, 0.86, 1.00);
                    cb = std::clamp(0.82 * jitter, 0.74, 0.90);
                }
                windW = 0.16f + 0.12f * float(Grove::hash01(pos.z * 0.43 + partSeed));
            }
            out.add({pos, normal, double(q.u), double(q.v), Grove::packRGBA(cr, cg, cb, mode), windW, tierPhase});
        }
        for (uint32_t idx : part.indices) {
            out.indices.push_back(start + idx);
        }
    }
};
} // namespace ain::plants
