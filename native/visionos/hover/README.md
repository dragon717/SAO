# visionOS 系统注视高亮

Godot 4.8 RC1 的标准 visionOS 接口在捏合开始时更新选择射线。应用可用它处理选择。持续的注视悬停则交给 Compositor Services，它在系统内部决定高亮哪个区域。[Apple 的 Metal 沉浸式悬停示例](https://developer.apple.com/documentation/compositorservices/rendering_hover_effects_in_metal_immersive_apps)

此目录给 **Godot 引擎源码**增加一个可选接口 `set_menu_hover_regions`。游戏只提交按钮区域、圆角及稳定 ID。原生渲染器为各眼投影区域、复用真实深度和注视点渲染映射，将可见区域写入 tracking-area attachment，并申请系统自动高亮。该路径没有将注视位置、焦点 ID 或注视历史传回游戏。隐藏面板、关闭注视反馈和退出场景会清空区域。

要在独立源码副本上复现此后端，使用 Godot `4.8.rc1` 源码（提交 `7c97c297793ce4711679491d34693a5719a79ebe`）和带 visionOS SDK 的 Xcode。在本项目根执行：

```sh
python3 native/visionos/hover/prepare_source.py /path/to/godot-4.8-rc1
cd /path/to/godot-4.8-rc1
scons platform=visionos target=template_debug arch=arm64 vulkan=no
```

本地已在单独的源码副本编译修改过的 visionOS XR ObjC++ 单元，并分别编译 Metal 着色器、检查 Swift 层的 attachment 配置。要启用头显端的连续系统高亮，后续批次需采用包含该变更的引擎模板并实机验收。当前已批准的 Xcode 包继续使用原来的模板。

Quest 和 Pico 走独立的 OpenXR 路径。游戏检查运行时能力和有效追踪姿态，从 `/user/eyes_ext` 的眼动动作读取视线；权限或硬件不可用时，保留手柄和裸手选择。注视本身仅设置焦点。[Godot 眼动动作设置](https://docs.godotengine.org/en/stable/tutorials/xr/openxr_settings.html)
