# Vision Pro 离屏面板导致的纹理越界

2026 年 12 月 20 日。开发版 29 的 Xcode 会话停在 RenderThread 0。版本号末位和可执行文件 UUID 要同时核对。同一个工作区重新链接会改变 UUID，不能仅凭版本号选 dSYM。

## 症状与定位

- Xcode 显示 `Copy From Texture Validation` 和 `(sourceOrigin.y + sourceSize.height)(2793) must be <= height(1792)`。调用栈从 `FMetalRHICommandContext::RHICopyTexture` 进入 Metal 的校验断言，随后 abort。调试器截停时设备上进程可能仍在，系统未必立即生成普通崩溃报告。
- UE 5.9 的 `TIntRect::Clip` 可以把完全在视口下方的矩形裁成一条仍位于视口之外的横线。`IsEmpty()` 要求两个方向都等于零。旧版把这条线和可见面板求并集，导致源区域末端超出纹理。模拟输入可精确复现 2793 与 1792 的差值，设备上没有记录当时具体是哪一个图元离屏。
- `Source/AincradOptics/Private/LensRegion.h` 先取实际纹理与视口的正面积交集，再用双精度裁每个投影。任一轴空、非有限值、单眼范围外的面板均不加入。最终并集还需同时落在视口和源纹理内。目标拷贝从零开始，与并集等大。保留透明折射、放大和风压，保留 Metal API 校验。

## 回归

1. `zsh Validation/check_vr.zsh` 包含 `Tests/LensBounds.cpp` 的单轴退化、四边、超大投影、双眼分割和 160 万组随机边界。也可以单编这个测试，附加 `-fsanitize=undefined`。
2. Mac UE 独立游戏用 `-SAOProbe -SAOLensProof -SAOLensBoundsTest -NewVisit -metaldebug`。测试保留原三处可见折射，在上下左右各放一个离屏面板。查看 `Saved/QA/Optics-*.png` 以及控制台 `SAO_LENS bounds=2`。测试不读写存档。
3. 打开 `SAO.xcworkspace` 选择 SAO / Development / Apple Vision Pro。完整构建后用 `zsh Apple/VisionPro/verify.zsh "实际路径/Aincrad.app"` 确认签名、dSYM 和逐眼边界校验。保留 [Metal API Validation](https://developer.apple.com/documentation/xcode/validating-your-apps-metal-api-usage)。调试版 31 通过两个构建目录的签名检查。
4. 第 31 版在实机开启 Metal API Validation，入口为简体中文，读取已有存档。第一对有效复制在 3776 × 1792 纹理内，左眼从 (943,751) 到 (1651,1132)，右眼从 (2831,751) 到 (3539,1132)。进入原野后第 900 次更新仍有有效跟踪。首对范围日志只记录第一次有效复制，不能替代持续扫视和舒适度试验。
5. 真机反例包括让玻璃窗从每一边移出视野、让水球离开单眼边缘、持剑转向及快速抬头再低头，视野内另一块玻璃应继续折射。不要关闭校验来掩盖断言。

同轮另见应用转后台再转前台时，系统已使沉浸层失效，OpenXR 请求退出，代码为 0。该流程仍需单独检查入口恢复，避免当成 Metal 越界反复修正。
