# 角色剪裁、护具与动作复验

工程内入口为 `Validation/Atelier/Forms/Fitting/run.zsh`，从 `Unreal/Aincrad` 运行。每次复拍在项目的 `LocalProof/Atelier/Forms/Fitting/Run-*` 新建目录，保留既有试片。用 `FIT_OUTPUT` 可指定另一个独立目录。C++ 负责解算、蒙皮和几何，Metal 负责取景，FFmpeg 负责视频编码。

| 命令 | 操作 |
|---|---|
| `zsh Validation/Atelier/Forms/Fitting/run.zsh boards` | 用相同视角检查便装、绗缝软甲、分片硬甲和抬臂、深蹲姿势 |
| `zsh Validation/Atelier/Forms/Fitting/run.zsh cut` | 对照两具人台的原版与短摆版，导出实际裁片 SVG |
| `zsh Validation/Atelier/Forms/Fitting/run.zsh cut Kirito "$PWD/Validation/Atelier/Forms/Fitting/cuts/Kirito-scout.cut"` | 对指定角色和指定版型改裁，第三个参数给绝对路径 |
| `zsh Validation/Atelier/Forms/Fitting/run.zsh models` | 从本地动作包导出六件分层静态 GLB 并用 cgltf 独立回读 |
| `zsh Validation/Atelier/Forms/Fitting/run.zsh cloth` | 记录布料约束、位移、耗时和关节角度 |
| `zsh Validation/Atelier/Forms/Fitting/run.zsh film` | 生成双人衣装与关节限位试片 |
| `zsh Validation/Atelier/Forms/Fitting/run.zsh cook` | 将两人的 61 项动作分别烘焙成 ACM2，逐帧和制作姿态比对 |
| `zsh Validation/Atelier/Forms/Fitting/run.zsh audit` | 校验握柄、落脚、支撑窗口、背包和靴底 |
| `zsh Validation/Atelier/Forms/Fitting/run.zsh sheets` | 输出双人同相位连拍。翻滚副机位独立去除发型遮挡，主机位保留发型 |
| `zsh Validation/Atelier/Forms/Fitting/run.zsh actions` | 从动作包制作双人审片。正式交付另按逐项审查记录验收 |

## 本机输入与迁移

- 工作目录的模型和参考动作是本机制作材料。使用获授权的两人 GLB 放到 `LocalProof/Atelier/Forms/Fitting/glb/Kirito.glb`、`Asuna.glb`。仅重建本机素体时用 `bodies` 从同级历史批次 Mia 的锁定文件创建新副本。身体修形保留头、发、骨架和表情的原始数据块。
- `clips/Source.acm` 是本机七条 60 Hz 来源动作的离线输入，`source` 从下载目录读取已获授权的 FBX。文件名见脚本，`FIT_ORIGINALS` 可改源目录。使用随 UE 5.9 安装的 FBX SDK，不把它引入游戏模块。翻滚参考来自 `Art/People/Motion.bin`。
- `cook` 输出 `Kirito-61.acm` 和 `Asuna-61.acm`。回读验证后将新批次放到上述 Fitting 目录的 clips 下，保留前一版。导出成品模型与双人动作播放只读打包数据，不再解析源 FBX。单独运行 `audit` 时，额外的靴底检查会从原始动作重新求解。
- Mac 需要 Apple Silicon、Xcode、Metal、已安装的 UE 5.9 与 FFmpeg。仅重做模型使用 NumPy。引擎目录默认为 `/Users/Shared/Epic Games/UE_5.9`，可设置 `UE_ROOT`。
- 本机授权来源、缓存、成片及个人签名设置不入 Git。头身基准和源动作也不属于通用游戏包。运行时保留原有角色数据与手部追踪，试装镜头与头显镜头分别验收。

## 第一人称双手

从 UE 工程目录执行下列命令。输入目录中保留各自的 `Kirito.glb` 和 `Asuna.glb`。先在独立复验目录中放入待匹配的 `Traveler0.bin` 和 `Traveler1.bin`，脚本会检查每一侧腕骨的位置。完整 GLB 留在制作区。

```sh
python3 Validation/Atelier/Forms/Fitting/pack_hands.py "$FITTED_GLB_DIR" "$HAND_PROOF_DIR"
```

每位角色输出 Left 和 Right 两份数据。使用原始掌面、指尖、骨段法线及蒙皮，保留腕后 52 毫米以内可被袖口覆盖的连接。游戏实际读取 `Art/People/Traveler0Left.bin` 至 `Traveler1Right.bin`。打包后核对四份二进制与资源清单。详见[手部规范](../../../../Docs/角色规范/03-骨骼动作规范.md) 和 [输入测试](../../../../Tests/HandFrame.cpp)。

## 修改与测试

先改 cuts 下的参数副本，检查缝合边、摆长和袖宽。版型和解算在 `Source/Aincrad/Wear`，紧凑读取在 `Source/Aincrad/Animation`。衣物几何在 `Tailor.h`，分层护甲在 `Armour.h`，保护和限位参数在 `Protection.h`。不要把美术试片的帧率当作设备帧率。详见[服装和护甲规范](../../../../Docs/裁衣与护甲.md)。
