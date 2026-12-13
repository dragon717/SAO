extends RefCounted

# Slots follow the nine-spell sandbox visible in the later recording.
const FIRE := 0
const FROST := 1
const WIND := 2
const GROWTH := 3
const EXPLOSION := 4
const SINGULARITY := 5
const TORNADO := 6
const TIME := 7
const CLEAVE := 8
const WATER := 9
const LIST := [
	["流火","IGNIS","#ff7a1c","按住蓄力，松开发射火球。火焰会沿草地蔓延。"],
	["霜凝","FROST","#9fe6ff","按住喷出霜流。对准河面即可凝出能踩踏的冰。"],
	["风压","GALE","#dffff0","按住蓄力，松开将面前的建筑构件和碎片吹飞。"],
	["繁花","BLOOM","#7dff5a","按住催生花草。焦土可以重新开花。"],
	["炎爆","NOVA","#ff4a1c","短蓄松开引爆；蓄满召下三颗陨星，依次击中瞄准点及两侧。"],
	["奇点","SINGULARITY","#a06bff","按住维持黑洞，吸起附近的构件。松开将碎片弹出。"],
	["龙卷","TEMPEST","#8fe0e4","牵引风眼，先卷轻构件，再扯动近处重块。经过火场会卷起余烬。"],
	["时溯","CHRONOS","#ffd98a","轻点停住世界，再点恢复。长按倒拨最近发生的变化。"],
	["雷闪","CLEAVE","#fff1c9","点击进入时停。在画面上按住拖出斩线，松开切开建筑。右键取消。"],
	["凝水","AQUA","#51d7ff","按住聚水，瞄准后松开泼出。扑灭火焰、浸湿毛束，再用霜凝结冰。"]
]
static func tint(i: int) -> Color:
	return Color(LIST[i][2])
