# 人物灰模的制作和复验

这是独立的模型验证目录。人物交付文件放在本机的 `LocalProof/Atelier/Forms/Review`。验证、参考原件和中间数据都留在游戏内容目录以外。

## 先看结果

在 Aincrad 项目目录下打开 `LocalProof/Atelier/Forms/Review/角色灰模-360度.mp4`。前 10 秒看正面到后颈的发束与侧脸，后 10 秒看两具人台的比例。头部和素体分别有四视图。无发图用于检查头颅与颈口。

主体文件只有 Body、Head、Hair。服装、鞋和戒指存放在单独的 Asuna-Outfit.glb 中。两个角色均可独立导入身体、头和头发。分件已经裁掉不参与变形的骨骼分支，合装时按骨名和绑定矩阵匹配，切勿按数组下标合并。独立头和独立身体互为接合件，颈口有意开放。

## 从本机原件重建

在 Unreal/Aincrad 下运行。重新验证使用新的独立批次，已验收的 Review 保持原样。

```zsh
zsh Validation/Atelier/Forms/build.zsh
```

- 默认读取 `~/Downloads/Asuna-Robotic-Head/kk_Asuna/asuna.blend`。可以将同结构的文件路径作为第一个参数传入。脚本按本批作者文件中的对象名、材质槽和骨架读取，不能直接用作通用模型转换器。
- 机器上使用 Apple Silicon、Blender 5.3.1、UE 5.9 随附的 cgltf 头文件、Clang、Metal、Python 3 的 NumPy 和 SciPy、FFmpeg 与 ffprobe。环境变量 `BLENDER_BIN`、`UE_ROOT` 和 `FORMS_WORK` 可以替换本机路径。设 `NO_MOVIE=1` 可以只验模型与静帧。
- `read_author.py` 在后台以工厂配置读取必要的顶点、骨骼、权重、表情和眉眼发片遮罩，关闭工程脚本与在线访问。Blender 只负责读取和回读，不保存作者文件。
- `Forms.cpp`、`Surface.h` 和 `Retopology.h` 处理体型、五官、后脑封口、表面平滑与局部边折叠。`ShortHair.cpp` 生成桐人的短发。`Outfit.cpp` 只改独立裙装的前片凹陷。
- `assemble.py` 和 `glb_writer.py` 负责数据封装与保留有效表情位移。`Check.cpp` 核验索引、法线、权重、逆绑定矩阵与非空表情位移。`validate.py` 对照颈口和重新布线区域。`reopen.py` 用空白 Blender 进程独立导入每个成品。
- `Show.cpp` 只读取已导出的 GLB，用 C++ 和 Metal 绘图。四张大图分进程出图，避免同时保留多批图形资源。FFmpeg 只封装和压缩画面。

每个运行批次在终端打印位置。模型在 `neutral/glb`，四视图在 `neutral/readback/proof`，视频在 `neutral/readback/frames/turntable.mp4`。中间数据包含本地作者资产，仅保留作本地研究。

## 边界

亚丝娜保留角色源文件中的面部风格和发型。桐人弃用了下载目录里未完成的男性网格，使用共用人体拓扑重新塑形，以用户提供的黑衣剑士画面为主要依据。模型当前是无皮肤贴图的非写实成年服装人台。头部颜色信息仅包含灰阶眉眼与透明遮罩。没有绑定游戏战斗动作，桐人短发随头骨整体运动。衣物动态、人物运动中的变形、MetaHuman、UE 运行效果和头显帧率仍需分别验收。
