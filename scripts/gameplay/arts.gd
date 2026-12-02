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
const LIST := [
	["流火","IGNIS","#ff9564","按住蓄力，松开发射火球。火焰会沿草地蔓延。"],
	["霜凝","FROST","#8edffe","按住喷出霜流。对准河面即可凝出能踩踏的冰。"],
	["风压","GALE","#a6dfce","按住蓄力，松开将面前的建筑构件和碎片吹飞。"],
	["繁花","BLOOM","#b7df82","按住催生花草。焦土可以重新开花。"],
	["炎爆","NOVA","#ffc07e","短蓄松开引爆；蓄满召下三颗陨星，依次击中瞄准点及两侧。"],
	["奇点","SINGULARITY","#caabff","按住维持黑洞，吸起附近的构件。松开将碎片弹出。"],
	["龙卷","TEMPEST","#83ded7","牵引风眼，先卷轻构件，再扯动近处重块。经过火场会卷起余烬。"],
	["时溯","CHRONOS","#f0d68d","轻点停住世界，再点恢复。长按倒拨最近发生的变化。"],
	["雷霆大斩","CLEAVE","#f1c2ff","点击进入时停。在画面上按住拖出斩线，松开切开建筑。右键取消。"]
]
static func tint(i: int) -> Color:
	return Color(LIST[i][2])
