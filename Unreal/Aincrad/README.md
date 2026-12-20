# 艾恩葛朗特

Super Agent Online 的独立 UE 5.9 C++ 工程。使用米制坐标，东、北、上分别是 X、Y、Z，转入 UE 时交换前两轴并乘一百。项目目录外没有运行时资产依赖。旧 Godot 工程保留为对照。

## 第一阶段

- 一百层共用一组几何数据。底盘直径 10 km，楼板间净高 100 m，暂用板厚 8.6 m。F01 起始之城、湖区、北端迷宫和 F02 入口局部有步行核查。更高处只有外观与楼板。实测范围和推定值见 [进度](Docs/进度.md)。
- 桌面默认在南城柱廊下，方向键或鼠标转头，WASD 行走。北塔的六百级楼梯穿过二层真实开口。路线检查使用输入、实体碰撞和独立的三角网格复核。
- 在项目根目录运行 `zsh check.zsh` 检查引擎与插件。安装完整后用 `zsh check.zsh editor` 构建 Mac 编辑器模块。用 UE 5.9 打开 `Aincrad.uproject`，从 Entry 的运行时 GameMode 开始。头显实际输入和设备性能另作验收。

## 复验和离线取景

```sh
zsh Validation/run.zsh check
zsh Validation/run.zsh all
AINCRAD_ART=1 zsh Validation/run.zsh stills
```

需要 Xcode、macOS Metal 和 FFmpeg。每条命令可在最后另传产物目录，默认写入被忽略的 `LocalProof`。白模和上色复拍请用不同目录。所有帧由共享 C++ 空间和输入记录取样，取景工具没有第二份战斗或移动逻辑。一次步行的逐帧记录包含时间、脚底、朝向、眼高、前进及横移轴。路线 `full` 保存 10 Hz 数据，影片每 24 行取一帧并以 30 fps 播放，相当于 72 倍。

进场取景使用 `Validation/run.zsh check` 的轨迹。在已完成 `all` 的目录中执行以下命令。音频生成需要 Python、NumPy 和 SciPy。

```sh
set -o pipefail
AINCRAD_ART=1 LocalProof/bin/proof 3840 2160 6144 36 welcome LocalProof/trace/welcome.csv | ffmpeg -y -f rawvideo -pixel_format rgba -video_size 3840x2160 -framerate 30 -i pipe:0 -vf 'scale=1920:1080:flags=lanczos:out_color_matrix=bt709,format=yuv420p' -color_primaries bt709 -color_trc bt709 -colorspace bt709 -c:v libx264 -crf 15 -preset fast LocalProof/view.mp4
python3.13 Validation/sound.py LocalProof/clock.wav --cue welcome --trace LocalProof/trace/welcome.csv --stems
ffmpeg -y -i LocalProof/view.mp4 -i LocalProof/clock.wav -map 0:v -map 1:a -c:v copy -c:a aac -b:a 256k -movflags +faststart LocalProof/entry.mp4
```

## 来源

场景、接触网格、镜头和配乐独立制作。[Poly Haven](https://polyhaven.com/license) 的八组 CC0 表面及其校验值见 `Art/Surfaces/sources.json`。[WhisperingEarth 的鸟鸣](https://freesound.org/people/WhisperingEarth/sounds/798842/)和 [Kenney 的脚步](https://cc0-sounds.exi.software/collection/kenney_impactsounds/)按 CC0 使用，来源见 `Art/Field/sources.json`。考据视频、原声和外部作品图没有进入本工程。
