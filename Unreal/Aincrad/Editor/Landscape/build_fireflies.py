"""生成梦幻国度空中漂浮灵尘材质 M_Firefly（萤火虫 + 落樱花瓣 + 森林灵尘三合一 GPU 粒子材质）。

R4 零频闪精修原因：
上一轮高频呼吸闪烁（1.45~2.8 rad/s + pow(2.3) 尖峰）与快翻滚在 30fps 视频下容易产生“满屏闪烁噪点”；
本轮将萤火虫呼吸放缓至 0.42~0.70 rad/s 的柔和平滑起伏（最低保持 0.62 亮度）、
落樱翻滚放缓且柔化 sheen，并拓宽近镜头淡入距离（1.8..4.5m），呈现静谧梦幻的电影呼吸感。
"""
from pathlib import Path
import sys

here = Path(__file__).resolve().parent
sys.path.insert(0, str(here.parent / 'People'))
from material_graph import *

folder('/Game/Runtime/Landscape')

start('M_Firefly', True)
settings(
    __import__('material_graph').mat,
    blend_mode=u.BlendMode.BLEND_ADDITIVE,
    shading_model=u.MaterialShadingModel.MSM_UNLIT,
)

vcol = node('VertexColor')
uv0 = node('TextureCoordinate', coordinate_index=0)
uv1 = node('TextureCoordinate', coordinate_index=1)
uv2 = node('TextureCoordinate', coordinate_index=2)
time_node = node('Time')
world_pos = node('WorldPosition')
cam_pos = node('CameraPositionWS')

firefly_glow = node('ScalarParameter', parameter_name='FireflyGlow', default_value=1.0)
petal_glow = node('ScalarParameter', parameter_name='PetalGlow', default_value=1.0)
wind_dir = node(
    'VectorParameter',
    parameter_name='WindDir',
    default_value=u.LinearColor(0.82, 0.57, 0.0, 0.0),
)

# 1. GPU 3D 舒缓螺旋飘浮、落樱轻舞与相机朝向公告牌展开（WPO，单位：cm）
wpo_code = """
float sizeCM = max(UV1.x, 1.0);
float phase = UV1.y;
float kind = UV2.x;
float driftCM = UV2.y;
float2 corner = UV0 - float2(0.5, 0.5);

float2 dir2 = normalize(float2(WindDir.x, WindDir.y) + float2(0.0001, 0.0));
float2 perp2 = float2(-dir2.y, dir2.x);
float3 drift = float3(0.0, 0.0, 0.0);

if (kind < 0.5) {
    // 萤火虫：悠缓 3D 利萨如螺旋盘旋，无急跳
    float t = TimeSec * (0.36 + 0.22 * frac(phase * 1.73));
    drift.x = cos(t + phase) * driftCM + sin(t * 0.43 + phase * 2.1) * driftCM * 0.45;
    drift.y = sin(t * 0.77 + phase * 1.37) * driftCM + cos(t * 0.51 + phase) * driftCM * 0.42;
    drift.z = sin(t * 1.05 + phase * 2.31) * driftCM * 0.40;
} else if (kind < 1.5) {
    // 落樱花瓣：顺风轻盈飘旋循环下落
    float speed = 0.052 + 0.024 * frac(phase * 2.17);
    float cycle = frac(TimeSec * speed + phase * 0.15915494);
    float dropZ = (0.52 - cycle) * max(driftCM * 2.4, 520.0);
    float flutter = sin(TimeSec * 1.55 + phase * 3.1) * 85.0;
    float sway = cos(TimeSec * 1.15 + phase * 1.9) * 58.0;
    float2 windTravel = dir2 * ((cycle - 0.5) * 380.0 + flutter) + perp2 * sway;
    drift = float3(windTravel.x, windTravel.y, dropZ);
} else {
    // 森林灵尘：缓慢温柔浮升
    float speed = 0.036 + 0.018 * frac(phase * 1.31);
    float cycle = frac(TimeSec * speed + phase * 0.15915494);
    float riseZ = (cycle - 0.45) * max(driftCM * 1.9, 360.0);
    float ox = sin(TimeSec * 0.48 + phase * 2.7) * driftCM * 0.62;
    float oy = cos(TimeSec * 0.40 + phase * 1.8) * driftCM * 0.62;
    drift = float3(ox, oy, riseZ);
}

float3 centerWS = WorldPos + drift;
float3 toCam = normalize(CamPos - centerWS);
float3 upRef = abs(toCam.z) > 0.96 ? float3(1.0, 0.0, 0.0) : float3(0.0, 0.0, 1.0);
float3 camRight = normalize(cross(upRef, toCam));
float3 camUp = cross(toCam, camRight);

float2 rotCorner = corner;
if (kind >= 0.5 && kind < 1.5) {
    float ang = TimeSec * (0.95 + 0.45 * frac(phase * 3.7)) + phase * 2.0;
    float ca = cos(ang), sa = sin(ang);
    float tumble = 0.64 + 0.36 * abs(cos(TimeSec * 1.25 + phase * 4.3));
    rotCorner = float2((corner.x * ca - corner.y * sa) * 1.24,
                       (corner.x * sa + corner.y * ca) * 0.80 * tumble);
}

float3 billboard = (camRight * rotCorner.x + camUp * rotCorner.y) * (sizeCM * 2.0);
return drift + billboard;
"""

wpo = custom(
    wpo_code,
    dict(
        WorldPos=world_pos,
        CamPos=cam_pos,
        TimeSec=time_node,
        UV0=uv0,
        UV1=uv1,
        UV2=uv2,
        WindDir=wind_dir,
    ),
    3,
)
setout(wpo, 'WORLD_POSITION_OFFSET')

# 2. 柔光核、樱瓣剪影与零频闪慢呼吸（EMISSIVE_COLOR）
emissive_code = """
float2 p = UV0 * 2.0 - 1.0;
float r2 = dot(p, p);
if (r2 >= 1.0) return float3(0.0, 0.0, 0.0);

float phase = UV1.y;
float kind = UV2.x;
float camDistM = length(WorldPos - CamPos) * 0.01;
// 放宽近镜头淡入距离至 1.8~4.5m，彻底避免大亮斑突然闪过镜头眼前
float distFade = smoothstep(1.8, 4.5, camDistM) * (1.0 - smoothstep(95.0, 165.0, camDistM));

if (kind < 0.5) {
    // 萤火虫：温柔平滑慢呼吸（最低保持 0.62，彻底消除频闪感）
    float core = exp(-r2 * 11.5);
    float halo = 0.34 * exp(-r2 * 3.0) * (1.0 - r2);
    float freq = 0.42 + 0.28 * frac(phase * 2.71);
    float pulse = 0.62 + 0.38 * (0.5 + 0.5 * sin(TimeSec * freq + phase * 3.17));
    float energy = max(FireflyGlow, 0.0) * pulse * distFade;
    float3 warmCore = lerp(VCol, float3(1.0, 0.97, 0.86), core * 0.50);
    return warmCore * (core * 2.2 + halo * 0.95) * energy;
}

if (kind < 1.5) {
    // 落樱花瓣：平稳柔润光泽，缓慢淡入淡出
    float speed = 0.052 + 0.024 * frac(phase * 2.17);
    float cycle = frac(TimeSec * speed + phase * 0.15915494);
    float lifeFade = smoothstep(0.0, 0.16, cycle) * (1.0 - smoothstep(0.80, 1.0, cycle));
    float2 q = float2(p.x * 1.05, p.y * 1.32);
    float pr2 = dot(q, q);
    float notch = smoothstep(-0.25, 0.45, p.y) * exp(-p.x * p.x * 18.0) * 0.24;
    float shape = saturate((1.0 - smoothstep(0.42, 0.96, pr2)) - notch);
    float sheen = 0.86 + 0.14 * sin(TimeSec * 1.15 + phase * 4.1);
    float3 petalTint = lerp(VCol, float3(1.0, 0.92, 0.96), saturate(0.45 - p.y * 0.35));
    return petalTint * shape * sheen * lifeFade * max(PetalGlow, 0.0) * distFade * 1.25;
}

// 森林灵尘：平稳星芒微光，杜绝高频闪烁
float speed = 0.036 + 0.018 * frac(phase * 1.31);
float cycle = frac(TimeSec * speed + phase * 0.15915494);
float lifeFade = smoothstep(0.0, 0.20, cycle) * (1.0 - smoothstep(0.78, 1.0, cycle));
float mote = exp(-r2 * 7.2) * (1.0 - r2);
float twinkle = 0.74 + 0.26 * sin(TimeSec * 0.78 + phase * 5.3);
float dustGain = max(FireflyGlow * 0.56, PetalGlow * 0.72);
return VCol * mote * twinkle * lifeFade * dustGain * distFade * 1.55;
"""

emissive = custom(
    emissive_code,
    dict(
        VCol=vcol,
        UV0=uv0,
        UV1=uv1,
        UV2=uv2,
        TimeSec=time_node,
        WorldPos=world_pos,
        CamPos=cam_pos,
        FireflyGlow=firefly_glow,
        PetalGlow=petal_glow,
    ),
    3,
)
setout(emissive, 'EMISSIVE_COLOR')
setout(1.0, 'OPACITY')

try:
    graph.recompile_material(__import__('material_graph').mat)
except RuntimeError as err:
    u.log_warning('M_Firefly skipped offline recompile: ' + str(err))
done()
