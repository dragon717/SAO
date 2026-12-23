#include "Play/Plants.h"
#include "Play/Draw.h"
#include "Spatial/Finish.h"
#include "Spatial/Climate.h"
#include <array>
#include <cstdio>
#include <fstream>
#include <map>
using namespace ain;
using namespace ain::play;
using namespace ain::play::region_file;
namespace {
using Key = std::array<int, 5>;
struct Batch { std::vector<Paint> mesh; std::vector<Facet> physics; };
std::map<Key, Batch> bins;
Point point(V p) { return {float(p.x), float(p.y), float(p.z)}; }
Key key(Kind k, V pos, double size) {
    return {int(k), int(std::floor(pos.x / size)), int(std::floor(pos.y / size)), int(std::floor(pos.z / size)), int(size)};
}
void add(const Tri& t, Kind kind, int shade, double metres) {
    V p = (t.a + t.b + t.c) / 3.;
    bins[key(kind, p, metres)].mesh.push_back({point(t.a - origin), point(t.b - origin), point(t.c - origin), float(t.tone), shade});
}
plants::Placements placements;

// 剥离 World/Model 中已登记为实例化植被的装饰面，同时透传或补全 32-bit 生态 meta：
// - F01.Biome* 由 BiomeFlora.cpp 按精准预算与群落梯度生成，直接全量透传不抽稀；
// - NorthFields.Bracken 与 F01.FrontierGrass 等旧高密单叶草按距离分级保真，避免单点过密。
std::vector<unsigned char> replacements(const Part& part, V offset, bool enabled) {
    if (!enabled || part.plants.empty()) return {};
    std::vector<unsigned char> skip(part.tris.size());
    const bool isBiomePart = part.name.find("F01.Biome") == 0;
    const bool isFrontierGrass = part.name == "F01.FrontierGrass";
    size_t previous = 0, clump = 0;
    for (const auto& r : part.plants) {
        if (r.first < previous || r.first >= r.end || r.end > skip.size())
            throw std::runtime_error("Invalid plant span");
        previous = r.end;
        std::fill(skip.begin() + r.first, skip.begin() + r.end, 1);
        V p = r.position - offset;
        if (!isBiomePart && r.species == plants::MeadowGrass) {
            const size_t stride = isFrontierGrass ? 3 : (length(p) < 9. ? 2 : 5);
            if (clump++ % stride) continue;
            if (isFrontierGrass) {
                // 过滤旧版 F01.FrontierGrass 落在青石板古道或星落溪流内的零星草簇，保证路面与河道 100% 净空
                const V wp = p + origin;
                const auto rqRoad = land::roadQuery(wp.x, wp.y);
                const auto rqRiv = land::riverQuery(wp.x, wp.y);
                if (rqRoad.dist < rqRoad.halfWidth + 0.20 || rqRiv.dist < rqRiv.halfWidth + 0.45) continue;
            }
        }
        uint32_t meta = r.meta;
        if (meta == 0) {
            const V wp = p + origin;
            const uint32_t groundRGB = land::groundTintRGB(wp.x, wp.y);
            const uint32_t hue = (r.species == plants::Conifer) ? 13u : 5u;
            const uint32_t windExp = (r.species == plants::UnderstoryShrub) ? 2u : 4u;
            meta = plants::packMeta(groundRGB, hue, windExp, false);
        }
        placements.items.push_back({p, r.height, r.yaw, r.species, meta});
    }
    return skip;
}

void collect(bool replace) {
    World w;
    build(w);
    for (auto ref : w.faces) {
        const Tri& t = w.parts[ref.part].tris[ref.index];
        double span = std::max({length(t.a - t.b), length(t.b - t.c), length(t.a - t.c)});
        double size = span > 700. ? 20000. : span > 42. ? 256. : span > 9. ? 96. : 12.;
        bins[key(Solid, (t.a + t.b + t.c) / 3., size)].physics.push_back({t.a, t.b, t.c});
    }
    for (const auto& part : w.parts) {
        auto& n = part.name;
        if ((part.floor != 1 && part.floor != 2) || n.find("Basal.") == 0 || n.find("Shell.") == 0) continue;
        auto skip = replacements(part, origin, replace);
        for (size_t j = 0; j < part.tris.size(); j++) {
            if (!skip.empty() && skip[j]) continue;
            const auto& t = part.tris[j];
            V p = (t.a + t.b + t.c) / 3.;
            int shade = int(finishOf(part, t));
            if (n == "F01.Terrain" && inPond(p - origin)) shade = 5;
            double area = length(cross(t.b - t.a, t.c - t.a)) * .5;
            if (n == "F01.Plate" || n == "F02.Plate") {
                if (n == "F02.Plate" && cross(t.b - t.a, t.c - t.a).z < 0) continue;
                bins[{Slab, part.floor, 0, 0}].mesh.push_back({point(t.a - origin), point(t.b - origin), point(t.c - origin), float(t.tone), shade});
            } else if (n == "F01.Terrain" || n == "F01.Lake" || n == "F01.River" || n == "F01.Ascension" || n == "F02.StairLanding") {
                // F01.River 与 F01.Lake 同入 Ground 远景流送页，防止高空俯冲镜头中星落溪流过早剔除
                add(t, Ground, shade, n == "F01.Ascension" ? 16. : 256.);
            } else if (n == "F01.DreamWonders" || n == "F01.StoneBridge") {
                // 巨石拱门、浮空晶石群岛与青石拱桥划入 Skyline/Structure 保证中远景全程常驻可见
                add(t, area > 2.5 ? Skyline : Structure, shade, area > 2.5 ? 1024. : 96.);
            } else if (area > 16.) {
                add(t, Skyline, shade, 1024.);
            } else if (area > .32) {
                add(t, Structure, shade, 48.);
            } else {
                add(t, Detail, shade, 12.);
            }
        }
    }
    Model g;
    scenery(g);
    for (auto& part : g.w.parts) {
        auto skip = replacements(part, {}, replace);
        int i = 0;
        size_t runEnd = 0, runStart = 0;
        for (size_t j = 0; j < part.tris.size(); j++) {
            if (!skip.empty() && skip[j]) continue;
            auto t = part.tris[j];
            if (j == runEnd) {
                runStart = j;
                do { ++runEnd; } while (runEnd < part.tris.size() && part.tris[runEnd].tone == t.tone);
            }
            bool grass = part.name == "NorthFields.Bracken";
            if (!replace && grass && ((i++ / 9) % 3 != 0) && t.a.y > 8.) continue;
            bool leaf = part.name == "NorthFields.Windbreak" && runEnd - runStart == 3;
            t.a = t.a + origin;
            t.b = t.b + origin;
            t.c = t.c + origin;
            add(t, grass ? Grass : leaf ? Leaves : Detail, int(t.tone), grass ? 2. : leaf ? 6. : 16.);
        }
    }
}
template<class T>
void append(std::ofstream& out, std::vector<RegionPage>& pages, Kind k, const std::vector<T>& src) {
    for (size_t start = 0; start < src.size(); start += capacity) {
        RegionPage p;
        p.kind = k;
        p.offset = uint64_t(out.tellp());
        p.count = uint32_t(std::min<size_t>(capacity, src.size() - start));
        for (size_t j = start; j < start + p.count; j++) {
            auto f = src[j];
            for (auto a : {f.a, f.b, f.c}) {
                if constexpr (std::is_same_v<T, Paint>) p.box.extend(a.vec() + origin);
                else p.box.extend(a);
            }
        }
        p.checksum = digest(src.data() + start, sizeof(T) * p.count);
        out.write(reinterpret_cast<const char*>(src.data() + start), sizeof(T) * p.count);
        pages.push_back(p);
    }
}
} // namespace

int main(int argc, char** argv) {
    if (argc != 2 && argc != 3) return 2;
    if (argc == 3 && std::string(argv[1]) == argv[2]) return 2;
    collect(argc == 3);
    if (argc == 3) {
        plants::PlantHeader ph;
        ph.count = uint32_t(placements.items.size());
        size_t bytes = ph.count * sizeof(plants::Placement);
        ph.checksum = digest(placements.items.data(), bytes);
        std::ofstream plantsOut(argv[2], std::ios::binary);
        plantsOut.exceptions(std::ios::badbit | std::ios::failbit);
        plantsOut.write(reinterpret_cast<const char*>(&ph), sizeof(ph));
        plantsOut.write(reinterpret_cast<const char*>(placements.items.data()), bytes);
        plantsOut.close();

        std::array<uint32_t, plants::SpeciesCount> counts{};
        for (const auto& item : placements.items) {
            if (item.species >= 0 && item.species < plants::SpeciesCount) ++counts[size_t(item.species)];
        }
        printf("%u plants (broadleaf=%u conifer=%u grass=%u shrub=%u reed=%u flower=%u rock=%u sakura=%u golden=%u lily=%u glow=%u ginkgo=%u maple=%u)\n",
               ph.count, counts[0], counts[1], counts[2], counts[3], counts[4], counts[5],
               counts[6], counts[7], counts[8], counts[9], counts[10], counts[11], counts[12]);
    }
    // Merge sparse neighbouring bins. Keep dense pages spatially narrow.
    std::map<Key, Batch> packed;
    for (auto& entry : bins) {
        auto id = entry.first;
        auto& source = entry.second;
        if (source.mesh.size() + source.physics.size() < 80 && id[4] > 0 && id[4] <= 96) {
            for (int j = 1; j < 4; j++) id[j] = int(std::floor(id[j] / 4.));
            id[4] *= -4;
        }
        auto& dest = packed[id];
        dest.mesh.insert(dest.mesh.end(), source.mesh.begin(), source.mesh.end());
        dest.physics.insert(dest.physics.end(), source.physics.begin(), source.physics.end());
    }
    bins.swap(packed);
    packed.clear();
    Header h;
    for (auto& entry : bins) {
        size_t n = entry.second.physics.size() + entry.second.mesh.size();
        h.count += uint32_t((n + capacity - 1) / capacity);
    }
    std::ofstream out(argv[1], std::ios::binary);
    out.exceptions(std::ios::badbit | std::ios::failbit);
    out.seekp(sizeof(h) + sizeof(RegionPage) * h.count);
    std::vector<RegionPage> pages;
    for (auto& entry : bins) {
        auto k = Kind(entry.first[0]);
        append(out, pages, k, entry.second.physics);
        append(out, pages, k, entry.second.mesh);
    }
    if (pages.size() != h.count) return 3;
    h.bytes = uint64_t(out.tellp());
    h.checksum = digest(pages.data(), sizeof(RegionPage) * h.count);
    out.seekp(0);
    out.write(reinterpret_cast<const char*>(&h), sizeof(h));
    out.write(reinterpret_cast<const char*>(pages.data()), sizeof(RegionPage) * h.count);
    out.close();
    printf("%u pages, %llu bytes\n", h.count, (unsigned long long)h.bytes);
}
