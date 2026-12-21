# 三维燃烧数据

在本目录运行 `bash run.sh`。C++17 两个独立单线程进程，Python 3 + NumPy + Pillow 负责打包、重读逐字节核验、检查六面边界并出三视图。原始 raw 为与 PNG 相同的逐行 RGBA8 字节。输出按 30 fps 使用，共 64 帧。flame 循环，burst 单次播放到 63 后保持空帧或销毁。flame-views 和 burst-views 的三行分别沿 Y、X、Z 积分，最后一行从底部看。样例使用灰背景和简单指数映射，未加泛光。

## 模型与限制

64³ 规则体素，中心存储速度与热量、烟、燃料。中点回溯半拉格朗日平流，涡量约束、热浮力、燃料释放、冷却与烟衰减，12 次 Jacobi 压力投影。爆燃初段按热量指定非零散度，形成向外冲击。持续火预热 96 步，末 16 帧与预热末尾交叉渐变，火源随周期变化。建模参照 [NIST 火灾研究综述](https://nvlpubs.nist.gov/nistpubs/Legacy/IR/nistir5504.pdf#page=223) 提到的浮力火焰周期振荡和涡脱落。参数按视觉调节，非守恒半拉格朗日法有数值耗散，不用于工程计算。余烬以烟中暗红热区表示，无独立飞散粒子。

## 采样与着色

关闭 sRGB、mip、自动降分辨率和透明像素 RGB 修正。4096²，线性 RGBA8，双线性，Clamp。左上原点，像素 (64*z+x,64*frame+y)，z 从底到顶。R 发光，G 烟，B 相对热量，A 顶光透过率。空体素 (0,0,0,255)。沿盒内相机射线从近向远取样，遇场景深度即截断。local01 为盒内 0..1，f 为整数帧，ds 为每步盒内归一化距离乘 64。可对相邻时间帧的 q 插值。

```hlsl
float3 p = saturate(local01)*63;
float z = floor(p.z);
float2 uv = (p.xy + 0.5 + 64*float2(z,f))/4096;
float4 q = lerp(Texture2DSampleLevel(Tex,TexSampler,uv,0),
    Texture2DSampleLevel(Tex,TexSampler,uv+float2(min(1,63-z)/64,0),0),frac(p.z));
float h = q.b*q.b;
float k = .115*q.g + .055*q.r;
float3 j = .26*q.r*float3(1.1,.035+.5*h,.004+.145*h*h);
j += (.012+.085*q.a)*q.g*.115;
float tr = exp(-k*ds);
C += T*j*(1-tr)/max(k,1e-6);
T *= tr;
```

初始化 C=0、T=1。AlphaComposite 输出 C 和 1-T，普通透明输出 C/max(1-T,1e-4) 和 1-T。软件预览用每格后端透过率近似积分。若使用高曝光场景，先统一调整 j 的发光倍数。持续火根部放在盒底中央，主体约宽 0.46、高 0.65，烟延伸到顶部。爆燃中心起点 (0.5,0.5,0.32)，第 12 帧亮区约占盒宽 80%，第 26 帧暗红余热，第 38 帧以烟为主。
