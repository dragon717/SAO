# 原城堡网格转换

正常运行使用已转换的 Godot 资源。仅在更新原件时重新转换。原件保存在项目「参考」目录内，不随运行包发布。解码和绑定使用该工程锁定的 Three.js 0.180.0 和 Node 22.13 以上版本。下例在临时目录运行，避免覆盖参考原件，输出到独立文件夹供核对。

```sh
set -eu
source_dir="$PWD/参考/HowlsCastle复刻迁移参考"
stage="$(mktemp -d)"
cp -R "$source_dir/src" "$source_dir/public" "$source_dir/scripts" "$source_dir/package.json" "$stage/"
cp tools/art/howl/unpack.mjs "$stage/"
# Link an existing installation of the reference project's locked dependencies.
ln -s "$THREE_MODULES" "$stage/node_modules"
(cd "$stage" && node --experimental-strip-types unpack.mjs && npm test)
mkdir -p "$stage/baked/art/world/howl"
printf 'config_version=5\n' > "$stage/baked/project.godot"
HOWL_STAGING="$stage" "$GODOT" --headless --path "$stage/baked" --script "$PWD/tools/art/howl/bake.gd"
cp "$stage/anchors.json" "$stage/public/"*.webp "$stage/public/clouds.jpg" "$stage/baked/art/world/howl/"
```

`THREE_MODULES` 指向含有 three 的 node_modules 绝对路径。`GODOT` 指向 Godot 4.8 可执行文件。对照 `art/world/howl` 逐个检查后再更新。纹理按原色导入，启用 mipmaps，避免在远处闪烁。

`unpack.mjs` 对原始 hull.glb 运行 GLTFLoader 与 MeshoptDecoder，调用项目的 bindWings、rig 和 bindLegs，保留完整索引、法线、UV 和蒙皮。将原局部变换写入顶点，交换三角形绕序，保留同一套原始右手坐标。齿轮直接取原程序生成的网格。窗灯锚点、踝高与各关节记录在 anchors.json。运行时在原足掌区域扩展趾节权重，离线网格仍保留原版的四个蒙皮通道。
