# 手形分类器

使用 Travis Moore 公开的 [Egocentric XR Hand Gestures](https://huggingface.co/datasets/travis-moore/egocentric-xr-hand-gestures/tree/f39772def12b8817e23c495a35c0b20ce985da0f) 数据，按 [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) 署名。保留作品页署名与修订，未纳入相机画面。关节来源为 VITURE 眼镜记录配合 MediaPipe 重建的 21 个三维点，来自同一人的一次室内录制。下载文件为 metadata.csv 和 mediapipe_keypoints.jsonl。处理包括筛选手形、按时间划分、关节向量归一化、坐标扰动、模型训练、逐行 int8 量化。使用这两份数据复验无需访问摄像头。

有 PyTorch 和 NumPy 的 Python 3 环境，从工程根目录运行以下命令。下载仅发生在指定文件不存在时。文件 SHA-256 由脚本校验。评测文件和原始训练数据均留在 LocalProof。生成的权重应先与已入库文件比对，脚本不自动覆盖生产版本。

```sh
python3.13 Training/gesture.py
clang++ -O3 -std=c++17 Tests/Gestures.cpp Source/Aincrad/Play/Hands.cpp -o LocalProof/gestures
LocalProof/gestures LocalProof/gesture/evaluation.bin
cmp LocalProof/gesture/PoseWeights.h Source/Aincrad/Play/PoseWeights.h
```

按同类有效时刻的第 4% 至 68% 训练，后 22% 测试，中间留空。每个时刻的双手在同一侧。单帧标签来自指令窗口，可能包含换姿，不代表接触真值。输出为无指令、开掌、食指、双指、握拳。27 维特征来自四段指骨的三个夹角、每指直线长度与指骨累计长度之比、拇指与各指间距及相邻指尖间距。权重、行比例与偏置共 1,324 字节。训练集 1,751 条，测试集 557 条，量化后 555 条正确，加入 1.7 mm 标准差的位置扰动后为 96.23%。详见 [完整混淆矩阵](assessment.json)。C++ 对同一批样本的最大概率差约 0.00000143。

手形只辅助区分手势。按下、松开、触碰和手持物的权属另由距离、持续时间、运动、占用关系与追踪状态决定。无跨人或 Vision Pro 数据，不能据此推断实机准确率。参考了 [HandVector](https://github.com/XanderXu/HandVector) 对指骨弯曲、张开和捏合的划分及 [Apple Happy Beam](https://developer.apple.com/documentation/visionos/happybeam) 的关节变换。原版代码和录像未打包。
