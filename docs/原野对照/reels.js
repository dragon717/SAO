window.REELS = [
 {
  "group": "actor",
  "cat": "角色实机",
  "id": "linkStart",
  "name": "连接原野 · 脚下到远山",
  "file": "film/角色/连接原野·沉浸开场.mp4",
  "seconds": 15.6,
  "start": 0,
  "fps": 30,
  "poster": "角色/边界来客.jpg",
  "plate": "角色/从脚边到原野.jpg",
  "detail": "Mac 上用模拟头部追踪驱动 Mobile 渲染。黑色区域留给系统合成现实背景。两群煤球跑近，确认后接入原野，地名留在空中。",
  "assets": [
   "scripts/world/meadow_arrival.gd",
   "shaders/arrival_ground.gdshader",
   "art/characters/dust_guest.glb",
   "scripts/world/world_link.gd",
   "shaders/link_start.gdshader",
   "art/sound/link_start.wav",
   "scripts/world/field_words.gd"
  ],
  "segments": [
   [
    "脚下",
    0.16
   ],
   [
    "第一拨",
    1.77
   ],
   [
    "第二拨",
    3.94
   ],
   [
    "确认",
    7.27
   ],
   [
    "光束",
    8.3
   ],
   [
    "白线",
    9.96
   ],
   [
    "着色",
    11.03
   ],
   [
    "立体字",
    12.93
   ]
  ],
  "links": [
   [
    "光束",
    "fig/角色/蓝色光束.jpg"
   ],
   [
    "白线",
    "fig/角色/白线原野.jpg"
   ],
   [
    "地名",
    "fig/角色/原野立体字.jpg"
   ],
   [
    "检查记录",
    "checks/开场与菜单.txt"
   ]
  ],
  "score": false
 },
 {
  "group": "actor",
  "cat": "角色实机",
  "id": "menuRoute",
  "name": "浮空菜单 · 返回设置",
  "file": "film/角色/系统设置与试映.mp4",
  "seconds": 10,
  "start": 0,
  "fps": 60,
  "poster": "角色/系统设置.jpg",
  "plate": "角色/玻璃与菜单.jpg",
  "detail": "从标题页直接进入，打开浮空菜单，点齿轮进入 System。试映只在这里出现。调整厚度后返回原分类。对照图上排是桌面，下排是模拟头显。",
  "assets": [
   "scripts/ui/interface.gd",
   "scripts/ui/glass_layer.gd",
   "shaders/liquid_field.gdshaderinc",
   "shaders/liquid_spatial.gdshader",
   "shaders/liquid_passthrough.gdshader",
   "scripts/xr/meadow_xr.gd",
   "scripts/xr/hand_interaction.gd"
  ],
  "segments": [
   [
    "标题",
    0.67
   ],
   [
    "进入",
    1.45
   ],
   [
    "个人",
    2.8
   ],
   [
    "设置",
    4.53
   ],
   [
    "折射",
    6.58
   ],
   [
    "返回",
    9.26
   ]
  ],
  "links": [
   [
    "标题",
    "fig/角色/标题页.jpg"
   ],
   [
    "设置入口",
    "fig/角色/设置入口.jpg"
   ],
   [
    "空间菜单",
    "fig/角色/空间设置.jpg"
   ],
   [
    "折射",
    "fig/角色/厚底透镜.jpg"
   ],
   [
    "检查记录",
    "checks/开场与菜单.txt"
   ]
  ],
  "score": false
 },
 {
  "group": "actor",
  "cat": "角色实机",
  "id": "skirt",
  "name": "裙摆与扫帚 · 环拍对照",
  "file": "film/角色/裙摆与扫帚.mp4",
  "seconds": 8,
  "start": 0,
  "fps": 30,
  "poster": "角色/裙摆与扫帚新.jpg",
  "plate": "角色/裙摆与扫帚.jpg",
  "detail": "左为修改前，右为修改后。同机位环绕一圈，最后两秒改变高度。后摆在木杆上方拱起，左右布片随着转弯分开再回落。",
  "assets": [
   "art/characters/broom_guest.glb",
   "scripts/world/visitors.gd",
   "shaders/guests.gdshader",
   "art/music/ford.mp3"
  ],
  "segments": [
   [
    "起点",
    0
   ],
   [
    "90°",
    1.5
   ],
   [
    "180°",
    3
   ],
   [
    "270°",
    4.5
   ],
   [
    "360°",
    6
   ],
   [
    "后侧接触",
    7.23
   ]
  ],
  "links": [
   [
    "三处对照",
    "fig/角色/来客修改.jpg"
   ],
   [
    "检查记录",
    "checks/开场与菜单.txt"
   ]
  ],
  "score": true,
  "pairedGuests": true
 },
 {
  "group": "actor",
  "cat": "角色实机",
  "id": "soot",
  "name": "煤球绒毛 · 环拍对照",
  "file": "film/角色/煤球绒毛.mp4",
  "seconds": 8,
  "start": 0,
  "fps": 30,
  "poster": "角色/煤球绒毛新.jpg",
  "plate": "角色/煤球绒毛.jpg",
  "detail": "左为修改前，右为修改后。同机位环绕一圈，最后两秒改变高度。从侧面转到顶面，看轮廓和毛根分布。",
  "assets": [
   "art/characters/dust_guest.glb",
   "scripts/world/visitors.gd",
   "shaders/guests.gdshader",
   "art/music/ford.mp3"
  ],
  "segments": [
   [
    "起点",
    0
   ],
   [
    "90°",
    1.5
   ],
   [
    "180°",
    3
   ],
   [
    "270°",
    4.5
   ],
   [
    "360°",
    6
   ],
   [
    "俯视",
    7.23
   ]
  ],
  "links": [
   [
    "三处对照",
    "fig/角色/来客修改.jpg"
   ],
   [
    "检查记录",
    "checks/开场与菜单.txt"
   ]
  ],
  "score": true,
  "pairedGuests": true
 },
 {
  "group": "actor",
  "cat": "角色实机",
  "id": "hearthFace",
  "name": "火焰与表情 · 环拍对照",
  "file": "film/角色/火焰与表情.mp4",
  "seconds": 8,
  "start": 0,
  "fps": 30,
  "poster": "角色/火焰与表情新.jpg",
  "plate": "角色/火焰与表情.jpg",
  "detail": "左为修改前，右为修改后。同机位环绕一圈，最后两秒改变高度。看眼周轮廓和连成一体的焰心，最后从下面看底部。",
  "assets": [
   "art/characters/ember_guest.glb",
   "scripts/world/visitors.gd",
   "shaders/guests.gdshader",
   "scripts/gameplay/lantern_flight.gd",
   "shaders/palm_ember.gdshader",
   "art/music/ford.mp3"
  ],
  "segments": [
   [
    "起点",
    0
   ],
   [
    "90°",
    1.5
   ],
   [
    "180°",
    3
   ],
   [
    "270°",
    4.5
   ],
   [
    "360°",
    6
   ],
   [
    "底部",
    7.23
   ]
  ],
  "links": [
   [
    "三处对照",
    "fig/角色/来客修改.jpg"
   ],
   [
    "检查记录",
    "checks/开场与菜单.txt"
   ]
  ],
  "score": true,
  "pairedGuests": true
 },
 {
  "group": "actor",
  "cat": "角色实机",
  "id": "evening",
  "name": "掌心 · 夕光",
  "file": "film/角色/掌心·夕光.mp4",
  "seconds": 7.5,
  "start": 0,
  "fps": 60,
  "poster": "角色/暮色掌心",
  "plate": "角色/掌心夕光",
  "links": [
   [
    "河岸侧脸",
    "fig/角色/河岸侧脸.png"
   ],
   [
    "掌心接触记录",
    "checks/角色/掌心.txt"
   ],
   [
    "原版与现版",
    "fig/角色/脸部重建.jpg"
   ],
   [
    "表情",
    "fig/角色/表情.jpg"
   ],
   [
    "查看验收",
    "制作与验收.md"
   ]
  ],
  "assets": [
   "art/characters/field_swordsman.glb",
   "scripts/gameplay/humanoid.gd",
   "scripts/gameplay/avatar.gd",
   "art/characters/ember_guest.glb",
   "scripts/gameplay/lantern_flight.gd",
   "shaders/palm_ember.gdshader",
   "shaders/ember_weights.gdshaderinc",
   "shaders/water.gdshader",
   "art/music/ford.mp3",
   "scripts/gameplay/cloth/field_coat.gd",
   "shaders/coat_fall.gdshader",
   "scripts/gameplay/cloth/cloth_neural.gd",
   "scripts/gameplay/cloth/cloth_update.gd",
   "scripts/gameplay/step_contact.gd",
   "shaders/face.gdshader",
   "shaders/forelock_weights.gdshaderinc",
   "shaders/skin_weights.gdshaderinc",
   "shaders/wardrobe.gdshader",
   "shaders/iris_chart.gdshaderinc",
   "shaders/complexion.gdshader",
   "shaders/cornea.gdshader",
   "shaders/plate.gdshader",
   "shaders/fibre_weights.gdshaderinc"
  ],
  "detail": "河边按住 H。先看他怎么抬肩、转腕，再看火苗越过指节，松手飞向河面。拍摄前已经送过一次春，夕色来自同一场景。保留实机声音，景深只用于取景相机。",
  "segments": [
   [
    "招手",
    0.6
   ],
   [
    "掌心",
    1.6
   ],
   [
    "侧脸",
    2.6
   ],
   [
    "松手",
    3.7
   ],
   [
    "水面",
    4.7
   ],
   [
    "抬眼",
    6.12
   ]
  ],
  "score": false
 },
 {
  "group": "actor",
  "cat": "角色实机",
  "id": "morning",
  "name": "掌心 · 初晴",
  "file": "film/角色/掌心·初晴.mp4",
  "seconds": 7.5,
  "start": 0,
  "fps": 60,
  "poster": "角色/掌中初晴.jpg",
  "plate": "角色/河岸背影",
  "links": [
   [
    "掌心接触记录",
    "checks/角色/掌心.txt"
   ],
   [
    "手势测试",
    "fig/VR手势.jpg"
   ]
  ],
  "assets": [
   "art/characters/field_swordsman.glb",
   "scripts/gameplay/humanoid.gd",
   "scripts/gameplay/avatar.gd",
   "art/characters/ember_guest.glb",
   "scripts/gameplay/lantern_flight.gd",
   "shaders/palm_ember.gdshader",
   "shaders/ember_weights.gdshaderinc",
   "shaders/water.gdshader",
   "art/music/ford.mp3",
   "shaders/face.gdshader",
   "shaders/forelock_weights.gdshaderinc",
   "shaders/skin_weights.gdshaderinc",
   "shaders/wardrobe.gdshader",
   "shaders/iris_chart.gdshaderinc",
   "shaders/complexion.gdshader",
   "shaders/cornea.gdshader",
   "shaders/plate.gdshader",
   "shaders/fibre_weights.gdshaderinc"
  ],
  "detail": "相同机位，第一次在白天呼唤伙伴。松手后，小火苗落在河面，两岸开始开花。游戏内按 V 看第三人称，头显模式保留真实手部追踪。",
  "segments": [
   [
    "呼唤",
    0.6
   ],
   [
    "落在手上",
    1.66
   ],
   [
    "停留",
    2.5
   ],
   [
    "离手",
    3.7
   ],
   [
    "落水",
    4.8
   ],
   [
    "回望",
    6
   ]
  ],
  "score": false
 },
 {
  "group": "actor",
  "cat": "角色实机",
  "id": "turntable",
  "name": "全身与脸部 · 双版 360°",
  "file": "film/角色/两种建模·全身与脸部环拍.mp4",
  "seconds": 16,
  "start": 0,
  "fps": 30,
  "poster": "角色/双版环拍.jpg",
  "plate": "角色/头部灰模.jpg",
  "links": [
   [
    "头肩线框",
    "fig/角色/头肩线框.png"
   ],
   [
    "灰模全身",
    "fig/角色/全身灰模.png"
   ],
   [
    "角度对照",
    "fig/角色/四向同机位.jpg"
   ],
   [
    "早期模型",
    "fig/角色/首轮同机位.jpg"
   ],
   [
    "腰线和衣襟",
    "fig/角色/腰线和衣襟.jpg"
   ]
  ],
  "assets": [
   "art/characters/field_swordsman.glb",
   "scripts/gameplay/humanoid.gd",
   "scripts/gameplay/avatar.gd",
   "scripts/gameplay/cloth/field_coat.gd",
   "shaders/coat_fall.gdshader",
   "scripts/gameplay/cloth/cloth_neural.gd",
   "scripts/gameplay/cloth/cloth_update.gd",
   "scripts/gameplay/step_contact.gd",
   "shaders/face.gdshader",
   "shaders/forelock_weights.gdshaderinc",
   "shaders/skin_weights.gdshaderinc",
   "shaders/wardrobe.gdshader",
   "shaders/iris_chart.gdshaderinc",
   "shaders/complexion.gdshader",
   "shaders/cornea.gdshader",
   "shaders/plate.gdshader",
   "shaders/fibre_weights.gdshaderinc",
   "制作/角色/原野剑士·曲面.glb"
  ],
  "detail": "前 8 秒看全身，后 8 秒看头肩。左边为 Blender 细分，右边为程序直接生成的曲面。两版共用尺寸、衣样、骨架和动画。相机每帧绕行 1.5°，没有插帧。环拍另配原野音乐。",
  "segments": [
   [
    "正面",
    0
   ],
   [
    "侧面",
    2
   ],
   [
    "背面",
    4
   ],
   [
    "另一侧",
    6
   ],
   [
    "脸部",
    8
   ],
   [
    "鼻梁",
    10
   ],
   [
    "后枕",
    12
   ],
   [
    "鬓发",
    14
   ]
  ],
  "score": true
 },
 {
  "group": "actor",
  "cat": "角色实机",
  "id": "tailoring",
  "name": "转身、举手与衣摆回落",
  "file": "film/角色/两种建模·转身与回摆.mp4",
  "seconds": 8,
  "start": 0,
  "fps": 60,
  "poster": "角色/双版回摆.jpg",
  "plate": "角色/全身灰模.jpg",
  "links": [
   [
    "袖窿三步",
    "fig/角色/袖窿三步.jpg"
   ],
   [
    "背带特写",
    "fig/角色/背带.png"
   ],
   [
    "A 版记录",
    "checks/角色/Blender.txt"
   ],
   [
    "B 版记录",
    "checks/角色/曲面.txt"
   ],
   [
    "衣襟近景",
    "fig/角色/回身时的衣襟.jpg"
   ],
   [
    "动作接触",
    "checks/角色/动作接触.txt"
   ]
  ],
  "assets": [
   "art/characters/field_swordsman.glb",
   "scripts/gameplay/humanoid.gd",
   "scripts/gameplay/avatar.gd",
   "scripts/gameplay/cloth/field_coat.gd",
   "shaders/coat_fall.gdshader",
   "scripts/gameplay/cloth/cloth_neural.gd",
   "scripts/gameplay/cloth/cloth_update.gd",
   "scripts/gameplay/step_contact.gd",
   "制作/角色/原野剑士·曲面.glb"
  ],
  "detail": "同一动作、同一阵风。先看鞋底接地，再看左肩抬高时的袖窿。风在 5.87 秒停下，后面保留了两秒多的回落。两版均从本身的网格读取衣摆，另配原野音乐。",
  "segments": [
   [
    "起步",
    0.62
   ],
   [
    "转身",
    2.12
   ],
   [
    "抬肩",
    2.84
   ],
   [
    "抬手",
    3.59
   ],
   [
    "转回",
    4.38
   ],
   [
    "阵风",
    5.45
   ],
   [
    "风停",
    5.87
   ],
   [
    "回落",
    7.43
   ]
  ],
  "score": true
 },
 {
  "group": "actor",
  "cat": "角色实机",
  "id": "lightSweep",
  "name": "同一束光 · 神经着色开关",
  "file": "film/角色/头肩·同光对照.mp4",
  "seconds": 8,
  "start": 0,
  "fps": 30,
  "poster": "角色/同光对照.jpg",
  "plate": "角色/鼻梁和眉眼.jpg",
  "links": [
   [
    "发影留出测试",
    "checks/角色/发影.txt"
   ],
   [
    "材料复验",
    "checks/角色/五种材料.txt"
   ]
  ],
  "assets": [
   "art/characters/field_swordsman.glb",
   "scripts/gameplay/humanoid.gd",
   "scripts/gameplay/avatar.gd",
   "shaders/face.gdshader",
   "shaders/forelock_weights.gdshaderinc",
   "shaders/skin_weights.gdshaderinc",
   "shaders/wardrobe.gdshader",
   "shaders/iris_chart.gdshaderinc",
   "shaders/complexion.gdshader",
   "shaders/cornea.gdshader",
   "shaders/plate.gdshader",
   "shaders/fibre_weights.gdshaderinc"
  ],
  "detail": "同一个角色、同一姿势、同一机位。只改变材质中的小网络开关。看刘海阴影、颧骨和肩头反光随光源移动的差异。两边都保留引擎阴影，另配原野音乐。",
  "segments": [
   [
    "暖逆光",
    0
   ],
   [
    "正面",
    0.8
   ],
   [
    "侧面",
    2.8
   ],
   [
    "转向",
    4.8
   ],
   [
    "回光",
    6.7
   ]
  ],
  "score": true
 },
 {
  "group": "actor",
  "cat": "角色实机",
  "id": "doorway",
  "name": "角色与门洞 · 实走",
  "file": "film/角色/两座门洞·实走.mp4",
  "seconds": 4.633333333333334,
  "start": 0,
  "fps": 60,
  "poster": "角色/穿门.jpg",
  "plate": "角色/Blender场景.jpg",
  "links": [
   [
    "门洞检查",
    "checks/角色/门洞.txt"
   ],
   [
    "制作与验收",
    "制作与验收.md"
   ]
  ],
  "assets": [
   "art/characters/field_swordsman.glb",
   "art/world/assembly.json",
   "scripts/world/structures.gd",
   "scripts/gameplay/step_contact.gd",
   "shaders/grass.gdshader"
  ],
  "detail": "左边是初次修通门洞的记录，右边是有地板、窗框和山墙的现版，人物腰线也做过调整。木屋、农舍各走一遍。机位相同，按下和松开 W 的帧相同。",
  "segments": [
   [
    "木屋",
    0
   ],
   [
    "迈进门",
    1.16
   ],
   [
    "农舍",
    2.316666666666667
   ],
   [
    "进门",
    3.48
   ]
  ],
  "score": false
 },
 {
  "group": "cloud",
  "id": "ritual",
  "name": "云海归一",
  "file": "film/云海归一-固定镜头.mp4",
  "seconds": 21.8,
  "poster": "落笔",
  "detail": "水汽托住第一滴水，风把人送到云上。等笔尖亮起，听最后一秒风声如何消失。第 12 秒看波前，第 16 秒看金龙。桌面表演锁定斜俯视，头显保留转头和双眼视差。",
  "start": 0,
  "fps": 30,
  "links": [
   [
    "升空检查",
    "checks/sky_rite.txt"
   ]
  ],
  "plate": "同一机位.jpg"
 },
 {
  "group": "cloud",
  "id": "powers",
  "name": "三档魔力同步对照",
  "file": "film/魔力同步对照.mp4",
  "seconds": 6.8,
  "poster": "魔力对照.jpg",
  "detail": "三次独立输入，同一机位，同一时间。画面从左到右分别为 30、65、100。计时取波前从 0.5 米推进至 33 米的区间。合屏用魔力 100 的声轨，下面三条保留各自原声。",
  "start": 0,
  "fps": 60,
  "links": [
   [
    "扩散与抽声",
    "checks/清云计时.txt"
   ]
  ],
  "plate": "波前"
 },
 {
  "group": "cloud",
  "id": "power30",
  "name": "魔力 30",
  "file": "film/清云-魔力30.mp4",
  "seconds": 6.8,
  "poster": "落笔",
  "detail": "近静默 0.32 秒，扩散段 95 帧。按逗号和句号逐帧看，镜头位置与焦距保持不变。魔力是一种魔法强度，与蓝条 MP 分开计算。",
  "start": 0,
  "fps": 60,
  "links": [
   [
    "逐帧记录",
    "checks/魔力30.csv"
   ]
  ],
  "plate": "魔力对照.jpg"
 },
 {
  "group": "cloud",
  "id": "power65",
  "name": "魔力 65",
  "file": "film/清云-魔力65.mp4",
  "seconds": 6.8,
  "poster": "波前",
  "detail": "近静默 0.66 秒，扩散段 63 帧。按逗号和句号逐帧看，镜头位置与焦距保持不变。魔力是一种魔法强度，与蓝条 MP 分开计算。",
  "start": 0,
  "fps": 60,
  "links": [
   [
    "逐帧记录",
    "checks/魔力65.csv"
   ]
  ],
  "plate": "魔力对照.jpg"
 },
 {
  "group": "cloud",
  "id": "power100",
  "name": "魔力 100",
  "file": "film/清云-魔力100.mp4",
  "seconds": 6.8,
  "poster": "成龙",
  "detail": "近静默 1.00 秒，扩散段 32 帧。按逗号和句号逐帧看，镜头位置与焦距保持不变。魔力是一种魔法强度，与蓝条 MP 分开计算。",
  "start": 0,
  "fps": 60,
  "links": [
   [
    "逐帧记录",
    "checks/魔力100.csv"
   ]
  ],
  "plate": "魔力对照.jpg"
 },
 {
  "group": "cloud",
  "id": "early",
  "name": "早期取景 · 供对照",
  "file": "film/云海归一.mp4",
  "seconds": 21.8,
  "poster": "旧版清云六帧.jpg",
  "detail": "初版背后取景，主波前只有约两帧清晰可辨。对照上方的新镜头看角色站位、透视和扩散起点。",
  "start": 0,
  "fps": 30,
  "links": [],
  "plate": "旧版清云六帧.jpg"
 },
 {
  "group": "blade",
  "id": "swords",
  "name": "九式连看",
  "file": "film/剑招九式.mp4",
  "seconds": 36,
  "poster": "剑招九式.jpg",
  "detail": "每招 4 秒。新七式与原有挥剑、雷闪依次演示。游戏中按 B 打开剑招，选好后按 F。雷闪单独保留划线操作。",
  "start": 0,
  "fps": 60,
  "links": [
   [
    "动作与声轨验证",
    "checks/剑招.txt"
   ]
  ],
  "plate": "剑招九式.jpg"
 },
 {
  "group": "blade",
  "id": "sword1",
  "name": "挥剑",
  "file": "film/剑招/01-挥剑.mp4",
  "seconds": 4,
  "poster": "剑招1.jpg",
  "detail": "普通挥剑的三次连续输入。听每次弧光掠过时短促的风声。",
  "start": 0,
  "fps": 60,
  "links": [
   [
    "逐招检查",
    "checks/剑招.txt"
   ]
  ],
  "loop": true
 },
 {
  "group": "blade",
  "id": "sword2",
  "name": "流金回旋",
  "file": "film/剑招/02-流金回旋.mp4",
  "seconds": 4,
  "poster": "剑招2.jpg",
  "detail": "三圈金弧的余光互相衔接，重拍间隔约 0.31 秒。",
  "start": 0,
  "fps": 60,
  "links": [
   [
    "逐招检查",
    "checks/剑招.txt"
   ]
  ],
  "loop": true
 },
 {
  "group": "blade",
  "id": "sword3",
  "name": "穿星",
  "file": "film/剑招/03-穿星.mp4",
  "seconds": 4,
  "poster": "剑招3.jpg",
  "detail": "第一道弧光收束后，亮线横过原野，在远处散成星屑。",
  "start": 0,
  "fps": 60,
  "links": [
   [
    "逐招检查",
    "checks/剑招.txt"
   ]
  ],
  "loop": true
 },
 {
  "group": "blade",
  "id": "sword4",
  "name": "天幕坠光",
  "file": "film/剑招/04-天幕坠光.mp4",
  "seconds": 4,
  "poster": "剑招4.jpg",
  "detail": "金环画完，身影跃起。看落点先亮、光柱再向外打开。",
  "start": 0,
  "fps": 60,
  "links": [
   [
    "逐招检查",
    "checks/剑招.txt"
   ]
  ],
  "loop": true
 },
 {
  "group": "blade",
  "id": "sword5",
  "name": "赤月震地",
  "file": "film/剑招/05-赤月震地.mp4",
  "seconds": 4,
  "poster": "剑招5.jpg",
  "detail": "红色裂纹从接触点延伸。约 0.71 秒后第二声响起，石块和土尘落回地面。",
  "start": 0,
  "fps": 60,
  "links": [
   [
    "逐招检查",
    "checks/剑招.txt"
   ],
   [
    "衣摆碰撞复验",
    "checks/角色/动作接触.txt"
   ]
  ],
  "loop": true
 },
 {
  "group": "blade",
  "id": "sword6",
  "name": "绯弧",
  "file": "film/剑招/06-绯弧.mp4",
  "seconds": 4,
  "poster": "剑招6.jpg",
  "detail": "绯色月弧掠过，留下沿草地燃烧的火场。熄灭后地面仍有焦痕。",
  "start": 0,
  "fps": 60,
  "links": [
   [
    "逐招检查",
    "checks/剑招.txt"
   ]
  ],
  "loop": true
 },
 {
  "group": "blade",
  "id": "sword7",
  "name": "月潮",
  "file": "film/剑招/07-月潮.mp4",
  "seconds": 4,
  "poster": "剑招7.jpg",
  "detail": "两道相交的水弧泼向浅滩。这次试验留下 21 格湿地。",
  "start": 0,
  "fps": 60,
  "links": [
   [
    "逐招检查",
    "checks/剑招.txt"
   ]
  ],
  "loop": true
 },
 {
  "group": "blade",
  "id": "sword8",
  "name": "霜华",
  "file": "film/剑招/08-霜华.mp4",
  "seconds": 4,
  "poster": "剑招8.jpg",
  "detail": "水膜向外凝结成冰。试验留下 13 格可碰撞的冰面。",
  "start": 0,
  "fps": 60,
  "links": [
   [
    "逐招检查",
    "checks/剑招.txt"
   ]
  ],
  "loop": true
 },
 {
  "group": "blade",
  "id": "sword9",
  "name": "雷闪",
  "file": "film/剑招/09-雷闪.mp4",
  "seconds": 4,
  "poster": "剑招9.jpg",
  "detail": "原第九术保留时停划线。看石拱门被切开后的支撑变化。",
  "start": 0,
  "fps": 60,
  "links": [
   [
    "逐招检查",
    "checks/剑招.txt"
   ]
  ],
  "loop": true
 },
 {
  "group": "coast",
  "id": "train",
  "name": "风见海岸 · 环线",
  "file": "film/海上列车.mp4",
  "seconds": 29,
  "poster": "风见海岸",
  "detail": "站台上车，靠窗听风铃。火车驶上海面后，视线沿轨道转向灯塔。乘客按 V 换座，E 回站，T 切换夕照。原版工程单独保留在本机。",
  "start": 0,
  "fps": 30,
  "links": [
   [
    "环线检查",
    "checks/coast.txt"
   ],
   [
    "原作仓库",
    "https://github.com/tofeeqaroos76-coder/beyond-the-blue"
   ]
  ],
  "plate": "靠窗"
 },
 {
  "group": "coast",
  "id": "reef",
  "name": "海草林 · 水下",
  "file": "film/海草林.mp4",
  "seconds": 15.4,
  "poster": "海草林",
  "detail": "抬头看水面的光带，低头看鱼群。岸边按 K 下潜，空格上浮，C 下沉。植物根部固定，叶片随流弯曲，近处会对身体和水波作出反应。",
  "start": 0,
  "fps": 30,
  "links": [
   [
    "水下检查",
    "checks/kelp.txt"
   ],
   [
    "海草实现参考",
    "https://github.com/mrdoob/codevember-2026/tree/main/17"
   ]
  ],
  "plate": "叶间鱼群"
 },
 {
  "group": "coast",
  "id": "meadow",
  "name": "河畔与玻璃",
  "file": "film/河畔与玻璃.mp4",
  "seconds": 30,
  "poster": "浅滩",
  "detail": "每 6 秒换一段。依次看水面扰动、近处来客、送春、玻璃厚度、炎爆与回溯。",
  "start": 0,
  "fps": 30,
  "links": [
   [
    "河流检查",
    "checks/river.txt"
   ],
   [
    "交互检查",
    "checks/xr_controls.txt"
   ],
   [
    "透镜对照",
    "fig/厚底玻璃.jpg"
   ]
  ],
  "plate": "同机位原野.jpg"
 },
 {
  "group": "coat",
  "id": "coat",
  "name": "四种状态 · 360°",
  "file": "film/毛发环拍.mp4",
  "seconds": 24,
  "poster": "毛发对照.jpg",
  "detail": "左侧关掉毛束，用基础着色。右侧开启毛束、局部反应和神经着色。每 6 秒绕行一圈，机位与毛根状态逐帧相同。",
  "start": 0,
  "fps": 30,
  "links": [
   [
    "配对记录",
    "checks/环拍.txt"
   ],
   [
    "元素反应",
    "checks/coat.txt"
   ],
   [
    "十术实测",
    "fig/十术实测.jpg"
   ]
  ],
  "plate": "毛发对照.jpg"
 },
 {
  "group": "coat",
  "id": "coat0",
  "name": "抚摸",
  "file": "film/毛发环拍.mp4",
  "seconds": 6,
  "poster": "forest.jpg",
  "detail": "靠近轮廓看毛尖错落，转到背面看受光。",
  "start": 0,
  "fps": 30,
  "links": [
   [
    "材质检查",
    "checks/coat.txt"
   ]
  ],
  "loop": true,
  "orbit": true
 },
 {
  "group": "coat",
  "id": "coat1",
  "name": "燃烧与浇灭",
  "file": "film/毛发环拍.mp4",
  "seconds": 6,
  "poster": "燃毛",
  "detail": "只有受热的毛尖卷曲发亮，水带走余热，焦痕保留。",
  "start": 6,
  "fps": 30,
  "links": [
   [
    "材质检查",
    "checks/coat.txt"
   ]
  ],
  "loop": true,
  "orbit": true
 },
 {
  "group": "coat",
  "id": "coat2",
  "name": "湿后结冰",
  "file": "film/毛发环拍.mp4",
  "seconds": 6,
  "poster": "覆冰",
  "detail": "水先把毛束拉拢，冰粒随后附着在毛尖。",
  "start": 12,
  "fps": 30,
  "links": [
   [
    "材质检查",
    "checks/coat.txt"
   ]
  ],
  "loop": true,
  "orbit": true
 },
 {
  "group": "coat",
  "id": "coat3",
  "name": "风碎与恢复",
  "file": "film/毛发环拍.mp4",
  "seconds": 6,
  "poster": "毛束状态.jpg",
  "detail": "风击中冻结的身体，碎块散去，繁花使它恢复。",
  "start": 18,
  "fps": 30,
  "links": [
   [
    "材质检查",
    "checks/coat.txt"
   ]
  ],
  "loop": true,
  "orbit": true
 },
 {
  "group": "orbit",
  "id": "orbit0",
  "name": "原野",
  "file": "compare.mp4",
  "seconds": 6,
  "poster": "field.jpg",
  "detail": "拖动白色竖线比较同一角度的前后变化。时间轴对应一整圈，左边是开工时的工作区，右边是当前版本。",
  "start": 0,
  "fps": 30,
  "links": [],
  "loop": true,
  "orbit": true,
  "pair": true,
  "score": true
 },
 {
  "group": "orbit",
  "id": "orbit1",
  "name": "河岸",
  "file": "compare.mp4",
  "seconds": 6,
  "poster": "bank.jpg",
  "detail": "拖动白色竖线比较同一角度的前后变化。时间轴对应一整圈，左边是开工时的工作区，右边是当前版本。",
  "start": 6,
  "fps": 30,
  "links": [
   [
    "岸线分层",
    "fig/岸线分层.jpg"
   ]
  ],
  "loop": true,
  "orbit": true,
  "pair": true,
  "score": true
 },
 {
  "group": "orbit",
  "id": "orbit2",
  "name": "山脊",
  "file": "compare.mp4",
  "seconds": 6,
  "poster": "hill.jpg",
  "detail": "拖动白色竖线比较同一角度的前后变化。时间轴对应一整圈，左边是开工时的工作区，右边是当前版本。",
  "start": 12,
  "fps": 30,
  "links": [],
  "loop": true,
  "orbit": true,
  "pair": true,
  "score": true
 },
 {
  "group": "orbit",
  "id": "orbit3",
  "name": "剑士全身",
  "file": "compare.mp4",
  "seconds": 6,
  "poster": "swordsman.jpg",
  "detail": "拖动分隔线对比原工程和重建后的角色。检查肩袖、领口、长衣下摆和靴底。",
  "start": 18,
  "fps": 30,
  "links": [
   [
    "全身前后",
    "fig/角色/全身重建.jpg"
   ]
  ],
  "loop": true,
  "orbit": true,
  "pair": true,
  "score": true
 },
 {
  "group": "orbit",
  "id": "orbit4",
  "name": "面部",
  "file": "compare.mp4",
  "seconds": 6,
  "poster": "face.jpg",
  "detail": "拖动分隔线核对左右侧脸、刘海和颈部。原片和新片采用同一条取景轨迹。",
  "start": 24,
  "fps": 30,
  "links": [
   [
    "面部前后",
    "fig/角色/脸部重建.jpg"
   ]
  ],
  "loop": true,
  "orbit": true,
  "pair": true,
  "score": true
 },
 {
  "group": "orbit",
  "id": "orbit5",
  "name": "龙猫",
  "file": "guests.mp4",
  "seconds": 6,
  "poster": "forest.jpg",
  "detail": "根据本机提供的视频重新建模。通过时间轴查看前后与侧面轮廓，暂停后可逐帧检查。",
  "start": 0,
  "fps": 30,
  "links": [],
  "loop": true,
  "orbit": true,
  "pair": false,
  "score": true
 },
 {
  "group": "orbit",
  "id": "orbit6",
  "name": "无脸男",
  "file": "guests.mp4",
  "seconds": 6,
  "poster": "mask.jpg",
  "detail": "根据本机提供的视频重新建模。通过时间轴查看前后与侧面轮廓，暂停后可逐帧检查。",
  "start": 6,
  "fps": 30,
  "links": [],
  "loop": true,
  "orbit": true,
  "pair": false,
  "score": true
 },
 {
  "group": "orbit",
  "id": "orbit7",
  "name": "稻草人",
  "file": "guests.mp4",
  "seconds": 6,
  "poster": "turnip.jpg",
  "detail": "根据本机提供的视频重新建模。通过时间轴查看前后与侧面轮廓，暂停后可逐帧检查。",
  "start": 12,
  "fps": 30,
  "links": [],
  "loop": true,
  "orbit": true,
  "pair": false,
  "score": true
 },
 {
  "group": "orbit",
  "id": "orbit8",
  "name": "琪琪",
  "file": "guests.mp4",
  "seconds": 6,
  "poster": "broom.jpg",
  "detail": "根据本机提供的视频重新建模。通过时间轴查看前后与侧面轮廓，暂停后可逐帧检查。",
  "start": 18,
  "fps": 30,
  "links": [],
  "loop": true,
  "orbit": true,
  "pair": false,
  "score": true
 },
 {
  "group": "orbit",
  "id": "orbit9",
  "name": "卡西法",
  "file": "guests.mp4",
  "seconds": 6,
  "poster": "ember.jpg",
  "detail": "根据本机提供的视频重新建模。通过时间轴查看前后与侧面轮廓，暂停后可逐帧检查。",
  "start": 24,
  "fps": 30,
  "links": [],
  "loop": true,
  "orbit": true,
  "pair": false,
  "score": true
 },
 {
  "group": "orbit",
  "id": "orbit10",
  "name": "树精",
  "file": "guests.mp4",
  "seconds": 6,
  "poster": "grove.jpg",
  "detail": "根据本机提供的视频重新建模。通过时间轴查看前后与侧面轮廓，暂停后可逐帧检查。",
  "start": 30,
  "fps": 30,
  "links": [],
  "loop": true,
  "orbit": true,
  "pair": false,
  "score": true
 },
 {
  "group": "orbit",
  "id": "orbit11",
  "name": "煤灰精灵",
  "file": "guests.mp4",
  "seconds": 6,
  "poster": "dust.jpg",
  "detail": "根据本机提供的视频重新建模。通过时间轴查看前后与侧面轮廓，暂停后可逐帧检查。",
  "start": 36,
  "fps": 30,
  "links": [],
  "loop": true,
  "orbit": true,
  "pair": false,
  "score": true
 }
];
