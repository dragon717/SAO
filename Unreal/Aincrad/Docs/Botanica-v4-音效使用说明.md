# Botanica v4 音效使用说明

在 SAO 里做音效，直接从素材库挑音频即可。剪片时想在时间线上快速试听、替换，再安装 Adobe 面板。本文以本机这份 v4 和 Aincrad 的 UE 5.9 工程为准。

## 找到并试听素材

在 Finder 按 ⇧⌘G，粘贴下面的路径。选中文件按空格试听，用方向键切换。

```text
~/Code/Botanica v4 520+ SFX/Botanica V4/
```

- 打开里面第二层 `Botanica V4/`，主库有 545 条音频。
- 打开同级 `__ Bonus SFX __/`，另有 93 条音频、7 个视频教程和一个含 20 个预设的文件。
- 两库合计 635 个 WAV、3 个 MP3。随包文字教程里的 330+ 是旧数字。
- 据木鸟确认，已获作者授权，可无限制制作、加工和使用作者提供的这批免费商用音频。选用时记下原文件相对路径、处理方式和游戏事件，便于以后重做。Adobe、Mister Horse 等工具各自的许可单独处理。

## 按动作挑声音

以下是试听起点，尚未替换游戏资产。目录名保留了原包的下划线。

| 玩家动作 | 优先试听 | 对齐位置 |
|---|---|---|
| 点击菜单 | `Button __` | `touch` 对齐确认瞬间，连点时检查尾音堆叠 |
| 空挥、命中、格挡 | `Transition _/Botanical`、`Impact & Hit __` | 挥动用 `swipe`，接触再按事件播放 `hit` 或 `block`。空挥不应有撞击声 |
| 蓄力、取消 | `Power Down & Up ____` | 试比 1 秒和 2 秒版本。允许中断的长音要能在取消时停下 |
| 水晶碎裂或消散 | `Granular __`、`Granular Combo __` | 先对齐破裂瞬间，再铺颗粒尾声 |
| 原野环境 | 加赠库的 `Ambience __`、`BG (Atmosphere) __` | 连听两轮检查接缝，切区时淡出旧环境声 |

## UE 实例 · 给挥剑换一条破风声

1. **做试听副本。** 从主库挑 `Transition _/Botanical/Botanical Whoosh (1).wav`。在副本上裁掉多余前导静音，保留自然尾音。素材采样率和位深不统一，建议先导出 48 kHz、16 位 PCM WAV。需要定位的单点声源优先试单声道，合并后复听是否变薄。保留原件。
2. **先试音。** 在 UE 内容浏览器的临时测试目录导入副本，双击 Sound Wave 试听。与原来的 `swipe` 对比音量和动作时机。临时名称不会自动绑定到挥剑事件。
3. **确认后再替换。** 先保留旧 WAV 和资产的可恢复版本。将选定副本放到工程的 `Art/Audio/swipe.wav`，在内容浏览器打开 `Content/Runtime/Audio`，右键 `swipe`，核对导入源后执行 Reimport。若源路径不同，用 Reimport With New File 指向该 WAV。保存资产，重新进入游戏验证。
4. **单独核对 Vision Pro。** visionOS 在能加载时优先播放 `Legacy_sweep`。若两端要使用同一声音，还要按相同步骤更新 `Art/LegacySound/Legacy_sweep.wav` 和对应资产。头显端另有随动作强度变化的音高，需要真机复听。

**换了 WAV 仍听到旧声音？** 两个导入脚本都会跳过已存在的同名资产。只覆盖磁盘文件再跑脚本不会刷新已有 Sound Wave。也要检查是否走了 visionOS 的优先分支。

| 工程入口 | 实际作用 |
|---|---|
| [常规导入](../Editor/build_materials.py) | 只扫描 `Art/Audio/` 第一层的 `*.wav`，导入到 `/Game/Runtime/Audio/`。脚本还会处理材质 |
| [移动端导入](../Editor/FieldMobile/build_field_mobile.py) | 扫描 `Art/LegacySound/Legacy_*.wav`，导入同一资产目录 |
| [事件名称](../Source/Aincrad/Play/Play.cpp) | `cueName()` 决定常规资产名。增加新事件时同步核对枚举、名称表和加载范围 |
| [加载与播放](../Source/Aincrad/FieldPawn.cpp) | `Enter / Touch / Dismiss / Reveal` 使用 2D 播放，其余常规事件按位置播放。检查声源衰减和空间化设置后再判断听感 |

验收时分别做一次空挥、命中、连续挥击，再转头听左右方位。检查有没有重复触发、爆音、动作和声音错位。当前按位置播放的短音没有保留可停止的组件，持续蓄力或环境循环如需中断，应另用可控的 Audio Component，并测试取消、切区、时停和复原。

## Premiere Pro / After Effects 剪片

1. 从 [Mister Horse 官网](https://misterhorse.com/animation-composer) 下载 Product Manager，为对应 Adobe 软件安装 Animation Composer。视频里的 [Premiere Composer 已改名](https://misterhorse.com/what-s-new/premiere-composer-renamed-to-animation-composer)。
2. 在 Adobe 软件的窗口菜单打开面板，进入 [User Library](https://help.misterhorse.com/hc/en-us/articles/360010189537-User-Library-Help)，用 `Add path…` 或 `+` 添加主库。加赠库可单独添加所需的音频子目录，避免把教程视频也索引进去。
3. 在 Premiere 中移动播放头，点音效预听，用 `Add` 插入。选中时间线上的片段后用 `Replace` 换声。试用 `Reverse` 倒放、`Pitch` 变调，常用声音可收藏。
4. 在 Premiere 的效果面板右键 `Presets`，选择 `Import Presets…`，导入 `__ Bonus SFX __/Presets/20 Botanica Presets.prfpset`。把预设拖到音频片段上试听。UE 使用导出的音频，不能直接加载该预设。

随包 `__ Bonus SFX __/Tutorials/` 中，第 1 个视频讲安装，第 2 个讲添加、替换、倒放和变调，第 3 个讲预设导入。第 4 至 6 个分别演示声音修改、音乐转场和低通暂停效果。
