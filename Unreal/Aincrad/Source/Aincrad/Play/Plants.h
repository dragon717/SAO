#pragma once
#include "Regions.h"
#include <cstring>

namespace ain::plants {
// 梦幻国度全谱系生态植被物种编号：
// - 0..5, 7..10 全部挂载 M_Grove（MSM_TwoSidedFoliage 真次表面透光 + 分级风场 WPO）；
// - 6（ForestRock）挂载 M_Land 岩面槽位 4（不透明风化苔石）。
// 之所以保持 Placement 严格 48 字节定长，是为了 100% 兼容 Mac/VisionOS 双端流送协议且零内存膨胀。
enum Species : int32_t {
    Broadleaf = 0,       // 河谷与迎风坡苍翠古树
    Conifer = 1,         // 中高海拔与背风坡高山松柏
    MeadowGrass = 2,     // 漫山柔美丝绒草海与路缘草丛
    UnderstoryShrub = 3, // 林下耐阴与林缘开花灌丛
    WetlandReed = 4,     // 湖岸与星落溪流摇曳芦苇
    Wildflower = 5,      // 大片四色梦幻花海簇（薰衣草紫/樱粉/金盏黄/星辰蓝）
    ForestRock = 6,      // 林下与崖脚风化苔石（走 M_Land 岩面槽位）
    SakuraTree = 7,      // 樱粉花瀑古树（柔粉花冠 + 下垂花丝，拱廊/湖湾/浮空岛）
    GoldenTree = 8,      // 鎏金圣树（向阳金红/内冠暖橙，拱廊/山谷/浮空岛）
    WaterLily = 9,       // 浅滩浮水莲叶与睡莲花（翡翠湖湾与星落碧潭）
    GlowFlora = 10,      // 阴湿林下与崖壁石缝幽蓝/翡翠/暖金微发光荧光蕈与发光水晶草
    GinkgoTree = 11,     // 纯金扇形银杏乔木（塔阔伞形树冠，古道拱廊/湖湾倒影/浮空岛）
    MapleTree = 12,      // 绯红/橙红/琥珀掌状鸡爪槭枫树（山谷彩林/瀑布峡谷/凹岸斜倚/浮空岛）
    SpeciesCount = 13
};

// 将地表底色、群落/花色档位、受风暴露度与林下/拱廊标记压缩进 32-bit meta，
// 从而在不增大 Placement（48B）磁盘体量的前提下实现 RVT 式根部融合、花海分色与分级风场。
inline constexpr uint32_t packMeta(uint32_t groundRGB, uint32_t biomeHue, uint32_t windExposure, bool understory) {
    return (groundRGB & 0xFFFFFFu)
         | ((biomeHue & 0xFu) << 24)
         | ((windExposure & 0x7u) << 28)
         | (understory ? (1u << 31) : 0u);
}
inline constexpr uint32_t metaGroundRGB(uint32_t meta) { return meta & 0xFFFFFFu; }
inline constexpr uint32_t metaBiomeHue(uint32_t meta) { return (meta >> 24) & 0xFu; }
inline constexpr uint32_t metaWindExposure(uint32_t meta) { return (meta >> 28) & 0x7u; }
inline constexpr bool metaUnderstory(uint32_t meta) { return (meta >> 31) != 0u; }

// Little-endian，相对 play::origin 的局部米制坐标；meta 复用原 reserved 槽位以保持 ABI 零破坏。
struct Placement {
    V position;
    double height, yaw;
    int32_t species;
    uint32_t meta = 0;
};
struct PlantHeader {
    uint32_t magic = 0x31544c50, count = 0, checksum = 0, reserved = 0;
};
static_assert(sizeof(Placement) == 48 && sizeof(PlantHeader) == 16);

struct Placements {
    std::vector<Placement> items;
    bool load(const void* data, size_t bytes) {
        PlantHeader h;
        if (!data || bytes < sizeof(h)) return false;
        std::memcpy(&h, data, sizeof(h));
        auto src = static_cast<const unsigned char*>(data) + sizeof(h);
        bytes -= sizeof(h);
        if (h.magic != PlantHeader{}.magic || h.reserved || h.count > 1000000 ||
            bytes != sizeof(Placement) * h.count || play::region_file::digest(src, bytes) != h.checksum)
            return false;
        std::vector<Placement> result(h.count);
        if (bytes) std::memcpy(result.data(), src, bytes);
        for (const auto& p : result)
            if (!(length(p.position) < 1e6 && p.height > 0 && p.height < 1000 && std::isfinite(p.yaw)
                  && p.species >= Broadleaf && p.species < SpeciesCount))
                return false;
        items.swap(result);
        return true;
    }
};
} // namespace ain::plants
