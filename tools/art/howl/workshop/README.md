# 移动城堡内舱

玩家从风见原野登梯，经过一楼起居室和楼梯，进入卧室、制帽房、浴室与阳台。[操作和复验](../../../../docs/移动城堡.md)

## 独立制作文件

用 Blender 5.2 打开 [移动城堡内舱.blend](../../../../制作/场景/移动城堡/移动城堡内舱.blend)。全部几何与 28 张贴图保存在同一个文件内，外部库数量为零。时间轴可检查吊篮、绿门、蛋壳和火焰。相机位于「10 日光与镜头」。保留其他场景和角色的原件。

室内的比例、动线和陈设以本机的《GPT6.3 Astra复刻哈尔的移动城堡，梦回童年》为准。推门时钟和吊锅之间能看见炉火。从餐桌侧面看，窗下是红软座。上楼转向后，月亮门和水滴门分列走廊两边。

- 主网格按房间和用途分组。移动件以 `Car` 或 `Move` 开头，保留枢轴和对象名。材质的 `surface` 属性决定游戏里的着色方式。
- 在 Blender 中编辑后，使用当前文件导出。静态房间的光照来自局部坐标烘焙，运行时再加当前太阳、台灯和炉火。预览用等密度网格表现火焰，游戏实时采样原始体积场。两种渲染器的输出会有差异。
- 立体火焰、表情曲面和材质纹理来自项目「参考」内的 `howls-moving-castle` 5b24c87。原始工程、影片、浏览器展示页均不进入游戏包。[技术来源与第三方许可](../../../../art/licenses/Howl-interior.txt)
- 碰撞长方体和交互点记录在场景自定义属性 `floor_layout`。手工移动大型家具时同步调整对应的形状和交互点，再走一遍路线。场景以米为单位，数据使用 Godot 的 Y 向上坐标。二楼局部坐标经过 `attic_layout.py` 中的刚体变换。

## 从当前 Blender 文件导出

在 SAO 根目录执行。下面的 GODOT 指向 Godot 4.8 可执行文件。需要 C++17 编译器和带 NumPy、SciPy 的 Python 3。导出无需原视频、原仓库、Node 或网络。

```sh
set -eu
export HOME_STAGE="$(mktemp -d)"
workshop="$PWD/tools/art/howl/workshop"
model="$PWD/制作/场景/移动城堡/移动城堡内舱.blend"
export BLENDER_USER_RESOURCES="$HOME_STAGE/blender-data"
mkdir -p "$BLENDER_USER_RESOURCES"
/Applications/Blender.app/Contents/MacOS/Blender --background --factory-startup --disable-autoexec "$model" --python-exit-code 1 --python "$workshop/build.py" -- --export-only
clang++ -std=c++17 -O3 -ffast-math -pthread "$workshop/light.cpp" -o "$HOME_STAGE/light"
TEXELS=57 python3 "$workshop/unwrap.py"
"$HOME_STAGE/light" "$HOME_STAGE/rays" 30
TEXELS=57 python3 "$workshop/unwrap.py" save
"$GODOT" --headless --path . --script "$workshop/pack.gd"
printf '%s\n' "$HOME_STAGE"
```

检查输出目录中的 `basket.scn` 和 `cabin.scn`。载客与登梯共用同一部吊篮。两份模型要一起更新到 `art/world/howl/`，再运行 [实机走访路径](../../../../tests/howl_cabin_movie.gd) 和 [通行测试](../../../../tests/howl_cabin.gd)。关闭临时验证进程后再清理该目录。

## 从蓝图重建

此入口用于生成新的工作副本。已有手工修形时优先保留并导出当前文件。执行前另开临时目录，确认 Node 可读取本机已有的 `@napi-rs/canvas`，Python 能读取 scikit-image。原始校验值在 `import_stove.cjs`。重新生成时只读取「参考」目录。

```sh
set -eu
export HOME_STAGE="$(mktemp -d)"
workshop="$PWD/tools/art/howl/workshop"
node "$workshop/import_stove.cjs"
node "$workshop/paint.cjs"
python3 "$workshop/isoflame.py"
/Applications/Blender.app/Contents/MacOS/Blender --background --factory-startup --disable-autoexec --python-exit-code 1 --python "$workshop/build.py"
```

## 录制

`tests/howl_cabin_movie.gd` 在 Meadow 场景从正式出生点行走，记录时隐藏 HUD。玩家位置由行走、吊篮和甲板更新。镜头由脚本编排。验证目录中将视口宽高设为 1920 × 1440，帧率固定 60 Hz，对应参考视频的 4:3 画幅。预演可用 `-- --angles` 间隔取帧。录制时使用 `--write-movie` 保存 PNG 序列和游戏音频。裁去开头 8 帧预热与最后退出帧，按 `CABIN VISIT` 输出的步数等长截取音频。预演与录制数据应另存到项目外的验证目录。
