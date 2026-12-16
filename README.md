# 刀剑神域 · 艾恩葛朗特第一层

Godot 4.8 单人原型。默认从第一层南端的转移门广场进入。沿中轴向北走到黑铁宫，往东走进市集。龙猫、无脸男、稻草人、琪琪和林间小精灵都在广场周围。卡西法跟随玩家，城堡鸟「灯翎」停在广场栖木上。共享角色、地表、碎块、技能和试炼的状态仍保留在本局中。

- **逛一圈。** 走近巨大蓝色水晶按 E 到北门原野。在广场西侧沿小石碑可去浅草坡、林间遗迹、东北湖畔、托尔巴纳、迷宫入口和云海观景台。东侧有市集石碑。走到目的地旁的回程石碑按 E 返回。模拟 XR 已覆盖双手和手柄两条输入路径。
- **找城堡鸟。** 从出生点往前偏右挪几步，靠近栖木后按 E 接灯翎。它与掌心伙伴共用同一只模型。靠近龙猫可触发摸肚子的回应。
- **看百层外景。** 广场西北两块石碑分别通往仰视和俯视平台。平台可以短距离走动。上方各层有独立楼板与建筑外观，室内游玩范围在第一层及保留的活动区域。
- **听配乐。** 《潜行》的弦乐与木管、节奏声部、铜管与锣镲共用播放进度。走到草坡能听见弦乐，接近迷宫时鼓点和铜管加重，登上云海听到全奏。M 可以静音。
- **看制作依据。** [原作考据和美术推定](docs/浮游城/考据与取景.md) · [Blender 与成片目录](制作/场景/艾恩葛朗特/) · [实机调校](制作/场景/艾恩葛朗特/制作记录/表面与日照/实机调校.md) · [Godot 材质和日照预设](art/world/aincrad/film_look.tres) · [配器、分轨和混音](制作/场景/艾恩葛朗特/制作记录/音乐/编排与混音.md)

[角色与场景的制作方法](docs/角色与场景.md) · [本轮实机图、录像和检查记录](docs/原野对照/制作与验收.md) · [美术参考及来源](docs/美术来源.md)

## 一键启动

- **资产 GM**。双击 [启动资产GM.command](启动资产GM.command)，从「角色」看双版环拍、静止灰模和动作。

- **Mac 影视实机试验**。双击 [启动游戏（影视实机）.command](启动游戏（影视实机）.command)，按 1920 × 1080 启动 Metal Mobile 独立实例，命令行加 `--qhd` 可试 1440p。从广场东侧石碑去市集，走近水果摊。[光照做法和验收](docs/浮游城/市集实时光照.md)
- **Mac 桌面**。双击 [启动游戏（平面游戏）.command](启动游戏（平面游戏）.command)。
- **Windows 桌面**。把整个工程解压到本地目录，双击 [tools/launch/windows/启动游戏（平面游戏）.cmd](tools/launch/windows/启动游戏（平面游戏）.cmd)。脚本使用 Windows PowerShell，按系统架构选择引擎。
- **Vision Pro 全沉浸 VR**。先完成下面的头显配对和首次签名配置，再在 Mac 双击 [启动VisionPro-VR.command](启动VisionPro-VR.command)。它会识别可用的真机、编译签名、安装，然后重新打开头显上的 SAO。

- **Android XR**。双击 [启动AndroidXR-VR.command](启动AndroidXR-VR.command) 会检查一台已授权的 Quest 或 PICO，构建、安装并启动。只导出和只检查连接的方式见下文。

桌面启动器找不到引擎时会下载并校验 Godot 4.8 RC1。本次 Mac 实测使用该目录内现有的 `4.8.stable.official.6b1d9928d`。核对导出模板时用引擎实际版本。Mac 默认安装在 `~/Library/Application Support/SAO/Godot/4.8-rc1`，Windows 在 `%LOCALAPPDATA%\SAO\Godot\4.8-rc1`，可用 `SAO_GODOT_DIR` 指定已有的专用目录。游戏运行时可离线。[官方引擎下载](https://github.com/godotengine/godot-builds/releases/tag/4.8-rc1)

桌面启动器默认使用 **127.0.0.1 的 TCP 46172** 标记运行中的游戏。双击时如果端口被占用，脚本会关闭当前用户有权终止的监听进程，等端口释放后启动新实例，当前游戏进度会重开。可用环境变量 `SAO_LAUNCH_PORT` 改端口。传入 `--editor`、`--headless` 等 Godot 参数的 Mac 开发命令仍沿用原来的运行方式。

WASD 移动，鼠标转向，空格跳跃。轻按 Shift 冲刺，长按疾跑。V 在第一人称和肩后第三人称间切换。数字 1–9 保留原九术，0 选凝水，滚轮可循环选择。Tab 打开法术手册。B 打开剑技页，用 1–9 选招。F 或左键起招，雷闪按画线方式释放。Esc 或按住右键向下划打开浮空菜单，M 切换声音，G 按住正面格挡，R 打开当前区域的复原确认窗。绿色勾或 Enter 确认，红色叉或 Esc 取消。

## 资产 GM

双击 [启动资产GM.command](启动资产GM.command)（Mac）或 [tools/launch/windows/启动资产GM.cmd](tools/launch/windows/启动资产GM.cmd)（Windows），浏览器会打开[本地工作台](http://127.0.0.1:46173/)。需要 Python 3.7 或更新版本。四件随身装备和十种施法音效用项目 Godot 按需生成预览，首次使用可先启动一次桌面游戏。可用 `GODOT_BIN` 指定引擎，`SAO_GM_PORT` 更改 GM 端口。

- **看模型。** [正侧面灰模](http://127.0.0.1:46173/?asset=art%2Fcharacters%2Ffield_swordsman.glb&view=side&surface=clay)可切换材质、灰模和游戏三角线框。拖动旋转，滚轮缩放。资产卡里的「同机位换成曲面版」保留相机和材质设置。对照版只在本地制作目录里。
- **看演出。** [实机放映室](http://127.0.0.1:46173/screening/#evening)用逗号、句号逐帧前后移。影片和对应资产相互跳转。原片分镜按时间定位，文件留在本机。试拍先选镜头、修改草稿、查看 Godot 生成的帧，决定采用时才写入 [演出参数](art/direction/cues.json)。双击 [离线页](docs/原野对照/index.html) 可看已存影片，写批注、试拍和试玩使用本地服务。
- **看资产。** 在素材库搜索「单手剑」能旋转游戏使用的剑，搜索「挥剑」能播放剑士 GLB 中的动作并拖到指定帧。资产卡列出源文件、内容版本、来源、授权说明与直接引用。着色器显示源代码，原野布景附实机参考图。
- **选稿。** 从「导入候选稿」选择对应项目资源，填写来源与授权。候选稿和正式文件可以互相跳转。「选用」把该稿登记为下一次替换的目标。正式资源卡会同时给出工作区文件版本和已选候选稿，游戏在人工接入后使用新文件。素材墙支持勾选多项批量通过或退修。
- **交接问题。** 例如桌面打开浮空菜单，选 Self → Items → 单手剑，点绿勾装备，再收起菜单。打开「浮空菜单图标」的「问题卡」，记录机位、操作、观察时刻和预期效果，可附桌面或头显的实机截图。对动作、音视频也可以直接拖预览时间轴记录反馈。「复制给 AI」会带上版本、时间点、视角、截图及本机复现链接。处理后可回填结果；「AI 评审」可按需交由本机已登录的 Codex CLI 给建议。
- **调场景。** 在「场景编辑」拖动木屋、农舍、石拱廊或瞭望塔，也可直接填写米制坐标。保存写入 [原野建筑布局](art/world/meadow-layout.json)。重新进入源码游戏后用 V 切换第一人称和肩后视角检查摆位，已有导出包需要重新导出。

候选文件保存在 `.asset-gm/candidates/`，审稿、问题卡与截图保存在 `.asset-gm/ledger.sqlite3`。这两处属于本机工作资料，备份整套记录时复制整个 `.asset-gm/` 目录。

## 浮空菜单

**System → 影视渲染** 可以随时开关，关闭时保留分项选择。点下方「画面方案」可拖动玻璃面板，直接对照身后的景色。默认「均衡」保留日光、电影色彩、水晶与摊位光照。「精细」增加云海采样，「流畅」关闭摊位精细材质、灯影、遮挡与反弹光。这里切换的是光照和材质选项，启动时选定的渲染器和分辨率保持不变。

八项可单独调整。日光和调色随第一层「写实淡彩」画风生效，水晶在广场，摊位在东街，云海细节在两个外景平台。选 **A、B、C** 后点「保存到」存下当前组合，覆盖时会再次确认。选已有方案点「载入」即可使用。切换预设、载入方案或修改分项会重新开启影视渲染。最后一次调整和总开关自动保存到本机 `user://picture.cfg`，不随时溯或复原而改变。Esc 返回设置。

**玻璃试映只在设置里。** 进入游戏后打开浮空菜单，点齿轮 **System → 玻璃试映**，点「返回」回到同一页。桌面可按 Esc 呼出菜单，头显可以向下划。标题页的「连接世界」播放开场，「直接进入」跳过开场。[10 秒操作回放](docs/原野对照/film/角色/系统设置与试映.mp4) · [桌面与模拟 XR 截图](docs/原野对照/fig/角色/玻璃与菜单.jpg)

菜单对照原作者演示和上游 `a95679e` 的菜单、物品和手势脚本重建。点击中央圆钮会交换选中位置，左侧切换角色或类别说明，右侧展开子项。选择 Self → Items → 单手剑，点绿勾装备，点红叉取消。Self → Equipment 可更换钢甲和轻装，Skills 打开九种剑技。Messages 记录本局发生的事件。[原作者演示](https://www.bilibili.com/video/BV13h4y1B71P/) · [上游菜单脚本](https://github.com/whx-prog/SubspaceHunter-SAO/blob/a95679ef022024485f4d412121cec5bf1f1e5c58/Assets/SubspaceHunter/Script/WangSiFu/UI/Main_menuClick.cs) · [本版实机截图](docs/浮空菜单实机.png)

选择 **Quest → 地区转移 → 回廊竞技场**，点绿勾确认后到达直径 25 米的浮空圆台。走近水晶接受山猪讨伐。原野和竞技场分别保留试炼、地表、碎块、时停和回溯历史。标题或 System 中的「操作教程」支持逐页查看。[竞技场实机截图](docs/回廊竞技场实机.png)

## Vision Pro

### 从 Xcode 打包或安装到真机

1. 在仓库根目录运行 `./tools/launch/export_vision.zsh --xcode-package`。脚本将当前工作区导出为独立的 Xcode 工程，终端会打印工程和 ZIP 的路径。更新游戏内容后重新运行；每次导出都会生成新目录，不会覆盖旧工程里的签名设置。
2. 打开 `SAOMeadow.xcodeproj`。如果从 ZIP 打开，请先完整解压，工程、Godot 引擎库和 `SAOMeadow.pck` 要留在同一个目录。编译不需要安装 Godot，也不依赖原仓库。目标是 **visionOS 26 或更新版本的 Vision Pro 真机**，不支持模拟器。
3. 在 **SAOMeadow → TARGETS → SAOMeadow → Signing & Capabilities** 勾选 **Automatically manage signing** 并选择自己的 **Team**。如果默认 Bundle Identifier 不可用，改成该 Team 可用的唯一标识；如果是更新已安装的版本，则沿用原标识和 Team。
4. **真机安装**：按下节配对后，在 Xcode 顶部选已配对的 Vision Pro，按 **⌘R** 安装并运行。**制作归档**：目标选 **Any visionOS Device (arm64)**，点击 **Product → Archive**。归档后可在 Organizer 中按账号支持的方式分发，分发仍需要相应的签名权限。

### 将头显连接到 Mac 和 Xcode

1. Mac 与 Vision Pro 连到同一个允许设备相互发现、启用 IPv6 的 Wi-Fi。戴上并解锁头显，打开 **设置 → 通用 → 远程设备**，停在该页面。
2. 如果 Xcode 顶部显示 **Any visionOS Device (arm64)**，点击它，选 **Manage Devices…**。也可从 **Xcode → Open Developer Tool → Device Hub** 打开设备管理器。在 Device Hub 点 **＋ → Pair Nearby Device…**，选择 Vision Pro，并在 Mac 输入头显上显示的配对码。按提示在头显确认信任。[Apple 设备配对说明](https://developer.apple.com/documentation/xcode/managing-your-simulated-and-physical-devices-in-device-hub)
3. 在头显打开 **设置 → 隐私与安全性 → 开发者模式**，按提示重启，再确认启用。这个开关可能要等发起配对后才出现。回到 Xcode 的运行目标列表，选择头显自己的名称。[Apple 开发者模式说明](https://developer.apple.com/documentation/xcode/enabling-developer-mode-on-a-device)
4. 在 Mac 的 **Xcode → Settings → Apple Accounts** 登录开发账号。手动运行当前打开的工程时，点左侧蓝色 **SAOMeadow → TARGETS → SAOMeadow → Signing & Capabilities**，启用自动签名、选择 Team，必要时为该团队设置唯一的 Bundle Identifier，再按 **⌘R**。
5. 日常直接双击 **启动VisionPro-VR.command**。脚本优先读取 `SAO_TEAM_ID`，其次使用上次成功部署的团队或本机唯一可用的开发签名团队，首次无法确定时会在终端询问十位 Team ID。可用 `SAO_BUNDLE_ID` 沿用手动安装版本的应用标识；连接多台头显时用 `SAO_VISION_DEVICE` 指定名称或 UDID。启动器把签名工程生成到 `build/visionOS-device/`，成功部署后保存非敏感配置到 `~/Library/Application Support/SAO/vision-launch.json`。

本项目的真机目标为 visionOS 26 或更新版本，Mac 需要有 visionOS SDK 的 Xcode。首次导出需要同版本的 Godot visionOS 模板，缺失时会从官方模板包中提取。重复启动会重开同一 Bundle Identifier 的应用。支持透视时，开场先在现实背景上展开草地，确认进入后切到全沉浸。

### 配对 PS VR2 Sense 手柄

在 **Vision Pro** 上分别配对左右两只手柄。左手柄按住 **PS + Create（创建）**，右手柄按住 **PS + Options（选项）**，直到底部指示灯闪烁。然后在头显 **设置 → 蓝牙** 中逐个选择并连接。打开 SAO 时允许空间配件追踪。头显 **设置 → 通用 → 空间配件** 可查看电量和系统配件选项。[Apple 空间配件指南](https://support.apple.com/zh-cn/guide/apple-vision-pro/tan7a3f2c9d3/visionos)

默认右手负责操作，左手负责移动和取法术。在 **System → 操作手** 可以互换，**System → 法术栏** 可选竖列或扇形，两项设置会在头显上保存。

- **人物菜单**。L2 或 Options 开关。菜单内任一摇杆可上下左右选项，R2 或右手 × 确认。移动手柄射线可重新指向其他按钮。
- **换法术**。在游戏中短按 **R3** 切下一个法术。短按 **L3** 展开全部十个法术，摇杆选中后按 R2 装备。左手主操时，快捷切换改为 L3，列表改为 R3。
- **移动与战斗**。左摇杆移动，右摇杆横拨分段转向 30°。右手 ○ 进入地面转移，R2 确认。R1 切剑与杖，L1 格挡，持杖用 R2 施法，持剑直接挥动手柄。

### 裸手空间交互

[开场回放](docs/原野对照/film/角色/连接原野·沉浸开场.mp4)里的草地从第一次追踪到的头部正下方展开，两拨煤球从边缘跑来。可以托住伙伴后轻抬手掌，或点「连接原野」。不支持透视时使用虚拟天空。进入原野后，空闲时隐藏 HUD。

任一只手都能向下划出玻璃圆钮。食指和中指并拢伸直时，短一点的斜划也能触发。捏着物品、格挡或施法时不会抢手势。用食指点圆钮打开分类，点「收起」或向左划关闭。向上划打开法术栏，可轻点法术，或捏住法术图标，拖到右掌的术式槽松开。互换操作手后，上述两手职责也会交换。

从 **Self → Items** 捏住血瓶、剑或杖，手中会出现对应的 3D 物体。拉出后在平坦地面上方松手可放置，再对准地上物品捏合可收回。回廊记忆球内展示本项目的微缩竞技场。体积较大的场景通过球中模型呈现；这条路径使用本地 Godot 资源。每件物品在背包和地面之间移动，不会复制。

**厚底透镜**。桌面与头显共用连续的厚度参数，System 中可拖动滑条。清晰的游戏画面从按钮透出，加宽的边缘产生折射，只有文字后面的局部遮罩采用高斯模糊。MR 用透明度显示系统合成的真实环境。复原等危险操作使用淡红色，仍要主动确认。[查看折射与设置回放](docs/原野对照/index.html#menuRoute)

菜单的分类图标保持原位，展开时玻璃连接处先变细再分开；二级列表从选中行展开，再点同一行会收回。拖住窗头，窗口和命中区域一起移动，中间分类栏保留原位。打开的窗口随玩家平移。裸手或手柄均可沿直线下划呼出人物菜单、上划呼出法术栏；Mac 上按住右键做同样的上下划动。[参考录像](https://www.bilibili.com/video/BV1t4TrzhELC/) · [本地展开过程](docs/液态玻璃实机对照.jpg)

设备支持且已授权时，OpenXR 实时注视可放大焦点并轻微偏移高光，确认仍由手指或扳机完成。visionOS 的系统注视后端已单独编译验证，部署该后端需使用相应引擎模板；标准 RC1 模板继续提供捏合时的选择射线。[visionOS 注视适配与验证范围](native/visionos/hover/README.md)

**Xcode 分批构建**使用本机 `build/visionOS-batches/current.json` 指定的 PCK。按 ⌘R 时构建阶段会校验 SHA-256 并将该批资源复制进最终应用。美术实验留在本地。需要发布已验收的新批次时使用 `./tools/launch/export_vision.zsh --stage-current`。构建日志中可搜索 `SAO bundled game SHA-256` 核对当前批次。

- **施法与挥剑**。装备元素杖可捏合蓄力、拖动或施法。装备单手剑后，裸手捏合可近战攻击。接入持续追踪的手柄时按剑尖移动速度与扫过的路径判定命中，左握把格挡正面攻击，右握把切换持剑与持杖。
- **转移与透视**。在虚拟场景可用左摇杆或 System 中的「转移到视线落点」。System → 进入现实空间会请求系统透视，保留试炼水晶与敌人。允许世界感知后，ARKit 的水平和垂直平面网格参与碰撞和接影。拒绝授权或设备暂时没有识别到地面时，使用水平参考地面。
- **真机工程**。将配套 `visionos.zip` 放入编辑器对应版本的模板目录，执行 `./tools/launch/export_vision.zsh`。它把 ARKit 桥接编入 Xcode 工程并构建未签名 arm64 应用。用自己的 Team 和 Bundle Identifier 签名后可部署至已配对的设备。[导出 Vision Pro](tools/launch/export_vision.zsh) · [Godot 官方说明](https://godotengine.org/article/godot-apple-vision-pro/)

## Quest 和 Pico

两个 Android 目标使用 Godot Mobile、OpenXR 和 OpenXR Vendors 5.2.0。共享的动作映射覆盖 Touch、Pico 4 及受运行时支持的手部交互。具备 Alpha Blend 的运行时可以从 System 进入现实空间。设备提供空间实体时，平面跟踪器的网格和姿态用于碰撞和接影。支持 90 Hz 的运行时会收到 90 Hz 刷新率请求。[Godot Android XR 部署说明](https://docs.godotengine.org/en/latest/tutorials/xr/deploying_to_android.html)

执行 `./启动AndroidXR-VR.command --check` 只检查设备，`./启动AndroidXR-VR.command --build-only` 只生成两个 APK。加 `--target meta` 或 `--target pico` 可单独选择。输出为 `build/Android/meta/SAOMeadow.apk` 和 `build/Android/pico/SAOMeadow.apk`。两者使用相同的应用 ID，以本地开发密钥签名。本机工具链已配置。换机需要 JDK 17、Android SDK Platform 36、Build Tools 36.1.0、platform-tools、cmdline-tools、Godot 配套的 `android_source.zip` 及调试密钥。专用编辑器的 Android 导出设置应指向这些工具。脚本在独立的构建目录加载厂商插件并校验下载摘要。[导出 Android XR](启动AndroidXR-VR.command)

## 角色和分阶段验收

先看 [头部同机位灰模](docs/原野对照/fig/角色/头部灰模.jpg) 和 [肩背轮廓](docs/原野对照/fig/角色/肩背灰模.jpg)，再看 [双版环拍](docs/原野对照/film/角色/两种建模·全身与脸部环拍.mp4)、[起步急停与衣摆](docs/原野对照/film/角色/两种建模·转身与回摆.mp4)、[同光着色对照](docs/原野对照/film/角色/头肩·同光对照.mp4) 和 [掌心夕光](docs/原野对照/film/角色/掌心·夕光.mp4)。主角可编辑原件在 [制作/角色](制作/角色/原野剑士.blend)。建筑单件由 [Blender 总场](制作/场景/风见原野与海岸.blend) 导出到 [四区构件表](art/world/assembly.json)，资产 GM 独立管理建筑组的坐标。

玩家和竞技场守卫使用同一套 53 骨骼人形，原模采用 T 姿态。52 个面部形态键使用 ARKit 名称，运行时支持眨眼和表情权重输入。待机、行走、双臂咏唱和上半身挥剑经过动画树混合。自制动作可作为后续真人素材重定向的基线。[角色源模型](art/characters/field_swordsman.glb) · [人形骨骼映射](art/characters/humanoid_map.tres) · [Blender 生成脚本](tools/art/forge_swordsman.py)

1. **Mac 和 Vision Pro 切片**。在 Mac 实际渲染菜单和竞技场，检查物品确认、往返和讨伐。Forward+ 场景使用分级石材受光、角色面部阴影图、金属高光、反射探针、SDFGI、体积雾和自制三维调色表。头显使用 Mobile 渲染路径。Vision Pro 已完成真机目标编译。
2. **Android 构建**。已导出 Quest、Pico 两个 arm64 调试 APK，核验签名、OpenXR 组件和厂商清单。模拟追踪输入覆盖菜单射线、手势、剑尖命中、正面格挡、平面碰撞增删及 VR/MR 往返。
3. **设备验收**。仍需在头显上测量帧时间、持续运行后的热降频、菜单触达、空间授权和虚实对齐，并用真人动作与面捕素材验证重定向效果。当前没有设备帧率或与商业游戏画面相似度的测量值。

## Mac 魔法试玩

法杖的卷木、皮革握把、悬浮晶石和护符由原版程序生成。炎爆的六层法阵从外圈向内写出，龙卷从云底落下，奇点合拢时向外抛出符文。术式沿用本项目的输入和伤害判定，炎爆保留短蓄引爆和满蓄三次落点。[Small Magic 源码版本](https://github.com/alan313313/small-magic/tree/v2.2.1) · [版权声明](art/effects/small_magic/LICENSE.txt)


从资产 GM 的实机放映室选择「原野魔法」试玩，会直接以第三人称面向石拱廊，预选 5 号炎爆。按住左键约 1.65 秒：杖端聚光，法阵依次展开，第一颗陨星落下，随后两颗从不同路径撞向相邻区域。提前松手会释放一次紧凑的炎爆。每次撞击单独判定碰撞、震松构件并检查支撑。

用 1 号流火点燃木屋或草地，再切 7 按住左键。风柱逐渐扩张，轻木先起，近处的重块随后受力；经过火场会带起余烬并照亮附近材质。移动准星可以牵引风眼。按 8 轻点可停时，长按可回放碎块、尚未落地的陨星、扬尘与闪光。战斗技能栏和手部术式槽使用原版九枚徽章。凝水单独使用水滴徽章。按 Tab 能查看十种动态法术小样。火球、冰晶、风带、陨石和场景法阵复用游戏里的模型、材质或生成逻辑。[录像对照与实施说明](docs/魔法与场景破坏对照.md)

## 进原野后可以试什么

- **移动城堡。** 从广场水晶转移到北门原野，往左看，面向城堡按 E 接管，空格起降。G 抓起分叉木，J 抓起散放钢管。F 扣住树枝或 T 扣住固定管架，按 B 试一阵风。等吊篮落地、乘员下车，再按停靠键召回。[鸟爪、临时站与原工程对照](docs/移动城堡.md)
- **乘升降台回家。** 在城堡附近按 L 叫梯，走到坡板前按 E。进门后用 WASD 走动、鼠标转头，按 E 和炉火、台灯、草帽、花洒或茶桌互动。F 起飞，再按 F 寻找空地降落。回一楼绿门按 L 下梯。详见[城堡内舱与操作](docs/移动城堡.md#内舱)。
- **送春。** 到河岸，按 V 看第三人称，按住 H 等伙伴落到手心。望向水面再松开。头显可把手掌伸到伙伴下方，另一只手轻抚，再抬高手掌送出。试炼期间先完成战斗。
- **云海归一。** 到有水汽、头顶无遮挡的位置，按 0 选凝水。用 Q 准备，按提示再输入四次 Q、空格或左键。每次有 3.2 秒，提前半秒也接收，错过可以等下一拍。用左右方括号切换 30、65、100 三档魔力，按 Esc 取消。头显里向上聚水再松开以准备，始终保留头部追踪。
- **坐海上列车。** 浮空菜单选 Quest → 地区转移 → 风见海岸，列车停稳时在站台按 E 上车，V 换座，E 回站。T 切换夕照，K 进出海草林。

- **切拱门再让它复原。** 面向石拱廊，按 9，先点一下左键停住现场，再按住左键横划过石柱，松手出斩。斩线决定切面。切断承重部分后，上方砌块会倒下。按 8 并长按左键，可以看到倒塌过程倒放，断面重新合拢。右键可取消尚未释放的斩击。
- **沿河造一条冰路。** 用 2 对准水面，按住左键并移动准星。冰面可以站立和行走，再用 1 击中结冰的位置会融冰。草地上的火会蔓延，用 2 可以灭火，用 4 可以让焦土重新开花。
- **试一次首层讨伐。** 先通过广场水晶到北门原野。走近原野里的青色试炼水晶，按 E 开始山猪试炼。山猪蓄势时会出现地面预警，侧移躲开冲撞，接近后按 F 挥剑，也可以用元素技能。生命归零或讨伐完成后，可以回水晶重试。

| 键位 | 技能 | 按住或松开左键的作用 |
| --- | --- | --- |
| 1 | 流火 | 蓄力后松开发射火球。命中后点燃草地，火场会使附近的木构件散落。 |
| 2 | 霜凝 | 持续喷出霜流，冻结水面、熄灭火焰或短暂冻住山猪。 |
| 3 | 风压 | 蓄力后沿瞄准方向吹飞构件。 |
| 4 | 繁花 | 持续催生花草，覆盖焦土。 |
| 5 | 炎爆 | 展开多层法阵，蓄满召下三颗陨星分段冲击，提前松开释放较小的爆炸。 |
| 6 | 奇点 | 按住吸起周围构件，松开将它们弹散。 |
| 7 | 龙卷 | 按住维持风柱，用准星牵引。风柱穿过燃烧中的地面会卷起火焰。 |
| 8 | 时溯 | 轻点在停止和流动间切换。长按回放最近约 17 秒的世界状态，松开后从该时刻继续。玩家可在时停中走动。 |
| 9 | 雷闪 | 点击停时，再按住、拖划、松开切开建筑。 |
| 0 | 凝水 | 按住聚水，松开泼出。浇灭火焰、浸湿毛束或给脚下补水，配合霜凝使用。 |

## 工程入口

- [Aincrad.tscn](scenes/Aincrad.tscn) 是启动场景。[aincrad.gd](scripts/aincrad.gd) 连接 [第一层空间和转移点](scripts/world/aincrad/first_floor.gd)，并沿用 [meadow.gd](scripts/meadow.gd) 的输入、施法时序和短时历史。历史包含地表、火势、在途攻击、建筑碎块和试炼状态。
- [geography.gd](scripts/world/aincrad/geography.gd) 定义整层坐标、高度、湖面与观景台。[landscape.gd](scripts/world/landscape.gd) 管理北门河谷的地形、河道、植被、地表状态及冰面碰撞。[structures.gd](scripts/world/structures.gd) 组装可破坏建筑、计算支撑关系、切割几何并生成碎块碰撞体。
- [player.gd](scripts/gameplay/player.gd) 管理角色移动和双视角。[arts.gd](scripts/gameplay/arts.gd) 是技能顺序、名称和手册文案的共同来源。[field_trial.gd](scripts/gameplay/field_trial.gd) 管理山猪的追击、预警、冲撞和试炼结果。
- [interface.gd](scripts/ui/interface.gd) 绘制标题、手册、准星、技能栏和试炼状态。[meadow_xr.gd](scripts/xr/meadow_xr.gd) 将头显姿态、空间射线和捏合事件接入同一场景。模型、地表材质和音效在本地生成。

## 验证

Mac 上游戏窗口不在前台时，`python3 -B tools/launch/capture.py live` 可以请运行中的游戏保存自身画面。指定 `SAO_LAUNCH_PORT` 可区分实例。用 `python3 -B tools/launch/capture.py portrait --subjects studio --out build/check/studio` 在独立后台实例中取景。完整复验命令和限制见 [角色与场景](docs/角色与场景.md)。

从项目根目录验证。前两项按项目设置载入当前主场景，第三项在 Mac 的图形渲染器中拍摄入口、NPC、街道和观景台。后面三项用保留的 Meadow 测试场景单独检查共享控制器。

```zsh
./启动游戏（平面游戏）.command --headless --fixed-fps 60 --script tests/aincrad_play.gd
./启动游戏（平面游戏）.command --headless --fixed-fps 60 --script tests/aincrad_xr.gd
python3 -B tools/launch/capture.py aincrad --out build/check/aincrad
./启动游戏（平面游戏）.command --headless --fixed-fps 60 --script tests/sandbox.gd
./启动游戏（平面游戏）.command --headless --fixed-fps 60 --script tests/xr_controls.gd
./启动游戏（平面游戏）.command --headless --fixed-fps 60 --script tests/sorcery.gd
```

## 参考与范围

两段参考视频展示了《Small Magic》沙盒的不同视角。第一段的技能栏有八项，第二段标题画面之后的界面标注 v2.1.0，第九项为 Cleave。风见原野的角色、场景与试炼为本地制作。九法术徽章、元素杖、符文和施法效果取自 Small Magic v2.2.1。杖身网格由作者的生成器导出，符文由原版种子 77 重新绘制，粒子与着色器移植到 Godot。可对照[作者的游戏页](https://patch.gg/games/blendi/small-magic)和[历史版本镜像](https://github.com/alan313313/small-magic)。

界面参考艾恩葛朗特篇的玩家血条与菜单，以及参考工程中的空间交互。原野左侧的大树使用固定种子生成分枝，河岸树冠较窄，林地树冠向外舒展。建筑可物理切割，山体和树木是固定布景。[血条布局参考](https://github.com/qwqcode/SAO-UI) · [XR 交互参考](https://github.com/whx-prog/SubspaceHunter-SAO) · [神树之地](https://www.superagentonline.com/tree)

本工程维护于 `godot-sao` 分支。原版 Unity 项目作交互参考，发布分支中的模型、美术生成脚本和游戏逻辑均来自本工程。
