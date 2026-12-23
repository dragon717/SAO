// 实机可破坏世界（树/土/山体）与年轮生长/时间/生长魔法/8键时溯回归测试。
// 零 UE 依赖，使用 clang++ -std=c++17 -O2 -Wall -Wextra -Werror 独立编译运行。

#include "Play/Play.h"
#include "Play/LivingVine.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <vector>

using namespace ain;
using namespace ain::play;
using namespace ain::flora;
using namespace ain::destruct;

namespace {
int gPassed = 0;

void expect(bool ok, const std::string& msg) {
    if (!ok) throw std::runtime_error("断言失败: " + msg);
    ++gPassed;
}

// 沿着极坐标采样断面的一条射线，精确统计深色秋材波谷（年轮环数）。
int countDarkRingsAlongRay(uint64_t seed, double ageYears, double windLean) {
    constexpr int samples = 4000;
    const double woodLimit = 0.935;
    int darkPeaks = 0;
    bool inDark = false;
    double ox = 0.0, oy = 0.0;
    ringPithOffset(seed, windLean, ox, oy);
    // 沿偏心髓心向外扫至树皮边界，覆盖完整的 [0, 1] 偏心归一化半径。
    for (int i = 1; i < samples; ++i) {
        const double t = double(i) / double(samples);
        const double nx = (ox + t * (1.0 - ox)) * 0.934;
        const double ny = oy * 0.934;
        const double woodR = eccentricRingRadius(nx / 0.935, ny / 0.935, seed, windLean);
        if (std::hypot(nx, ny) >= woodLimit || woodR >= 0.999) break;
        float r = 0, g = 0, b = 0;
        sampleRingColor(nx, ny, seed, ageYears, windLean, 0.0, r, g, b);
        const double lum = 0.299 * r + 0.587 * g + 0.114 * b;
        // 统计每一条清晰锐暗的秋材环（适配压暗至温润物理木色后的亮度阈值，跳过中心髓心）。
        if (woodR > 0.02 && lum < 0.11) {
            if (!inDark) {
                ++darkPeaks;
                inDark = true;
            }
        } else if (lum > 0.16) {
            inDark = false;
        }
    }
    return darkPeaks;
}

void testRingGrowthAndMonotonicity() {
    LivingTreeState young, mid, elder;
    young.genome = makeGenome(20261223ULL, TreeSpecies::Ginkgo, 2.0);
    mid.genome = makeGenome(20261223ULL, TreeSpecies::Ginkgo, 28.0);
    elder.genome = makeGenome(20261223ULL, TreeSpecies::Ginkgo, 120.0);

    const double h2 = treeHeightOf(young.genome);
    const double h28 = treeHeightOf(mid.genome);
    const double h120 = treeHeightOf(elder.genome);
    expect(h2 > 1.0 && h2 < h28 && h28 < h120, "树高随 age=2/28/120yr 必须严格单调递增");

    const double r2 = trunkBaseRadius(young.genome);
    const double r28 = trunkBaseRadius(mid.genome);
    const double r120 = trunkBaseRadius(elder.genome);
    expect(r2 > 0.02 && r2 < r28 && r28 < r120, "基部半径随 age=2/28/120yr 必须严格单调递增");

    expect(ringCountOf(young.genome) == 2, "2岁年轮环数应为2");
    expect(ringCountOf(mid.genome) == 28, "28岁年轮环数应为28");
    expect(ringCountOf(elder.genome) == 120, "120岁年轮环数应为120");

    // 校验 4x2 图集 UV 严格落在银杏 (0,1) 与老树皮 (3,0) 子格内部。
    const TreeMesh m2 = generateLivingTreeMesh(young, true);
    const TreeMesh m28 = generateLivingTreeMesh(mid, true);
    const TreeMesh m120 = generateLivingTreeMesh(elder, true);
    expect(m2.barkLeaf.indices.size() < m28.barkLeaf.indices.size() &&
           m28.barkLeaf.indices.size() < m120.barkLeaf.indices.size(),
           "真3D分枝与叶簇三角面随树龄增长递增");
    for (const auto& v : m28.barkLeaf.verts) {
        if (v.flags == 0u) {
            expect(v.u >= 0.749f && v.u <= 1.001f && v.v >= 0.0f && v.v <= 0.501f, "树皮UV必须落在(3,0)子格");
        } else if (v.flags == 1u) {
            expect(v.u >= 0.0f && v.u <= 0.251f && v.v >= 0.499f && v.v <= 1.001f, "银杏叶UV必须落在(0,1)子格");
        }
    }

    // 验证断面程序化年轮颜色的秋材暗环数随树龄严格递增（含偏心与春材/秋材锐利度）。
    const int d10 = countDarkRingsAlongRay(4242ULL, 10.0, 0.14);
    const int d25 = countDarkRingsAlongRay(4242ULL, 25.0, 0.14);
    expect(d10 >= 7 && d10 <= 11 && d25 > d10 + 10,
           "偏心同心年轮断面暗环数需匹配树龄并显著递增: d10=" + std::to_string(d10) + " d25=" + std::to_string(d25));
    std::cout << "[OK] 年轮生长单调性: h=" << h2 << "/" << h28 << "/" << h120
              << "m, r=" << r2 << "/" << r28 << "/" << r120 << "m, darkRings(10/25)=" << d10 << "/" << d25 << "\n";
}

void testChopAndTimeMagic() {
    LivingTreeState st;
    st.treeId = 1;
    st.genome = makeGenome(90909ULL, TreeSpecies::Maple, 36.0);
    st.rootPos = {2.0, 5.0, 0.0};

    expect(chopTree(st, 1.15, {0.0, 0.0, 1.0}, {1.0, 0.0, 0.0}), "砍树成功");
    expect(st.severed && !chopTree(st, 1.0, {0.0, 0.0, 1.0}, {1.0, 0.0, 0.0}), "已砍断树不可重复触发");

    const TreeMesh upright = generateLivingTreeMesh(st, true);
    expect(!upright.stumpCap.empty() && !upright.felledCap.empty() && !upright.felledBarkLeaf.empty(),
           "切断瞬间必须生成留地树桩年轮断面与倒落树冠两份几何");
    expect(upright.ringCount == 36, "树桩断面年轮精确等于 36");

    const double tipZ0 = upright.crownTipPos.z;
    for (int i = 0; i < 180; ++i) stepLivingTree(st, 1.0 / 60.0);
    expect(st.fallenAngle > 1.25 && st.fallSettled, "重力积分后树冠应倒地并静止");
    const TreeMesh fallen = generateLivingTreeMesh(st, true);
    expect(fallen.crownTipPos.z < tipZ0 * 0.45, "树冠顶端高度随倾倒大幅下落");

    // 焦化 + 反向时间魔法：应精确复原断树与焦黑。
    st.charAmount = 0.85;
    applyTimeMagic(st, -8.0);
    expect(!st.severed && st.charAmount < 0.01 && std::abs(st.genome.ageYears - 28.0) < 1e-6,
           "反向时间魔法应精确回退年轮并复原断树与焦黑");

    // 正向时间与生长魔法：快速催熟参天古木并推进藤蔓。
    applyGrowthMagic(st, 1.5, {0.2, 0.1, 1.0}, 1.0);
    applyTimeMagic(st, 80.0);
    expect(st.genome.ageYears > 110.0 && st.vineProgress > 0.4, "生长+时间魔法应暴长参天古木并推进藤蔓");
    std::cout << "[OK] 砍树年轮双几何、重力倾倒、焦黑碳化与双向时间/生长魔法\n";
}

void testSoilAndRockDestruction() {
    std::vector<SoilCrater> craters;
    std::vector<RockCluster> rocks;
    std::vector<RockDebris> debris;
    std::vector<LivingTreeState> trees;

    // 保护红线验证：南城墙内部禁止炸坑。
    const V protectedLocal{0.0, -300.0, 0.0}; // worldY = -4636 < -4455
    expect(!carveCraterAndRock(craters, rocks, debris, trees, protectedLocal, 3.0, 1.0, 1.0, true),
           "南城墙保护区必须拒绝破坏");

    RockCluster rk;
    rk.rockId = 7;
    rk.center = {10.0, 10.0, 0.0};
    rk.halfSize = {1.5, 1.2, 2.0};
    rocks.push_back(rk);

    const V blast{10.0, 10.0, 0.0};
    expect(carveCraterAndRock(craters, rocks, debris, trees, blast, 3.0, 1.1, 2.0, true), "合法区域应成功开坑碎岩");
    expect(craters.size() == 1 && debris.size() >= 6 && debris.size() <= 12, "击中山石应剥落6~12块碎岩刚体");

    double scorch = 0.0;
    const double dzCenter = sampleSoilDelta(craters, 10.0, 10.0, &scorch);
    const double dzRim = sampleSoilDelta(craters, 10.0 + 3.0 * 1.10, 10.0);
    expect(dzCenter < -0.35 && scorch > 0.85, "弹坑中心必须显著凹陷并焦黑碳化");
    expect(dzRim > 0.05, "弹坑边缘必须形成微隆起翻土土垄 rim");

    // 碎岩重力抛射后落地静止在弹坑凹面附近。
    for (int i = 0; i < 360; ++i) stepRockDebris(debris, 1.0 / 60.0, craters, nullptr);
    int restingCount = 0;
    for (const auto& d : debris) {
        const double groundZ = sampleSoilDelta(craters, d.pos.x, d.pos.y);
        expect(d.pos.z >= groundZ - 0.02, "碎岩不可穿透含弹坑凹陷的动态地形");
        if (d.resting) ++restingCount;
    }
    expect(restingCount == int(debris.size()), "所有碎岩在6秒内应自然弹跳停稳");
    TreeMeshPart craterMesh;
    buildSoilCraterPatchMesh(craters[0], craterMesh, nullptr);
    expect(!craterMesh.empty(), "动态弹坑补丁网格必须非空");
    std::cout << "[OK] 保护红线、弹坑凹陷(" << dzCenter << "m)/土垄(+" << dzRim << "m)、碎岩落地(" << restingCount << "块)\n";
}

void testRewindFullRestore() {
    World w;
    Session s;
    Command enter;
    enter.order = Order::Enter;
    s.advance(w, enter, 1.0 / 60.0);
    for (int i = 0; i < 160; ++i) s.advance(w, {}, 1.0 / 60.0);
    expect(s.mode == Entry::Field, "成功进入野外模式");

    // 布置 1 棵待砍大树 + 1 块巨石，并推进一小段时间拍下干净初态快照。
    LivingTreeState t;
    t.treeId = 101;
    t.genome = makeGenome(314159ULL, TreeSpecies::Broadleaf, 42.0);
    t.rootPos = {0.0, 4.0, 0.0};
    s.sim.trees.push_back(t);

    RockCluster rk;
    rk.rockId = 102;
    rk.center = {3.2, 5.0, 0.0};
    rk.halfSize = {1.2, 1.2, 1.8};
    s.sim.rocks.push_back(rk);

    for (int i = 0; i < 12; ++i) s.advance(w, {}, 1.0 / 60.0);
    // 重置历史缓冲区起点为“大树与巨石刚就位”的时刻，防止长按时溯倒退到进入场地前的空场景。
    s.history.clear();
    s.history.push_back({s.sim});
    s.historyClock = 0.0;
    const auto baseTrees = s.sim.trees;
    const auto baseCraters = s.sim.craters;
    const auto baseDebris = s.sim.debris;
    const auto baseVines = s.sim.vines;
    const double baseNow = s.sim.now;

    // 1. 雷闪砍断大树。
    s.cleaveTreesAndRocks({0.0, 0.0, 1.3}, unit({-0.6, 1.0, -0.05}), unit({0.6, 1.0, 0.08}));
    expect(s.sim.trees[0].severed, "雷闪必须切断大树");
    // 2. 繁花生长催生藤蔓与幼苗。
    s.applyBloomGrowthAt({3.2, 5.0, 0.0}, 4.5, {0, 0, 1}, 0.8);
    expect(!s.sim.vines.empty(), "生长魔法必须催生爬山虎藤蔓");
    // 3. 炎爆开坑碎岩。
    carveCraterAndRock(s.sim.craters, s.sim.rocks, s.sim.debris, s.sim.trees, {3.2, 5.0, 0.0}, 2.8, 1.0, s.sim.now, true);
    expect(!s.sim.craters.empty() && !s.sim.debris.empty(), "炎爆必须生成弹坑与碎岩");

    // 推进 0.8s 让树冠倾倒、碎岩飞落。
    for (int i = 0; i < 48; ++i) s.advance(w, {}, 1.0 / 60.0);
    expect(s.sim.trees[0].fallenAngle > 0.25, "推进期间树冠应物理倾倒");

    // 4. 真实按下 8 键（magic = 7, Element::Time）长按触发 Session::history 时溯倒放！
    Command pressTime;
    pressTime.choose = 7;
    pressTime.book = Tool::Spell;
    pressTime.press = true;
    s.advance(w, pressTime, 1.0 / 60.0);
    Command holdTime;
    for (int i = 0; i < 240; ++i) s.advance(w, holdTime, 1.0 / 60.0);
    Command relTime;
    relTime.release = true;
    s.advance(w, relTime, 1.0 / 60.0);

    // 断言 100% 数值级复原回初始快照！
    expect(s.sim.now <= baseNow + 0.09, "8键时溯后 sim.now 应回退到初态");
    expect(s.sim.trees.size() == baseTrees.size(), "8键时溯后树数量应恢复");
    expect(!s.sim.trees[0].severed && std::abs(s.sim.trees[0].fallenAngle) < 1e-9 &&
           std::abs(s.sim.trees[0].genome.ageYears - baseTrees[0].genome.ageYears) < 1e-9,
           "8键时溯后断树应飞回接桩且年轮精确复原");
    expect(s.sim.craters.empty() && baseCraters.empty(), "8键时溯后土坑应完全合拢");
    expect(s.sim.debris.empty() && baseDebris.empty(), "8键时溯后碎岩应完全归位消失");
    expect(s.sim.vines.empty() && baseVines.empty(), "8键时溯后生长藤蔓应完全收回");
    std::cout << "[OK] 8键时溯 Session::history 100% 数值级复原 (tree/rings/vines/craters/debris)\n";
}

void testLivingVineInterop() {
    // 验证与 @vine-master 的 LivingVine.h 协同复用零冲突。
    VineState vs;
    vs.vineId = 1;
    vs.rootPos = {1.3, 0.0, 0.0};
    vs.initialDir = {0.2, 0.8, 0.9};
    vs.genome.ageYears = 8.0;
    vs.genome.magicGrowth = 5.0;
    vs.currentLengthM = 4.0;
    auto query = [](const V& p) -> SurfaceSample {
        V rad{p.x, p.y, 0.0};
        double d = length(rad);
        V n = d > 1e-4 ? rad / d : V{1, 0, 0};
        return {n * 1.25 + V{0, 0, p.z}, n, true, p.z > 4.2, std::abs(d - 1.25)};
    };
    const VineMesh vm = generateVineMesh(vs, query);
    expect(!vm.verts.empty() && !vm.indices.empty(), "LivingVine.h 复用生成藤蔓应非空");
    std::cout << "[OK] LivingVine.h 协同接口无缝复用 verts=" << vm.verts.size() << "\n";
}
} // namespace

int main() {
    try {
        testRingGrowthAndMonotonicity();
        testChopAndTimeMagic();
        testSoilAndRockDestruction();
        testRewindFullRestore();
        testLivingVineInterop();
        std::cout << "ALL WorldMagicPlay checks passed (" << gPassed << " assertions)\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "FAIL: " << e.what() << "\n";
        return 1;
    }
}
