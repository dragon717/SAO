#pragma once
#include "Space.h"
#include <string_view>
namespace ain {
// Structural parts stay editable. Material assignments are derived once,
// then shared between UE, Blender exports and inspection renders.
enum class Finish: unsigned char {
    Chalk=0, Pavers, Limestone, Hull, Bedrock, Meadow, Masonry, Timber, Road,
    Slate, Tile, Bronze, Glass, Lumen, Leaves, Water, DarkIron, Ruby, Inlay,
    Vault, Flag, FieldStone, BlueSlate, MetalTrim, Berry, FogGlass, LeavesGold,
    RoofRibs, Vine, Spring, Bark
};
inline Finish finishOf(const Part& part,const Tri& t){
    using F=Finish;
    std::string_view name=part.name;
    V p=(t.a+t.b+t.c)/3.;
    const double tone=t.tone;
    if(name=="F01.Wainway" || name=="F01.Supply" || name=="F01.FrontierGrass"){
        if(tone<.3)return F::Timber;
        if(tone<.43)return F::Road;
        if(tone<.50)return F::Meadow;
        if(tone<.60)return F::Leaves;
        if(tone<.69)return F::LeavesGold;
        if(tone<.81)return F::FieldStone;
        if(tone<.84)return F::DarkIron;
        return tone<.9?F::Flag:F::Chalk;
    }
    if(name=="F01.Lanterns"||name=="F01.ShopLamps")return tone>.89?F::Lumen:(tone<.28?F::DarkIron:F::Bronze);
    if(name=="F01.BellBronze"||name=="F01.Balustrade") return tone>.61?F::Limestone:F::Bronze;
    if(name=="F01.PierSculpture")return tone<.39?F::Bronze:F::Limestone;
    if(name=="F01.Boxwood")return F::Leaves;
    if(name=="F01.Seal")return tone>.8?F::Glass:(tone>.55?F::Inlay:F::Bronze);
    if(name=="F01.MillIslet")return tone>.907?F::Lumen:(tone<.198?F::FogGlass:(tone<.33?F::Tile:F::Limestone));
    if(name=="F01.ShoreCliff")return tone>.69?F::Meadow:F::FieldStone;
    if(name=="F01.IslandTrees")return tone==.28?F::Bark:F::Leaves;
    if(name=="F01.Inscription")return tone>.82?F::Glass:(tone<.401?F::BlueSlate:F::Inlay);
    if(name=="F01.YardTrees")return tone<.25?F::Bark:F::Leaves;
    if(name=="F01.ShopSigns"){
        if(p.z>2.66)return tone<.34?F::Timber:(tone<.48?F::Flag:F::Inlay);
        if(p.z>1.18)return F::Leaves;
        return tone>.60?F::Bronze:F::Flag;
    }
    if(name=="F01.Ashlar")return tone>.70?F::Bronze:(tone<.3?F::DarkIron:F::BlueSlate);
    if(name=="F02.Lattice")return tone>.41?F::Bronze:F::Flag;
    if(name=="F01.Yews" || name=="F02.Copse")return tone<.249?F::Bark:(tone>.64?F::LeavesGold:F::Leaves);
    if(name=="F02.Fell")return tone>.79?F::Leaves:F::FieldStone;
    if(name=="F01.GateLintel")return tone>.49?F::Bronze:F::DarkIron;
    if(name=="Basal.Entrance")return tone>.51?F::MetalTrim:F::Hull;
    if(name=="F01.NoonWindow")return tone>.895?F::Lumen:(tone>.83?F::Glass:F::Bronze);
    if(name=="F01.Plate" || name=="F02.Plate" || name=="F03.Plate"){
        if(std::abs(p.z-100.)<.01||std::abs(p.z-(100.+levelRise))<.01)return F::Vault;
        if(name=="F01.Plate" && std::abs(p.z)<.005)return F::Pavers;
        if(name=="F02.Plate" && std::abs(p.z-levelRise)<.005)return F::Limestone;
        return F::Hull;
    }
    if(name=="Rock.Hanging")return F::Bedrock;
    if(name=="F100.Citadel")return p.z>11280.?F::Ruby:F::Hull;
    if(name=="Basal.Spokes")return tone>.43 || p.z>300 ? F::MetalTrim : F::Hull;
    if(name=="Basal.Drum" || name=="Basal.Ribs" || name.find("Shell.")==0 ||
        name.find(".Eave")!=name.npos || part.floor>=3)return tone>.56?F::MetalTrim:F::Hull;
    if(name=="F01.ForumPaving")return tone<.41?F::Inlay:F::Pavers;
    if(name=="F01.Transfer")return p.z>1.77 && tone>.59?F::Glass:(tone<.56?F::Bronze:F::Limestone);
    if(name=="F01.PalaceVault"){
        if(tone>.475)return F::RoofRibs;
        return tone<.28?F::Slate:F::DarkIron;
    }
    if(name=="F01.Clock"){
        if(p.z>15.93)return F::Tile;
        if(p.z>10.24 && p.z<13.25)return tone<.3?F::DarkIron:(tone>.66?F::Inlay:F::Masonry);
        return tone<.42?F::Bronze:F::Limestone;
    }
    if(name=="F01.Stela")return tone>.89?F::Lumen:(tone<.25?F::DarkIron:F::Inlay);
    if(tone>=.895)return F::Lumen;
    if(name=="F01.Palace"||name=="F01.IronGate"){
        if(tone<.19)return F::DarkIron;
        if(tone<.38)return F::BlueSlate;
        if(tone>.57 && p.z>8)return F::Bronze;
        return F::Masonry;
    }
    if(name=="F01.Avenue"){
        if(p.z<.02)return F::Pavers;
        if(std::abs(p.x)>8.51&&std::abs(p.x)<12.51 && p.z>1.1)return F::Leaves;
        if(std::abs(p.x)>14. || tone<.3)return F::Timber;
        return F::Limestone;
    }
    if(name=="F01.WaterCourt" && std::abs(tone-.34)<.001)return F::Water;
    if(name=="F01.Jetty")return tone>.57?F::Bronze:(tone<.32?F::Bark:F::Timber);
    if(name=="F01.Lakeside")return F::FieldStone;
    if(name=="F01.Reeds")return tone>.70?F::Timber:(tone>.50?F::LeavesGold:F::Leaves);
    if(name=="F01.Lake" || name=="F01.River")return F::Water;
    if(name=="F01.Terrain"){
        // 按地形网格编码的气候/坡度/道路/白沙河床 tone 区间映射地表材质，区间严格避开 >=0.895 的 Lumen。
        if(tone<.22)return F::Bedrock;     // 陡崖玄武露岩
        if(tone<.34)return F::FieldStone;  // 风化碎石坡与碎石路肩
        if(tone<.52)return F::Meadow;      // 缓坡草甸/山体（由 M_Land 逐像素平滑过渡露岩、湿岸与雪线）
        if(tone<.68)return F::Pavers;      // 主干道升级为青石板/卵石古道（cobblestone_floor_08）
        if(tone<.84)return F::Road;        // 白沙鹅卵石河床与翡翠浅滩底质（gravelly_sand + M_Land 白沙湿润提亮）
        return F::Spring;                  // 湿润青苔草滩
    }
    if(name=="F01.StoneBridge"){
        // L2 星落三孔青石拱桥：桥面走青石板，拱券与护栏走风化石材与石砌墙，点缀青铜铆饰与青蓝符文。
        if(tone>=.895)return F::Lumen;
        if(tone>=.76)return F::Glass;
        if(tone>=.62)return F::Bronze;
        if(tone>=.48)return F::Pavers;
        if(tone>=.34)return F::Limestone;
        return F::Masonry;
    }
    if(name=="F01.RoadLanterns"){
        // L1 古道与 L2 桥头符文水晶灯柱：暖金晶石灯芯(Lumen)、青蓝符文带(Glass)、青铜灯架、锻铁与石柱。
        if(tone>=.895)return F::Lumen;
        if(tone>=.78)return F::Glass;
        if(tone>=.62)return F::Bronze;
        if(tone<.26)return F::DarkIron;
        if(tone<.42)return F::FieldStone;
        return F::Limestone;
    }
    if(name=="F01.DreamWonders"){
        // 梦幻奇观（L3 瀑布峭岩晶簇、L5 天穹巨石拱门、L6 浮空晶石群岛）：苔藓顶面+层理绝壁+青蓝发光晶脉。
        if(tone>=.895)return F::Lumen;
        if(tone>=.76)return F::Glass;
        if(tone>=.60)return F::Meadow;
        return tone<.28?F::Bedrock:F::FieldStone;
    }
    if(name=="F01.CliffOutcrops"){
        // 3D 山体崖岩露头：平缓顶面允许覆薄苔草，陡峭立面按层理映射为玄武岩与风化岩。
        if(tone>.72)return F::Meadow;
        return tone<.32?F::Bedrock:F::FieldStone;
    }
    if(name=="F01.RoadVerge"){
        // 岔路青石古道与主/岔路碎石路肩：>=0.48 保持与主干道同质感的青石板 Pavers，其余为风化碎石 FieldStone。
        return tone>=.48?F::Pavers:F::FieldStone;
    }
    if(name=="F01.FirWood"||name=="F01.HighRoad"){
        if(tone>.394)return F::FieldStone;
        if(tone<.24)return F::Bedrock;
        return tone==.28?F::Bark:F::Leaves;
    }
    if(name=="F02.Windbreak"||name=="F01.NorthPass")return F::FieldStone;
    if(name=="F02.Meridian"){
        if((std::abs(tone-.45)<.001 || std::abs(tone-.79)<.001) && std::hypot(p.x,p.y-4953)<.8 && p.z>111.3)return F::Glass;
        if(std::hypot(p.x,p.y-4953)<3. && p.z>110.0)return F::Bronze;
        return tone<.42?F::Bronze:F::Limestone;
    }
    if(name=="F01.Market"){
        if(tone>.865)return F::Pavers;
        if(tone>.84)return F::DarkIron;
        if(tone>.82)return F::Leaves;
        if(tone>.81)return F::BlueSlate;
        if(tone>.80)return F::Chalk;
        if(tone>.78)return F::Tile;
        if(p.z>1.08&&p.z<1.37&&tone>.49)return F::Berry;
        if(p.z>4.36)return F::Flag;
        if(p.z>2.53&&p.z<3.89)return tone>.60?F::Chalk:F::Flag;
        if(p.z>1.35&&p.z<1.84&&tone>.49)return F::Berry;
        return F::Timber;
    }
    if(name=="F01.SouthTown"||name=="F01.InnerBlocks"||name=="F01.Shopfronts"||name=="F01.Tolbana"){
        if(tone>.813)return tone>.82?F::Berry:F::Leaves;
        if(tone<.159)return F::FogGlass;
        if(tone<.20)return F::DarkIron;
        if(tone<.239)return F::Timber;
        if(tone<.41 && p.z>4.95)return F::Tile;
        return tone<.40?F::Timber:F::Limestone;
    }
    if(name=="F01.Forum" || name=="F01.PortalWings"){
        if(tone<.26 && p.z>4.9)return F::Flag;
        if(tone<.32)return F::DarkIron;
        if(tone<.48)return F::Masonry;
        if(tone>.76)return F::Inlay;
        return F::Limestone;
    }
    if(name=="F01.Labyrinth"||name=="F01.NorthFrame")return tone<.4?F::DarkIron:F::BlueSlate;
    if(name=="F01.UpperBays"||name=="F01.Ascension"||name=="F01.StairWalls"||name=="F01.Clerestory"||
       name=="F01.LandingBays"||name=="F01.StairReveal"){
        if(tone>.67 || tone<.33)return F::Bronze;
        return tone<.50?F::BlueSlate:F::Limestone;
    }
    return tone<.34?F::Timber:F::Limestone;
}
} // namespace ain
