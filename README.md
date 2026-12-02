# 刀剑神域 · 风见原野

一个可以直接游玩的 Godot 4.8 RC1 单人原型。场景设在艾恩葛朗特第一层。木屋、石拱廊、瞭望塔和木桥共用一套构件破坏系统。两种视角操作同一个角色，切换镜头后会保留地表、碎块、技能选择和试炼进度。

## 运行

本机双击 [启动游戏.command](启动游戏.command)，进入标题画面后点击「进入原野」或按 Enter。运行 `./启动游戏.command --editor` 可打开项目专用编辑器。游戏运行时无需联网。

本项目使用独立的 Apple Silicon 版 Godot 4.8 RC1。换一台 Mac 时，将官方编辑器解压到 `~/Library/Application Support/SAO/Godot/4.8-rc1/Godot.app`，在它旁边放一个名为 `_sc_` 的空文件，即可将编辑器设置和模板都存放在该目录。也可以用环境变量 `SAO_GODOT_DIR` 指定同样结构的目录。[官方编辑器与模板下载](https://github.com/godotengine/godot-builds/releases/tag/4.8-rc1)

WASD 移动，鼠标转向，空格跳跃。轻按 Shift 冲刺，长按疾跑。V 在第一人称和肩后第三人称间切换。数字 1–9 或滚轮选择技能，Tab 打开剑技手册。Esc 或按住右键向下划打开浮空菜单，M 切换声音，G 按住正面格挡，R 打开当前区域的复原确认窗。绿色勾或 Enter 确认，红色叉或 Esc 取消。

## 浮空菜单

菜单对照原作者演示和上游 `a95679e` 的菜单、物品和手势脚本重建。点击中央圆钮会交换选中位置，左侧切换角色或类别说明，右侧展开子项。选择 Self → Items → 单手剑，点绿勾装备，点红叉取消。Self → Equipment 可更换钢甲和轻装，Skills 打开九种剑技。Messages 记录本局发生的事件。[原作者演示](https://www.bilibili.com/video/BV13h4y1B71P/) · [上游菜单脚本](https://github.com/whx-prog/SubspaceHunter-SAO/blob/a95679ef022024485f4d412121cec5bf1f1e5c58/Assets/SubspaceHunter/Script/WangSiFu/UI/Main_menuClick.cs) · [本版实机截图](docs/浮空菜单实机.png)

选择 **Quest → 地区转移 → 回廊竞技场** 即可到达直径 25 米的浮空圆台。走近水晶接受山猪讨伐。原野和竞技场分别保留试炼、地表、碎块、时停和回溯历史。标题或 System 中的「操作教程」支持逐页查看。[竞技场实机截图](docs/回廊竞技场实机.png)

## Vision Pro

目标为 visionOS 26 及以上。空间菜单在眼前 1.7 米展开。左手捏合或用已追踪的左手腕向下划可打开菜单，向左划可收起。看向按钮并右手捏合确认。使用手柄时，右手射线指向菜单，扳机确认。

- **施法与挥剑**。装备元素杖可捏合蓄力、拖动或施法。装备单手剑后，裸手捏合可近战攻击。接入持续追踪的手柄时按剑尖移动速度与扫过的路径判定命中，左握把格挡正面攻击，右握把切换持剑与持杖。
- **转移与透视**。在虚拟场景可用左摇杆或 System 中的「转移到视线落点」。System → 进入现实空间会请求系统透视，保留试炼水晶与敌人。允许世界感知后，ARKit 的水平和垂直平面网格参与碰撞和接影。拒绝授权或设备暂时没有识别到地面时，使用水平参考地面。
- **真机工程**。将配套 `visionos.zip` 放入专用编辑器的 `editor_data/export_templates/4.8.rc1/` 后，双击导出脚本。它把 ARKit 桥接编入 Xcode 工程并构建未签名 arm64 应用。用自己的 Team 和 Bundle Identifier 签名后可部署至已配对的设备。[导出 Vision Pro](导出VisionPro.command) · [Godot 官方说明](https://godotengine.org/article/godot-apple-vision-pro/)

## Quest 和 Pico

两个 Android 目标使用 Godot Mobile、OpenXR 和 OpenXR Vendors 5.2.0。共享的动作映射覆盖 Touch、Pico 4 及受运行时支持的手部交互。具备 Alpha Blend 的运行时可以从 System 进入现实空间。设备提供空间实体时，平面跟踪器的网格和姿态用于碰撞和接影。支持 90 Hz 的运行时会收到 90 Hz 刷新率请求。[Godot Android XR 部署说明](https://docs.godotengine.org/en/latest/tutorials/xr/deploying_to_android.html)

双击导出脚本可分别生成 `build/Android/meta/SAOMeadow.apk` 和 `build/Android/pico/SAOMeadow.apk`。两者使用相同的应用 ID，以本地开发密钥签名。本机工具链已配置。换机需要 JDK 17、Android SDK Platform 36、Build Tools 36.1.0、platform-tools、cmdline-tools、Godot 配套的 `android_source.zip` 及调试密钥。专用编辑器的 Android 导出设置应指向这些工具。脚本在独立的构建目录加载厂商插件并校验下载摘要。[导出 Android XR](导出AndroidXR.command)

## 角色和分阶段验收

玩家和竞技场守卫使用同一套 53 骨骼人形，原模采用 T 姿态。52 个面部形态键使用 ARKit 名称，运行时支持眨眼和表情权重输入。待机、行走和上半身挥剑经过动画树混合。自制动作可作为后续真人素材重定向的基线。[角色源模型](art/characters/field_swordsman.glb) · [人形骨骼映射](art/characters/humanoid_map.tres) · [Blender 生成脚本](tools/art/forge_swordsman.py)

1. **Mac 和 Vision Pro 切片**。在 Mac 实际渲染菜单和竞技场，检查物品确认、往返和讨伐。Forward+ 场景使用分级石材受光、角色面部阴影图、金属高光、反射探针、SDFGI、体积雾和自制三维调色表。头显使用 Mobile 渲染路径。Vision Pro 已完成真机目标编译。
2. **Android 构建**。已导出 Quest、Pico 两个 arm64 调试 APK，核验签名、OpenXR 组件和厂商清单。模拟追踪输入覆盖菜单射线、手势、剑尖命中、正面格挡、平面碰撞增删及 VR/MR 往返。
3. **设备验收**。仍需在头显上测量帧时间、持续运行后的热降频、菜单触达、空间授权和虚实对齐，并用真人动作与面捕素材验证重定向效果。当前没有设备帧率或与商业游戏画面相似度的测量值。

## 进原野后可以试什么

- **切拱门再让它复原。** 面向石拱廊，按 9，先点一下左键停住现场，再按住左键横划过石柱，松手出斩。斩线决定切面。切断承重部分后，上方砌块会倒下。按 8 并长按左键，可以看到倒塌过程倒放，断面重新合拢。右键可取消尚未释放的斩击。
- **沿河造一条冰路。** 用 2 对准水面，按住左键并移动准星。冰面可以站立和行走，再用 1 击中结冰的位置会融冰。草地上的火会蔓延，用 2 可以灭火，用 4 可以让焦土重新开花。
- **试一次首层讨伐。** 走近出生点前方的青色水晶，按 E 开始山猪试炼。山猪蓄势时会出现地面预警，侧移躲开冲撞，接近后按 F 挥剑，也可以用元素技能。生命归零或讨伐完成后，可以回水晶重试。

| 键位 | 技能 | 按住或松开左键的作用 |
| --- | --- | --- |
| 1 | 流火 | 蓄力后松开发射火球。命中后点燃草地，火场会使附近的木构件散落。 |
| 2 | 霜凝 | 持续喷出霜流，冻结水面、熄灭火焰或短暂冻住山猪。 |
| 3 | 风压 | 蓄力后沿瞄准方向吹飞构件。 |
| 4 | 繁花 | 持续催生花草，覆盖焦土。 |
| 5 | 炎爆 | 展开多层法阵，蓄满自动爆发，提前松开可释放较小的爆炸。 |
| 6 | 奇点 | 按住吸起周围构件，松开将它们弹散。 |
| 7 | 龙卷 | 按住维持风柱，用准星牵引。风柱穿过燃烧中的地面会卷起火焰。 |
| 8 | 时溯 | 轻点在停止和流动间切换。长按回放最近约 17 秒的世界状态，松开后从该时刻继续。玩家可在时停中走动。 |
| 9 | 雷霆大斩 | 点击停时，再按住、拖划、松开切开建筑。 |

## 工程入口

- [Meadow.tscn](scenes/Meadow.tscn) 和 [meadow.gd](scripts/meadow.gd) 连接场景、输入、施法时序和短时历史。历史包含地表、火势、在途攻击、建筑碎块和试炼状态。
- [landscape.gd](scripts/world/landscape.gd) 生成地形、河道、植被与浮空城，并管理地表状态及冰面碰撞。[structures.gd](scripts/world/structures.gd) 组装可破坏建筑、计算支撑关系、切割几何并生成碎块碰撞体。
- [player.gd](scripts/gameplay/player.gd) 管理角色移动和双视角。[arts.gd](scripts/gameplay/arts.gd) 是技能顺序、名称和手册文案的共同来源。[field_trial.gd](scripts/gameplay/field_trial.gd) 管理山猪的追击、预警、冲撞和试炼结果。
- [interface.gd](scripts/ui/interface.gd) 绘制标题、手册、准星、技能栏和试炼状态。[meadow_xr.gd](scripts/xr/meadow_xr.gd) 将头显姿态、空间射线和捏合事件接入同一场景。模型、地表材质和音效在本地生成。

## 验证

在项目根目录执行以下命令。检查会加载实际主场景，送入键鼠输入，并推进 Godot 物理帧。

```zsh
./启动游戏.command --headless --fixed-fps 60 --script tests/sandbox.gd
./启动游戏.command --headless --fixed-fps 60 --script tests/xr_controls.gd
```

## 参考与范围

两段参考视频展示了《Small Magic》沙盒的不同视角。第一段的技能栏有八项，第二段标题画面之后的界面标注 v2.1.0，第九项为 Cleave。本项目按这两段录像的玩法和操作顺序独立实现，场景、角色、技能表现和可选试炼为本地制作。可对照[作者的游戏页](https://patch.gg/games/blendi/small-magic)和[历史版本镜像](https://github.com/alan313313/small-magic)。

界面参考艾恩葛朗特篇的玩家血条与菜单，以及参考工程中的空间交互。原野左侧的大树使用固定种子生成分枝，河岸树冠较窄，林地树冠向外舒展。建筑可物理切割，山体和树木是固定布景。[血条布局参考](https://github.com/qwqcode/SAO-UI) · [XR 交互参考](https://github.com/whx-prog/SubspaceHunter-SAO) · [神树之地](https://www.superagentonline.com/tree)

本工程维护于 `godot-sao` 分支。原版 Unity 项目作交互参考，发布分支中的模型、美术生成脚本和游戏逻辑均来自本工程。
