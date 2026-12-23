#pragma once
#include "LivingTree.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <vector>

namespace ain::destruct {

// 可破坏土坑（SoilCrater）：炎爆/陨星在土壤上炸出的平滑凹坑 + 边缘微隆起土垄 rim + 焦黑碳层。
struct SoilCrater {
    V center{};             // 相对 Sim 原点的局部米制地表中心
    double radius = 2.4;    // 凹坑水平半径（米）
    double depth = 0.72;    // 中心最大凹陷深度（米）
    double rimHeight = 0.24;// 边缘翻土土垄隆起高度（米）
    double scorch = 1.0;    // 焦黑碳化权重 [0, 1]
    double createdAt = 0.0; // 生成时间，供渲染波纹与余烬读取
    uint32_t seed = 1;
};

// 可破坏山体岩块簇（RockCluster）：受炎爆/雷闪击中时累积破损凹坑并剥落物理碎岩。
struct RockCluster {
    uint32_t rockId = 0;
    V center{};             // 局部米制岩石底面中心
    V halfSize{1.6, 1.4, 2.2};
    double damage = 0.0;    // 累计破损度 [0, 1]
    double yaw = 0.0;
    bool sliced = false;    // 是否被雷闪切出新鲜冷灰结晶断面
    V sliceNormal{0.4, -0.2, 0.9};
    uint32_t seed = 7;
};

// 物理碎岩刚体（RockDebris）：带真实重力、翻滚自旋、与弹坑地形碰撞及摩擦滚停。
struct RockDebris {
    V pos{};                // 局部米制重心位置
    V vel{};                // 线速度 (m/s)
    V angle{};              // 欧拉倾角 (pitch/roll/yaw)
    V spin{};               // 角速度 (rad/s)
    V half{0.25, 0.22, 0.18};
    float r = 0.42f, g = 0.41f, b = 0.39f; // 外壳风化岩色
    float cutR = 0.62f, cutG = 0.65f, cutB = 0.68f; // 新鲜冷灰结晶断面色
    double mass = 1.0;
    double age = 0.0;
    bool resting = false;
    bool charred = false;
    uint32_t seed = 1;
};

// 轻量可回放攀爬藤蔓状态：直接写入 Sim，按下 8 键时溯即可逐帧收回藤蔓。
struct GrowthVine {
    uint32_t vineId = 0;
    V rootPos{};            // 攀附起点（树根旁或巨石脚下）
    V axis{0.0, 0.0, 1.0};  // 攀爬中心轴
    double hostRadius = 0.36; // 宿主树干/巨石半径
    double climbHeight = 4.8; // 目标攀爬高度
    double growth = 0.0;    // 当前生长进度 [0, 1]
    double ageYears = 0.5;
    uint32_t hostTreeId = 0; // 若 >0，绑定宿主活树随树龄与生长魔法协同攀爬
    bool autumn = false;     // true 采样秋绯爬山虎 (3,1)，false 采样翠绿爬山虎 (2,1)
    uint64_t seed = 313;
};

constexpr size_t kMaxCraters = 256;
constexpr size_t kMaxDebris = 128;
constexpr size_t kMaxLivingTrees = 48;
constexpr size_t kMaxGrowthVines = 64;

// 将局部米制坐标转换为世界坐标校验不可破坏保护红线：
// 南城墙核心、主路中线基座、北塔 600 级楼梯及湖心塔基座绝不允许炸塌，防止主线卡死。
inline bool isProtectedWorldAnchor(double worldX, double worldY) {
    // 1. 起始主城与南城墙
    if (worldY < -4455.0) return true;
    // 2. 北塔与托尔巴纳楼梯广场
    if (worldY > 4240.0) return true;
    // 3. 湖心塔基座
    if (std::hypot(worldX - 674.0, worldY + 2503.0) < 52.0) return true;
    return false;
}

inline bool isProtectedLocalAnchor(V localPos) {
    // play::origin 冻结常量 {-92, -4336, 9.40}；仅在保护检查中使用，避免耦合 Play.h 产生循环引用。
    return isProtectedWorldAnchor(localPos.x - 92.0, localPos.y - 4336.0);
}

// 查询单个坐标 (x, y) 在全部 SoilCrater 叠加后的地表高度偏移 Δz（负=凹陷，正=翻土土垄 rim）。
// 碰撞与渲染共同调用此函数作为唯一地表破坏真值。
inline double sampleSoilDelta(const std::vector<SoilCrater>& craters, double x, double y, double* outScorch = nullptr) {
    double delta = 0.0;
    double scorch = 0.0;
    for (const auto& c : craters) {
        if (c.radius <= 0.05) continue;
        const double d = std::hypot(x - c.center.x, y - c.center.y);
        const double u = d / c.radius;
        if (u > 1.55) continue;
        if (u < 0.88) {
            // 平滑碗状凹坑：中心最深，内壁自然陡起。
            const double q = u / 0.88;
            const double bowl = (1.0 - q * q) * (1.0 - q * q);
            delta -= c.depth * bowl;
            scorch = std::max(scorch, c.scorch * (0.45 + 0.55 * (1.0 - q)));
        }
        if (u >= 0.72 && u <= 1.48) {
            // 边缘翻土微隆起土垄（rim）。
            const double t = (u - 0.72) / 0.76;
            const double s = std::sin(t * pi);
            delta += c.rimHeight * s * s;
            scorch = std::max(scorch, c.scorch * 0.35 * s);
        }
    }
    if (outScorch) *outScorch = std::clamp(scorch, 0.0, 1.0);
    // 多弹坑重叠时做软饱和限制，防止连续轰炸直接穿透基岩。
    return std::clamp(delta, -2.6, 1.2);
}

// 新增一枚焦土弹坑；超出上限时挤掉最早的旧坑。
inline bool addSoilCrater(std::vector<SoilCrater>& craters, V center, double radius, double depth,
                          double scorch, double now, uint32_t seed, bool enforceProtection = true) {
    if (enforceProtection && isProtectedLocalAnchor(center)) return false;
    SoilCrater c;
    c.center = center;
    c.radius = std::clamp(radius, 0.8, 7.5);
    c.depth = std::clamp(depth, 0.15, 1.85);
    c.rimHeight = std::clamp(c.depth * 0.34, 0.08, 0.55);
    c.scorch = std::clamp(scorch, 0.0, 1.0);
    c.createdAt = now;
    c.seed = seed;
    if (craters.size() >= kMaxCraters) craters.erase(craters.begin());
    craters.push_back(c);
    return true;
}

// 在爆点/切点剥落 count 块（默认 6~12）带真实重力/弹跳/翻滚的碎岩刚体。
inline void spawnRockDebris(std::vector<RockDebris>& out, V impact, V blastDir, int count,
                            double power, bool charred, uint32_t seed) {
    count = std::clamp(count, 1, 16);
    flora::TreeRng rng(uint64_t(seed) * 2654435761ULL + uint64_t(out.size()) * 97ULL + 13ULL);
    const V dir = length(blastDir) > 0.1 ? unit(blastDir) : V{0.0, 0.0, 1.0};
    for (int i = 0; i < count; ++i) {
        if (out.size() >= kMaxDebris) out.erase(out.begin());
        RockDebris d;
        const double az = 2.3999632 * double(i) + rng.range(-0.35, 0.35);
        const double horiz = rng.range(0.18, 0.85);
        d.pos = impact + V{std::cos(az) * horiz, std::sin(az) * horiz, rng.range(0.22, 0.88)};
        const double spd = rng.range(2.6, 6.2) * (0.65 + 0.55 * std::clamp(power, 0.2, 2.0));
        d.vel = V{std::cos(az) * spd * 0.72, std::sin(az) * spd * 0.72, rng.range(3.2, 7.6) * (0.6 + 0.4 * power)}
              + dir * (0.45 * spd * 0.3);
        d.angle = {rng.range(0.0, pi), rng.range(0.0, pi), rng.range(0.0, pi)};
        d.spin = {rng.range(-7.5, 7.5), rng.range(-7.5, 7.5), rng.range(-7.5, 7.5)};
        const double s = rng.range(0.16, 0.38);
        d.half = {s * rng.range(0.8, 1.35), s * rng.range(0.7, 1.25), s * rng.range(0.55, 1.05)};
        const float tone = float(rng.range(0.085, 0.145)) * (charred ? 0.55f : 1.0f);
        d.r = tone * 0.94f; d.g = tone * 0.99f; d.b = tone * 1.05f; // 沉稳冷青灰玄武岩
        d.cutR = 0.18f; d.cutG = 0.21f; d.cutB = 0.24f; // 新鲜冷灰结晶断层色
        d.mass = std::max(0.2, d.half.x * d.half.y * d.half.z * 26.0);
        d.charred = charred;
        d.seed = seed + uint32_t(i * 37);
        out.push_back(d);
    }
}

// 推进全部物理碎岩：重力下落、与含 SoilCrater 凹坑的动态地形精确碰撞、反弹与滚停。
inline void stepRockDebris(std::vector<RockDebris>& list, double dt,
                           const std::vector<SoilCrater>& craters,
                           const std::function<double(double, double)>& baseGroundFn = nullptr) {
    if (!std::isfinite(dt) || dt <= 0.0) return;
    for (auto& d : list) {
        d.age += dt;
        if (d.resting) continue;
        d.vel.z -= 9.81 * dt;
        d.vel = d.vel * std::exp(-0.18 * dt);
        d.pos = d.pos + d.vel * dt;
        d.angle = d.angle + d.spin * dt;
        const double baseZ = baseGroundFn ? baseGroundFn(d.pos.x, d.pos.y) : 0.0;
        const double craterDz = sampleSoilDelta(craters, d.pos.x, d.pos.y);
        const double effRadius = std::min({d.half.x, d.half.y, d.half.z}) * 0.85;
        const double floorZ = baseZ + craterDz + effRadius;
        if (d.pos.z <= floorZ) {
            d.pos.z = floorZ;
            if (d.vel.z < -0.9) {
                d.vel.z = std::abs(d.vel.z) * 0.30;
            } else {
                d.vel.z = 0.0;
            }
            const double drag = std::exp(-5.4 * dt);
            d.vel.x *= drag;
            d.vel.y *= drag;
            d.spin = d.spin * std::exp(-6.2 * dt);
            if (length(d.vel) < 0.14 && length(d.spin) < 0.25) {
                d.vel = {}; d.spin = {}; d.resting = true;
            }
        }
    }
}

// 一键执行炎爆/陨星的地表弹坑、山石剥落碎岩及周围活树焦化与震颤。
inline bool carveCraterAndRock(std::vector<SoilCrater>& craters,
                               std::vector<RockCluster>& rocks,
                               std::vector<RockDebris>& debris,
                               std::vector<flora::LivingTreeState>& trees,
                               V impact, double radius, double power, double now,
                               bool enforceProtection = true) {
    if (enforceProtection && isProtectedLocalAnchor(impact)) return false;
    const uint32_t seed = uint32_t(std::abs(int(std::lround(impact.x * 31.0 + impact.y * 57.0 + now * 13.0)))) + 1u;
    const double depth = std::clamp(0.45 + 0.36 * power, 0.30, 1.35);
    addSoilCrater(craters, impact, radius, depth, 0.96, now, seed, enforceProtection);

    bool hitAnyRock = false;
    for (auto& rk : rocks) {
        const double dist = std::hypot(rk.center.x - impact.x, rk.center.y - impact.y);
        if (dist <= radius + std::max(rk.halfSize.x, rk.halfSize.y) + 1.2) {
            hitAnyRock = true;
            rk.damage = std::clamp(rk.damage + 0.35 + 0.35 * power, 0.0, 1.0);
            const V blastFrom = impact + V{0.0, 0.0, 0.6};
            const V outDir = unit(rk.center - blastFrom + V{0.0, 0.0, 0.8});
            spawnRockDebris(debris, rk.center + V{0.0, 0.0, rk.halfSize.z * 0.45}, outDir, 9, power, true, rk.seed + seed);
        }
    }
    if (!hitAnyRock) {
        // 即使未直接砸中大岩柱，炎爆冲击波也会从地面土石中炸起 6 块飞溅碎岩。
        spawnRockDebris(debris, impact + V{0.0, 0.0, 0.25}, V{0.0, 0.0, 1.0}, 6, power * 0.85, true, seed);
    }

    // 焦化邻近树木树皮与年轮外圈。
    for (auto& tr : trees) {
        const double dist = std::hypot(tr.rootPos.x - impact.x, tr.rootPos.y - impact.y);
        if (dist <= radius + 3.2) {
            const double falloff = 1.0 - std::clamp(dist / (radius + 3.2), 0.0, 1.0);
            tr.charAmount = std::clamp(tr.charAmount + falloff * (0.45 + 0.35 * power), 0.0, 0.95);
            tr.stumpShake = std::max(tr.stumpShake, falloff * 0.85);
        }
    }
    return true;
}

// 生成焦土弹坑补丁高细分极坐标网格（深炭黑碳心 + 深褐湿润翻土内壁 + 暖褐碎土垄自然咬合草坪）。
// 严格收敛在物理低反照率区间并剔除泛白自发光，杜绝晨曦过曝下弹坑变成亮奶白平环。
inline void buildSoilCraterPatchMesh(const SoilCrater& c, flora::TreeMeshPart& out,
                                     const std::function<double(double, double)>& baseGroundFn = nullptr) {
    constexpr int rings = 20;
    constexpr int segs = 44;
    const double maxR = c.radius * 1.62;
    auto groundZ = [&](double x, double y) {
        return baseGroundFn ? baseGroundFn(x, y) : c.center.z;
    };
    auto craterDzAndColor = [&](double u, double ang, float& r, float& g, float& b) {
        const double rough = 0.80 + 0.34 * std::sin(ang * 13.0 + u * 11.0 + double(c.seed % 19))
                           * (0.5 + 0.5 * std::cos(ang * 7.0 - u * 8.0));
        double dz = 0.0;
        if (u < 0.88) {
            const double q = u / 0.88;
            dz -= c.depth * (1.0 - q * q) * (1.0 - q * q);
        }
        if (u >= 0.72 && u <= 1.56) {
            const double t = (u - 0.72) / 0.84;
            const double s = std::sin(t * pi);
            dz += c.rimHeight * s * s;
        }
        // 真实泥土物理分层色：焦黑炭化中心 -> 深褐湿润翻土 -> 暖暗黄褐碎土垄 -> 外缘草土融合暗绿褐。
        const double charW = (1.0 - flora::smoothTree((u - 0.24) / 0.44)) * c.scorch;
        const double rimW = flora::smoothTree((u - 0.62) / 0.34);
        const double edgeW = flora::smoothTree((u - 1.18) / 0.42);
        double rr = 0.072 * (1.0 - rimW) + 0.118 * rimW;
        double gg = 0.042 * (1.0 - rimW) + 0.078 * rimW;
        double bb = 0.022 * (1.0 - rimW) + 0.040 * rimW;
        rr = rr * (1.0 - edgeW) + 0.075 * edgeW;
        gg = gg * (1.0 - edgeW) + 0.098 * edgeW;
        bb = bb * (1.0 - edgeW) + 0.036 * edgeW;
        rr = rr * (1.0 - charW) + 0.018 * charW;
        gg = gg * (1.0 - charW) + 0.015 * charW;
        bb = bb * (1.0 - charW) + 0.014 * charW;
        r = float(std::clamp(rr * rough, 0.0, 0.25));
        g = float(std::clamp(gg * rough, 0.0, 0.22));
        b = float(std::clamp(bb * rough, 0.0, 0.18));
        // 坑内与土垄略微浮贴地表 0.04m 盖住底板草皮，外缘自然压入地表消除硬阶边。
        const double edgeFade = flora::smoothTree((u - 1.24) / 0.38);
        return dz + 0.045 * (1.0 - edgeFade) - 0.025 * edgeFade;
    };

    const uint32_t centerIdx = uint32_t(out.verts.size());
    {
        float r = 0, g = 0, b = 0;
        const double dz = craterDzAndColor(0.0, 0.0, r, g, b);
        const double gz = groundZ(c.center.x, c.center.y);
        // 极中心保留极其克制的微红余烬（A=3），绝不把弹坑中心冲成刺眼白块。
        out.verts.push_back({float(c.center.x), float(c.center.y), float(gz + dz),
                             0.f, 0.f, 1.f, 0.5f, 0.5f, 2u,
                             flora::packLinearToRGBA(std::min(1.0f, r + 0.16f), std::min(1.0f, g + 0.03f), b,
                                                     uint8_t(c.scorch > 0.6 ? 4 : 0)), 0.f, 0.f});
    }

    std::vector<uint32_t> prev;
    for (int ir = 1; ir <= rings; ++ir) {
        const double rad = maxR * (double(ir) / double(rings));
        const double u = rad / c.radius;
        std::vector<uint32_t> cur;
        cur.reserve(segs + 1);
        for (int ia = 0; ia <= segs; ++ia) {
            const double ang = 2.0 * pi * double(ia) / double(segs);
            const double wobble = 1.0 + 0.12 * std::sin(ang * 5.0 + double(c.seed % 13))
                                      + 0.07 * std::cos(ang * 9.0 - double(c.seed % 23))
                                      + 0.04 * std::sin(ang * 14.0 + u * 5.0);
            const double px = c.center.x + std::cos(ang) * rad * wobble;
            const double py = c.center.y + std::sin(ang) * rad * wobble;
            float r = 0, g = 0, b = 0;
            const double dz = craterDzAndColor(u, ang, r, g, b);
            const double gz = groundZ(px, py);
            // 近似法线由径向斜率决定，确保低角度阳光下凹坑和土垄立体分明。
            const double slope = (u < 0.88) ? (u / 0.88) * c.depth * 1.15 : (u < 1.18 ? -c.rimHeight : c.rimHeight) * 0.95;
            const V n = unit(V{-std::cos(ang) * slope, -std::sin(ang) * slope, 1.0});
            // 仅最内层极小斑块带微弱炭红余烬，外圈全部 A=0 纯哑光泥土。
            const uint8_t glowA = (u < 0.22 && c.scorch > 0.65 && std::sin(ang * 7.0 + u * 19.0) > 0.25) ? uint8_t(3) : uint8_t(0);
            if (glowA > 0) { r = std::min(0.42f, r + 0.20f); g = std::min(0.14f, g + 0.04f); }
            cur.push_back(uint32_t(out.verts.size()));
            out.verts.push_back({float(px), float(py), float(gz + dz),
                                 float(n.x), float(n.y), float(n.z),
                                 float(0.5 + 0.5 * std::cos(ang) * u / 1.62),
                                 float(0.5 + 0.5 * std::sin(ang) * u / 1.62),
                                 2u, flora::packLinearToRGBA(r, g, b, glowA), 0.f, 0.f});
        }
        if (ir == 1) {
            for (int ia = 0; ia < segs; ++ia) {
                out.indices.push_back(centerIdx);
                out.indices.push_back(cur[ia]);
                out.indices.push_back(cur[ia + 1]);
            }
        } else {
            for (int ia = 0; ia < segs; ++ia) {
                out.indices.push_back(prev[ia]); out.indices.push_back(cur[ia]); out.indices.push_back(cur[ia + 1]);
                out.indices.push_back(prev[ia]); out.indices.push_back(cur[ia + 1]); out.indices.push_back(prev[ia + 1]);
            }
        }
        prev.swap(cur);
    }
}

// 内部岩石表面有机扰动函数：模拟自然花岗岩/玄武岩的棱角切面与错位沉积岩理。
inline double rockSculptRadius(V dir, double damage, uint32_t seed) {
    const double s = double(seed % 97) * 0.37;
    // 多频 3D 非规则三角波折叠（杜绝整齐正弦条纹与平滑蛋形）。
    const double f1 = std::sin(dir.x * 2.7 + dir.y * 1.9 + s) * std::cos(dir.z * 2.3 - s * 0.5);
    const double f2 = std::sin(dir.x * 5.3 - dir.z * 4.1 + s * 1.3) * std::sin(dir.y * 4.8 + s * 0.7);
    const double f3 = std::cos(dir.x * 9.2 + dir.y * 7.6 - dir.z * 8.1 + s * 2.1);
    // 叠加局部削面平面效果，让岩石拥有真实硬朗折棱。
    double bevel = 1.0 + 0.22 * f1 + 0.11 * f2 + 0.05 * f3;
    bevel -= 0.09 * std::pow(std::abs(f1), 1.6);
    // 顶部微收尖，底部微外扩以便稳稳扎进泥土不悬空。
    if (dir.z < -0.25) bevel *= 1.12;
    if (dir.z > 0.35) bevel *= (0.94 - 0.26 * damage);
    // 炎爆破损后在向阳上侧凿出明显爆裂凹坑。
    if (damage > 0.1 && dir.x < 0.2 && dir.y < 0.25 && dir.z > -0.15) {
        bevel *= (1.0 - 0.34 * damage);
    }
    return std::clamp(bevel, 0.55, 1.32);
}

// 生成多细分不规则棱角花岗/玄武岩巨石与物理碎岩网格（彻底告别 Minecraft 光面方块！）。
// 朝天面带深翠苔藓，侧面为沉稳冷青灰玄武岩，受创断面暴露冷蓝灰新鲜结晶。
inline void buildRockBoxMesh(flora::TreeMeshPart& out, V center, V half, V angle,
                             float r, float g, float b, float cutR, float cutG, float cutB,
                             double damage, uint32_t seed) {
    const double cx = std::cos(angle.x), sx = std::sin(angle.x);
    const double cy = std::cos(angle.y), sy = std::sin(angle.y);
    const double cz = std::cos(angle.z), sz = std::sin(angle.z);
    auto rot = [&](V v) -> V {
        const V a{v.x, v.y * cx - v.z * sx, v.y * sx + v.z * cx};
        const V bb{a.x * cy + a.z * sy, a.y, -a.x * sy + a.z * cy};
        return {bb.x * cz - bb.y * sz, bb.x * sz + bb.y * cz, bb.z};
    };

    // 依据尺寸自适应细分度：大型巨石岩柱高细分雕出棱角与岩隙，小碎岩保持锐利轻量化棱面。
    const double maxDim = std::max({half.x, half.y, half.z});
    const int latSegs = maxDim > 0.8 ? 10 : 4;
    const int lonSegs = maxDim > 0.8 ? 16 : 7;

    std::vector<V> gridPos((latSegs + 1) * (lonSegs + 1));
    std::vector<V> gridDir((latSegs + 1) * (lonSegs + 1));
    for (int il = 0; il <= latSegs; ++il) {
        const double phi = -0.5 * pi + pi * double(il) / double(latSegs);
        const double cp = std::cos(phi), sp = std::sin(phi);
        for (int ia = 0; ia <= lonSegs; ++ia) {
            const double th = 2.0 * pi * double(ia % lonSegs) / double(lonSegs);
            const V dir{cp * std::cos(th), cp * std::sin(th), sp};
            const double sc = rockSculptRadius(dir, damage, seed);
            const V local{dir.x * half.x * sc, dir.y * half.y * sc, dir.z * half.z * sc};
            const size_t idx = size_t(il * (lonSegs + 1) + ia);
            gridPos[idx] = center + rot(local);
            gridDir[idx] = dir;
        }
    }

    // 按硬朗平面三角形独立输出顶点与面法线（flat/semi-faceted 棱角雕塑质感，杜绝软塌气球感！）。
    auto emitTri = [&](size_t i0, size_t i1, size_t i2) {
        const V p0 = gridPos[i0], p1 = gridPos[i1], p2 = gridPos[i2];
        const V n = unit(cross(p2 - p0, p1 - p0));
        if (length(n) < 0.2) return;
        const V avgDir = unit((gridDir[i0] + gridDir[i1] + gridDir[i2]) / 3.0);
        // 确定性裂隙与岩石风化杂色（严格控制在低反照率玄武/花岗岩区间）。
        const double grain = 0.78 + 0.36 * std::abs(std::sin(avgDir.x * 11.0 - avgDir.y * 9.0 + double(seed % 23)));
        const bool isCrackedFace = (damage > 0.14) && (avgDir.x < 0.18 && avgDir.y < 0.25 && avgDir.z > -0.15);
        float fr = r, fg = g, fb = b;
        if (isCrackedFace) {
            fr = cutR; fg = cutG; fb = cutB;
        } else {
            // 朝天面覆以自然深翠苔藓（仅大型岩柱及未剧烈烧焦的碎岩）。
            const double mossW = (maxDim > 0.8 ? 1.0 : 0.35) * flora::smoothTree((n.z - 0.56) / 0.26) * (1.0 - damage * 0.72);
            fr = float(std::clamp((fr * grain) * (1.0 - mossW) + 0.048 * mossW, 0.025, 0.22));
            fg = float(std::clamp((fg * grain) * (1.0 - mossW) + 0.105 * mossW, 0.025, 0.24));
            fb = float(std::clamp((fb * grain) * (1.0 - mossW) + 0.032 * mossW, 0.022, 0.22));
        }
        // 暗湿凹面压暗（模拟环境遮蔽岩缝）。
        const double ao = 0.65 + 0.35 * std::clamp((avgDir.z + 1.0) * 0.5, 0.0, 1.0);
        const uint32_t col = flora::packLinearToRGBA(float(fr * ao), float(fg * ao), float(fb * ao), 0);
        const uint32_t base = uint32_t(out.verts.size());
        for (const V& p : {p0, p1, p2}) {
            out.verts.push_back({float(p.x), float(p.y), float(p.z),
                                 float(n.x), float(n.y), float(n.z), 0.5f, 0.5f, 2u, col, 0.f, 0.f});
        }
        out.indices.push_back(base); out.indices.push_back(base + 1); out.indices.push_back(base + 2);
    };

    for (int il = 0; il < latSegs; ++il) {
        for (int ia = 0; ia < lonSegs; ++ia) {
            const size_t a = size_t(il * (lonSegs + 1) + ia);
            const size_t nb = a + 1;
            const size_t c = size_t((il + 1) * (lonSegs + 1) + ia);
            const size_t d = c + 1;
            if (il > 0) emitTri(a, c, d);
            if (il < latSegs - 1) emitTri(a, d, nb);
        }
    }
}

// 兼容回退爬山虎藤蔓网格生成器（当 Play/LivingVine.h 尚未落盘时提供完全一致的 4×2 UV 爬山虎网格）。
inline void buildFallbackVineMesh(const GrowthVine& v, flora::TreeMeshPart& out, bool atlas4x2 = true) {
    if (v.growth <= 0.02) return;
    const flora::detail::UVRect barkUV = flora::detail::barkRect(atlas4x2);
    const flora::detail::UVRect ivyUV = v.autumn ? flora::detail::canopyRect(3, 1, atlas4x2)
                                                 : flora::detail::canopyRect(2, 1, atlas4x2);
    const uint32_t stemRGBA = flora::packSRGB(0.54f, 0.44f, 0.30f, 0);
    const uint32_t leafRGBA = v.autumn ? (atlas4x2 ? flora::packSRGB(0.94f, 0.90f, 0.85f, 192) : flora::packSRGB(0.95f, 0.48f, 0.24f, 192))
                                       : flora::packSRGB(0.86f, 0.94f, 0.82f, 64);
    flora::TreeRng rng(v.seed);
    const int strands = 3;
    const int steps = std::max(6, int(std::lround(22.0 * v.growth)));
    const double curH = v.climbHeight * v.growth;

    for (int s = 0; s < strands; ++s) {
        const double baseAz = double(s) * (2.0 * pi / double(strands)) + rng.range(-0.35, 0.35);
        const double twist = rng.range(2.2, 3.6) * (s % 2 == 0 ? 1.0 : -1.0);
        V prev{};
        V fu{1.0, 0.0, 0.0}, fv{0.0, 1.0, 0.0};
        for (int i = 0; i <= steps; ++i) {
            const double t = double(i) / double(steps);
            const double az = baseAz + twist * t * v.growth;
            const double r = v.hostRadius + 0.045 + 0.025 * std::sin(t * 7.0 + s);
            const V pos = v.rootPos + V{std::cos(az) * r, std::sin(az) * r, curH * t};
            if (i > 0) {
                const double rad0 = 0.036 * (1.0 - 0.55 * double(i - 1) / double(steps));
                const double rad1 = 0.036 * (1.0 - 0.55 * t);
                flora::detail::emitPipeSegment(out, prev, pos, rad0, rad1, 5, barkUV,
                                               t * 2.0, 0.25, stemRGBA, false, uint64_t(v.seed),
                                               0.0f, float(t * 0.18), 0.0f, fu, fv,
                                               false, {}, {1, 0, 0}, 0.0);
                // 沿藤茎交错挂载大片心形/三裂爬山虎叶簇。
                const V outN = unit(V{std::cos(az), std::sin(az), 0.25});
                const double leafSize = (0.42 + 0.38 * std::sin(t * pi)) * (0.65 + 0.35 * v.growth);
                flora::detail::emitLeafCluster(out, pos + outN * 0.08, outN, leafSize,
                                               ivyUV, leafRGBA, float(0.15 + 0.35 * t), float(0.2 + 0.13 * i),
                                               rng, false, {}, {1, 0, 0}, 0.0);
            }
            prev = pos;
        }
    }
}

} // namespace ain::destruct
