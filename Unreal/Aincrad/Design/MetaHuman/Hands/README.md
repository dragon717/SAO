# Ren 双手

只需将 RenHands.h 与 RenLeft.bin、RenRight.bin 接入运行时。纯 C++17，依赖标准库。每手约 482 KiB，左手 6218 顶点 / 11572 三角，右手 6208 顶点 / 11550 三角。按 UE 源绕序。UV 已转到 0–1，直接采样上一级 Ren_Hands_Basecolor.png。

```cpp
renhands::Rig rig;
if (!rig.load(bytes, byteCount)) return;
std::vector<renhands::Vertex> stream;
auto j = rig.script(renhands::Pose::Sword, wrist, forward, palmNormal, grip);
if (rig.skin(j, elbow, stream, wristRoll)) {
    // stream[i].position / normal / u / v, rig.indices
}
```

加载一次，逐帧复用 stream。脚本与追踪坐标均以米为单位，X 向右、Y 向前、Z 向上。j[0] 腕，1–4 拇、5–8 食、9–12 中、13–16 无名、17–20 小，从根到尖。追踪帧按 xyz 拷入 Joints 后直接 skin，失败时保留上一帧。脚本 forward 是腕指向中指根，palmNormal 为掌心向外，不能共线。摊掌 Open、握剑 Sword、捏取 Pinch、持杖 Staff，grip 从 0 到 1。右手持竖杖示例 forward=(0,1,0)，palmNormal=(-1,0,0)，左手则 palmNormal=(1,0,0)。杖轴平行于食指根至小指根的横向，按道具直径微调握持。捏取中心可取 (j[4]+j[8])*0.5f。

wristRoll 可选，表示绕肘指向腕的连续旋转弧度。已知角度时传入未按 ±π 折返的值，以便前臂向肘逐步消解旋转。默认 0 表示臂随掌转，不推测追踪数据中缺失的肘轴旋转。腕后保留约 23 cm，袖口应遮住末端。姿态变换使用掌基、逐节平行传递的方向、指节轴向伸缩和源权重。辅助骨合并到对应指节，腕臂改用几何距离过渡。仅 21 点不能恢复独立指骨滚转或肌肉纠正形变。脚本不解算道具碰撞，特别粗细的柄需按画面校准。

在本目录运行 bash check.sh。pack.cpp 读取上层 mesh.py 产生的固定结构 RenHands.json，输出小端二进制。test.cpp 检查截断输入、绑定姿态、四种姿势、双侧 180 度逐度旋转及法线。render.cpp 用实际蒙皮三角生成无纹理的离线预览，macOS sips 转 PNG。preview.png 按左掌、右掌、右侧面排列，各列依次为空掌、握剑、捏取、持杖。不含游戏摄像机或设备渲染。

手部标记顺序可对照 [Google Hand Landmarker](https://developers.google.com/edge/mediapipe/solutions/vision/hand_landmarker)，姿势由本地关节数据和解析角度生成，无外部动作片段。素材遵循 [Epic MetaHuman 许可](https://www.metahuman.com/license)。
