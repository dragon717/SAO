# 刀剑神域 · 风见原野

一个可以直接游玩的 Godot 4.8 RC1 单人原型。场景设在艾恩葛朗特第一层。木屋、石拱廊、瞭望塔和木桥共用一套构件破坏系统。两种视角操作同一个角色，切换镜头后会保留地表、碎块、技能选择和试炼进度。

## 运行

本机双击 [启动游戏.command](启动游戏.command)，进入标题画面后点击「进入原野」或按 Enter。运行 `./启动游戏.command --editor` 可打开项目专用编辑器。游戏运行时无需联网。

本项目使用独立的 Apple Silicon 版 Godot 4.8 RC1。换一台 Mac 时，将官方编辑器解压到 `~/Library/Application Support/SAO/Godot/4.8-rc1/Godot.app`，在它旁边放一个名为 `_sc_` 的空文件，即可将编辑器设置和模板都存放在该目录。也可以用环境变量 `SAO_GODOT_DIR` 指定同样结构的目录。[官方编辑器与模板下载](https://github.com/godotengine/godot-builds/releases/tag/4.8-rc1)

WASD 移动，鼠标转向，空格跳跃。轻按 Shift 冲刺，长按疾跑。V 在第一人称和肩后第三人称间切换。数字 1–9 或滚轮选择技能，Tab 打开剑技手册。Esc 或按住右键向下划打开浮空菜单，M 切换声音，R 打开原野复原确认窗。蓝色勾或 Enter 确认，红色叉或 Esc 取消。

## 浮空菜单

左侧展示角色当前的装备形象、等级和生命。中央五枚圆钮依次打开装备、队伍、消息、任务和系统。可在装备页切换九种剑技，在水晶附近从 Quest 接受试炼，在 System 切换声音、视角或复原原野。左上角的阶梯形血条读取试炼生命值，受伤和时溯都会改变显示。[浮空菜单实机截图](docs/浮空菜单实机.png)

## Vision Pro

目标为 visionOS 26 及以上的 Apple Vision Pro。使用 Godot 原生 visionOS 接口、Metal Mobile 渲染器和全沉浸空间。启动后看向「进入原野」，右手捏合确认。左手捏合打开菜单，再次捏合返回。菜单在打开处悬浮。

- **施法与挥剑**。看向目标，右手捏住蓄力或持续施法，松开释放。在 Equipment 选择「装备单手剑」后，面向近处的山猪捏合挥剑。雷霆大斩先捏合一次停时，再次捏住、横划并松开。
- **移动与试炼**。可在现实空间小步移动。远距离移动时打开 System，选「转移到视线落点」，看向附近空旷的地面并用右手捏合。在水晶附近打开 Quest 即可接受讨伐。
- **本地导出**。SAO 专用编辑器使用配套的 `editor_data/export_templates/4.8.rc1/visionos.zip`。双击 [导出VisionPro.command](导出VisionPro.command) 生成 Xcode 工程和未签名的 arm64 真机应用。打开 `build/visionOS/SAOMeadow.xcodeproj`，在 Signing & Capabilities 中选择自己的 Team 和可用的 Bundle Identifier，再选择已配对的 Vision Pro 运行。当前已通过真机目标编译与模拟追踪输入测试，佩戴体验和机上帧率待实测。RC1 官方模板只提供真机引擎库。[Godot 官方 visionOS 说明](https://godotengine.org/article/godot-apple-vision-pro/)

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

本工程维护于 `godot-sao` 分支。桌面键鼠与 Vision Pro 共用一套玩法脚本，Quest、Pico 和 MR 透视仍属于后续适配范围。
