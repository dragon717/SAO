# 原野剑士移动模型

使用旧项目 scripts/gameplay/humanoid.gd 的 Model 绑定所指向的 art/characters/field_swordsman.glb。用户指定在该项目临时复用。制作/角色/原野剑士·曲面.glb 仅核对结构。未使用外部模型。源 GLB 的 asset 字段只列出 glTF 2.0 和 Khronos glTF Blender I/O v5.2.40，未列出作者或分发许可。保留旧项目原属及原许可，本转换不另授予分发权。

- 源文件 SHA-256 为 39fe766474994df7f4d091ea31a6bde4526ea9dcd947dbc6dd2b789e511ad0cc。
- 移动文件 SHA-256 为 1a3240ebf0215c09aef6099fc0f77f07892ca12d1839ce95f6deac831fdc9867。
- 当前格式为 FS02。在本目录运行 `python3.13 ../../Editor/Avatar/convert.py` 可从保留的旧角色和本工程表情采样重新转换。运行前备份输出。转换需要 NumPy、SciPy 和 Pillow。工具读取 glTF 原始顶点、逆绑定矩阵和四通道蒙皮权重，在原网格内收缩边，保留端点权重。运行时采用小端二进制数据。
- 将 Play/Avatar.h 与 Draw.h 放在同一目录，把 FieldSwordsman.bin 作为资源打包。应用初始化时在生成色表之前调用 `ain::play::avatar::load(bytes, size)`，返回 true 后即可释放输入字节。禁止与绘制并发重载。加载失败时 draw 不生成角色。色表至少 192 项，128 至 191 由 `ain::play::avatar::material(id)` 提供。对角色网格使用双面材质。
- 保留原 7 个网格、53 根骨骼和 19 个基础材质参数中的线性底色和金属度。原 iris PNG 按眼球三角面 UV 中心采样并量化为最多 45 种线性色，适配既有按面着色接口。没有复用 Godot 的实时角膜、脸部阴影和布料着色器。衣摆使用骨骼权重加动作位移。现有剑技与翻滚驱动旧骨架，没有直接播放 GLB 自带动作。
- 从工程根目录运行 `zsh Validation/check_avatar.zsh`，包括 52 通道、眨眼、笑容以及动作核验。软件渲染图在 LocalProof/Avatar/performance.png，只作绑骨验证。
- 新高精度角色使用 People/Resident.h 和 Art/People 下的独立运行数据。FS02 是原剑士及其表情和骨架的兼容路径。两套数据同包交付。预告中展示的是新高精度角色。原剑士保留自身脸型，使用经过映射的 MetaHuman 表情采样，没有把两张脸直接替换。
