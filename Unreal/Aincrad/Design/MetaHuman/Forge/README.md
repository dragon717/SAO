# UE 5.9 本机 MetaHuman 细节导出

运行时直接用 Art/People 下的数据。若重做源数据，请先从主工程根目录复制本目录到新的 LocalProof/Forge 目录，再在该副本内依次执行以下命令。

```sh
cp Forge.uproject.in Forge.uproject
bash build.sh
bash run.sh mesh
bash run.sh maps
python3.13 encode.py
python3.13 verify.py
```

比对输出后再更新对应的设计源文件。使用已安装的 Unreal Editor 5.9、MetaHuman Creator Core Data、Geometry Scripting 和系统已有的 Pillow。模板自带所需的编辑器工程内容，不依赖聊天临时目录。Ada 使用引擎自带成人预设。两位玩家的手部由各自的人体模型单独导出，见 [导出脚本](../../../Validation/Atelier/Forms/Fitting/pack_hands.py)。仅本机编辑器预览合成，无需云端高分辨率服务。CPU 模块读取编辑态纹理的 mip 0，保留 .raw 原始 BGRA8，常规资产导出 TGA。

## C++ 消费

AdaHead.json 含 34625 个顶点、64094 个三角。原坐标厘米、+Y 正面、+X 人物左、+Z 上。顶点沿 UV 及法线缝拆开，保持源绕序。

- vertices 每项为 [x,y,z,nx,ny,nz,u,v,[[boneIndex,weight],…]]。头 UV 原值，v 从顶部往下。
- triangles 每项为 [materialId,i0,i1,i2]。materials 按索引给出原始槽名。头 0 皮肤颈肩，1 牙齿，2 唾液，3/4 左右眼，5 眼外壳，6 睫毛，7 泪线，8 软骨。透明辅助层不可按不透明实色绘制。
- bones 每项为 [name,parentIndex,[qx,qy,qz,qw,x,y,z,sx,sy,sz]]，参考姿势组件空间。蒙皮时将参考组件空间逆变换后再施加目标组件变换。雕刻后的眼球中心与参考骨存在偏差，转眼中心用 verify.log 的包围盒中心。未导出 RigLogic 求解器或影视级表情。
- Basecolor 使用 sRGB。Normal 线性切线空间，切线可由三角与 UV 重建。Cavity 为编辑态多通道图，未经材质解码不要直接相乘。Iris 和 Sclera 来自预设材质引用，简单移动材质需自行映射虹膜、瞳孔、巩膜和高光。原材质的肤色调整、妆容、眉毛与毛发不包含在这些基础图里。
- 检查 verify.log、maps.log 的 MIP 行和 encode.log。仅交付离线数据，未在目标设备渲染验收。

来源和使用条件见 [Epic MetaHuman 许可说明](https://www.metahuman.com/license) 与 [Epic 资产材质说明](https://dev.epicgames.com/documentation/en-us/metahuman/materials-and-textures)。本目录是制作源，发布时按适用 UE 许可将所需资源作为游戏组成部分打包。
