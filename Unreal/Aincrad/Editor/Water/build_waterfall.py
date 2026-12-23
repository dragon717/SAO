"""生成梦幻国度三段梯级飞瀑水幕材质 /Game/Runtime/Water/M_Waterfall（仅 Mac SM6 使用）。

R7 治本修复说明（根治 R6.5 失败帧 04_river_falls_a.jpg 的刺眼荧光绿“双 M 字母拱门”）：
1. 诊断根因：旧版在 BaseColor 与 Emissive 里各画了一道以单股水幕 UV=(0.50,0.86) 为圆心的
   硬边窄环 abs(rDist-0.36)/0.22，且在 rDist=0.36 处恰命中 specCol.g=1.0 纯绿峰值，
   叠加 Emissive 1.25x 与 RainbowStrength 默认 1.0；中瀑南北两股并排加上贴礁碎沫弧正好拼成双 M！
2. 彻底修复：
   - 彻底移除 BaseColor 中的彩虹混色与 Emissive 中的窄环双 M 公式；
   - 默认 RainbowStrength 压降至 0.10（并在 HLSL 内硬钳制 <= 0.14），改用极其柔和、宽大、低饱和、
     被多层水雾噪声吹散的斜向淡彩光晕（淡玫瑰暖金->珍珠白->柔淡天青，绝无荧光纯绿峰值！）；
   - 把瀑布主视觉完整归还给：通透冰凉的翡翠青蓝水幕 + 清晰多层白浪拉丝 + 顶部翻卷雪冠 +
     底部沸腾升腾水雾，并保留 165cm DepthFade 与强噪声羽化边界杜绝矩形接缝。
"""
from pathlib import Path
import sys

here = Path(__file__).resolve().parent
sys.path.insert(0, str(here.parent / 'People'))
from material_graph import *
import material_graph as mg

folder('/Game/Runtime/Water')


def load_or_import_noise():
    existing = '/Game/Runtime/T_WaterNoise'
    if ed.does_asset_exist(existing):
        tex = ed.load_asset(existing)
        if tex:
            return tex
    return texture(here / 'T_WaterNoise.png', 'T_WaterNoise', 'mask')


noise_tex = load_or_import_noise()

start('M_Waterfall', True)
settings(
    mg.mat,
    blend_mode=u.BlendMode.BLEND_TRANSLUCENT,
    shading_model=u.MaterialShadingModel.MSM_DEFAULT_LIT,
    translucency_lighting_mode=u.TranslucencyLightingMode.TLM_SURFACE,
    two_sided=True,
)

uv0 = node('TextureCoordinate', coordinate_index=0)
time_node = node('Time')
noise_obj = node(
    'TextureObject',
    texture=noise_tex,
    sampler_type=u.MaterialSamplerType.SAMPLERTYPE_MASKS,
)
time_mood = node('ScalarParameter', parameter_name='TimeMood', default_value=2.0)
fall_speed = node('ScalarParameter', parameter_name='FallSpeed', default_value=1.45)
# 默认压低至 0.10（HLSL 内再硬限 <=0.14），避免任何外部调用误传 1.0 复发霓虹伪影
rainbow_strength = node('ScalarParameter', parameter_name='RainbowStrength', default_value=0.10)

# 柔缓流畅的纵向波纹（顶底及左右边界严格锁死，防止脱离崖壁或露出缝隙）
wpo = custom(
    """
float edgeLock = sin(saturate(UV.y) * 3.14159265) * smoothstep(0.05, 0.22, UV.x) * (1.0 - smoothstep(0.78, 0.95, UV.x));
float ripple = sin(UV.y * 10.0 - TimeSec * 5.6 * Speed + UV.x * 6.5) * 4.8
             + cos(UV.y * 16.0 - TimeSec * 7.8 * Speed - UV.x * 9.0) * 2.2;
return float3(0.0, ripple * edgeLock, 0.0);
""",
    dict(UV=uv0, TimeSec=time_node, Speed=fall_speed),
    3,
)
setout(wpo, 'WORLD_POSITION_OFFSET')

# 多层高速下落翡翠白浪拉丝 + 顶部翻卷白沫 + 底部沸腾升腾水花 + 强噪声羽化边界（不含任何假彩虹色）
fall_rgba = custom(
    """
float u = UV.x;
float v = UV.y;
float t = TimeSec * Speed;

// 重力自由落体加速度感：越靠近潭底水流拉丝越修长高速
float vFlow = v * (0.72 + 0.56 * v);

// 4 层高对比纵向丝缕噪波，清晰分离“通透冰凉翡翠水幕”与“洁白飞练拉丝”
float n1 = Texture2DSample(Bank, BankSampler, float2(u * 5.2, vFlow * 1.10 - t * 1.08)).r;
float n2 = Texture2DSample(Bank, BankSampler, float2(u * 10.8 + n1 * 0.09, vFlow * 1.88 - t * 1.66)).g;
float n3 = Texture2DSample(Bank, BankSampler, float2(u * 19.5 - n2 * 0.07, vFlow * 2.85 - t * 2.28)).b;
float mistN = Texture2DSample(Bank, BankSampler, float2(u * 3.1 + t * 0.05, v * 1.65 - t * 0.58)).r;
float billowN = Texture2DSample(Bank, BankSampler, float2(u * 4.4 - t * 0.07, v * 2.2 - t * 0.92)).g;

float streakRaw = saturate(n1 * 0.40 + n2 * 0.36 + n3 * 0.30);
float whiteStreaksTight = smoothstep(0.46, 0.86, streakRaw);
float fineSilk = pow(max(saturate(n2 * 0.58 + n3 * 0.52), 1e-4), 2.0);
float thinGap = smoothstep(0.22, 0.58, streakRaw);

// 顶部翻卷雪白浪唇（跌出悬崖唇口时空气卷入形成翻涌白沫）
float topLip = (1.0 - smoothstep(0.0, 0.21, v)) * (0.56 + 0.52 * (n2 * 0.55 + billowN * 0.45));
// 底部撞击沸腾水花与升腾白雾（UV.y ≈ 0.54..0.96）
float splashZone = smoothstep(0.54, 0.88, v) * (0.56 + 0.58 * (mistN * 0.52 + billowN * 0.48));

// 噪声撕碎左右、顶部与底部矩形硬边，杜绝尺子般的直线接缝
float edgeNoise = (n1 - 0.5) * 0.14;
float topNoise  = (n1 - 0.5) * 0.16 + (n2 - 0.5) * 0.10;
float botNoise  = (billowN - 0.5) * 0.18 + (mistN - 0.5) * 0.12;
float edgeX = smoothstep(0.02, 0.25, u + edgeNoise) * (1.0 - smoothstep(0.75, 0.98, u + edgeNoise));
float edgeTop = smoothstep(0.01, 0.20, v + topNoise);
float edgeBot = 1.0 - smoothstep(0.76, 0.99, v + botNoise);

// 水体主色调：通透冰凉翡翠青蓝，晨曦不过度发黄浑浊，黄昏转幽蓝冷玉
float3 bodyNoon = float3(0.09, 0.44, 0.55);
float3 bodyDawn = float3(0.16, 0.43, 0.50);
float3 bodyTwi  = float3(0.10, 0.25, 0.52);
float3 bodyCol = bodyNoon;
if (Mood < 1.5) bodyCol = lerp(bodyNoon, bodyDawn, smoothstep(0.2, 1.0, Mood));
else if (Mood > 2.2) bodyCol = lerp(bodyNoon, bodyTwi, smoothstep(2.2, 3.0, Mood));

// 洁白冰凉泡沫（保留微冷青调防止高光死白过曝）
float3 foamNoon = float3(0.92, 0.97, 1.00);
float3 foamDawn = float3(0.96, 0.95, 0.94);
float3 foamTwi  = float3(0.58, 0.68, 0.94);
float3 foamCol = foamNoon;
if (Mood < 1.5) foamCol = lerp(foamNoon, foamDawn, smoothstep(0.2, 1.0, Mood));
else if (Mood > 2.2) foamCol = lerp(foamNoon, foamTwi, smoothstep(2.2, 3.0, Mood));

// 把洁白飞练、顶部翻涌浪冠与底部沸腾水花作为绝对主视觉（彻底移除旧版弧形彩虹混入！）
float whiteMix = saturate(whiteStreaksTight * 0.78 + fineSilk * 0.34 + topLip * 0.78 + splashZone * 0.90);
float3 finalCol = lerp(bodyCol, foamCol, whiteMix);

// 丝缕间隙适度透光露出后方湿岩与分水礁（0.28），白练与撞击雾浪饱满通透（0.90）
float alpha = lerp(0.28, 0.90, max(whiteMix, thinGap * 0.45)) * edgeX * edgeTop * edgeBot;
return float4(finalCol, saturate(alpha));
""",
    dict(UV=uv0, TimeSec=time_node, Speed=fall_speed, Bank=noise_obj, Mood=time_mood),
    4,
)

base_rgb = wire(fall_rgba, node('ComponentMask', r=True, g=True, b=True, a=False))
raw_alpha = wire(fall_rgba, node('ComponentMask', r=False, g=False, b=False, a=True))

# 扩大 DepthFade 至 165cm，令水幕与崖壁、苔藓分水礁及碧潭交界柔顺无缝
soft_alpha = mul(raw_alpha, node('DepthFade', fade_distance_default=165.0))

fall_nrm = custom(
    """
float t = TimeSec * Speed;
float2 s1 = Texture2DSample(Bank, BankSampler, float2(UV.x * 6.8, UV.y * 2.0 - t * 1.38)).rg * 2.0 - 1.0;
float2 s2 = Texture2DSample(Bank, BankSampler, float2(UV.x * 13.5, UV.y * 3.6 - t * 2.10)).gb * 2.0 - 1.0;
float2 g = (s1 * 0.50 + s2 * 0.30);
return normalize(float3(g.x, g.y, 1.0));
""",
    dict(UV=uv0, TimeSec=time_node, Speed=fall_speed, Bank=noise_obj),
    3,
)

# 底部沸腾升腾水雾柔透光 + 极柔和、宽大、低饱和的淡彩斜雾光晕（绝对不出现硬边圆弧或霓虹绿环！）
emissive = custom(
    """
float t = TimeSec * Speed;
float u = UV.x;
float v = UV.y;
float mist = Texture2DSample(Bank, BankSampler, float2(u * 3.2 + t * 0.04, v * 1.8 - t * 0.65)).r;
float mist2 = Texture2DSample(Bank, BankSampler, float2(u * 2.0 - t * 0.05, v * 1.4 - t * 0.40)).g;
float impact = smoothstep(0.54, 0.90, v) * (0.48 + 0.52 * mist);
float crestMist = (1.0 - smoothstep(0.0, 0.22, v)) * (0.35 + 0.45 * mist2);

// 克制且通透的冰玉散射底光：让阴暗岩壁下的白浪和沸腾水雾仍保持晶莹剔透，绝不发死黑或过曝白板
float3 gNoon = float3(0.14, 0.26, 0.30);
float3 gDawn = float3(0.22, 0.24, 0.24);
float3 gTwi  = float3(0.11, 0.20, 0.38);
float3 g = gNoon;
if (Mood < 1.5) g = lerp(gNoon, gDawn, smoothstep(0.2, 1.0, Mood));
else if (Mood > 2.2) g = lerp(gNoon, gTwi, smoothstep(2.2, 3.0, Mood));

// 治本替换：不再画基于单股 UV 的圆弧/拱门！改为沿对角方向宽阔晕开的低饱和淡彩薄雾
// 硬钳制 RainbowStr <= 0.14，并用噪声完全打散，形成肉眼“似有若无”的清灵日光水气折射
float diagPos = saturate(u * 0.56 + (1.0 - v) * 0.52 + (mist2 - 0.5) * 0.22);
float3 pastelWarm = float3(0.96, 0.80, 0.72);
float3 pastelMid  = float3(0.94, 0.96, 0.92);
float3 pastelCool = float3(0.74, 0.88, 0.98);
float3 pastelTint = (diagPos < 0.5)
    ? lerp(pastelWarm, pastelMid, smoothstep(0.08, 0.50, diagPos))
    : lerp(pastelMid, pastelCool, smoothstep(0.50, 0.92, diagPos));

float sunVis = (Mood > 2.2) ? lerp(1.0, 0.15, smoothstep(2.2, 3.0, Mood)) : 1.0;
float diagEnvelope = exp2(-pow((diagPos - 0.48) / 0.36, 2.0) * 1.4);
float mistGate = smoothstep(0.52, 0.76, v) * (1.0 - smoothstep(0.92, 0.99, v))
               * smoothstep(0.06, 0.30, u) * (1.0 - smoothstep(0.70, 0.94, u));
float safeRb = clamp(RainbowStr, 0.0, 0.14);
float3 softMistHalo = pastelTint * diagEnvelope * mistGate * (0.55 + 0.45 * mist) * sunVis * safeRb * 0.85;

return BaseRGB * g * (0.18 + 0.92 * impact + 0.36 * crestMist) + softMistHalo;
""",
    dict(UV=uv0, TimeSec=time_node, Speed=fall_speed, Bank=noise_obj, Mood=time_mood, BaseRGB=base_rgb, RainbowStr=rainbow_strength),
    3,
)

setout(base_rgb, 'BASE_COLOR')
setout(emissive, 'EMISSIVE_COLOR')
setout(fall_nrm, 'NORMAL')
setout(0.10, 'ROUGHNESS')
setout(0.54, 'SPECULAR')
setout(soft_alpha, 'OPACITY')

# 同步触发完整着色器编译，确保 UnrealEditor-Cmd -AllowCommandletRendering 即时检验 METAL_SM6 零报错
graph.recompile_material(mg.mat)
done()
u.log('SAO_WATERFALL_COMPILED_OK')
