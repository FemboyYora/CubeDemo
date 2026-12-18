// resources/shaders/fragment/model/lib/lighting.glsl
// 公共光照库：所有光源的定义与计算。场景着色器 #include 本文件即可复用。
// 由 Shader::Load 的 #include 预处理器在 CPU 侧展开，故此处不写 #version。
#pragma once

// 每类光源上限与数量（由 Model::UseShaders 设置）
#define LGP_MAX_LIGHTS 16
uniform int dir_count;
uniform int point_count;
uniform int spot_count;
uniform int sky_count;
uniform int area_count;

struct DirLight {
    vec3 direction;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    float sourceRadius;
    float sourceSoftness;
    vec3 skyColor;
    float atmosphereThickness;
};
uniform DirLight dir_lights[LGP_MAX_LIGHTS];

struct PointLight {
    vec3 position;
    vec3 direction;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    float constant;
    float linear;
    float quadratic;
};
uniform PointLight point_lights[LGP_MAX_LIGHTS];

struct SpotLight {
    vec3 position;
    vec3 direction;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    float cutOff;
    float outerCutOff;
    float constant;
    float linear;
    float quadratic;
};
uniform SpotLight spot_lights[LGP_MAX_LIGHTS];

struct SkyLight {
    vec3 color;
    float intensity;
    float horizonBlend;
    float groundReflection;
    float cloudOpacity;
    vec3 cloudColor;
};
uniform SkyLight sky_lights[LGP_MAX_LIGHTS];

// 矩形面光（由两个切向量 + 半宽高定义）
struct AreaLight {
    vec3 position;
    vec3 direction;
    vec3 right;
    vec3 up;
    vec2 halfSize;
    vec3 color;
    float intensity;
};
uniform AreaLight area_lights[LGP_MAX_LIGHTS];

// Blinn-Phong 单项光照
vec3 LGP_BlinnPhong(vec3 lightDir, vec3 ambient, vec3 diffuseColor, vec3 specularColor,
                    vec3 normal, vec3 viewDir, float shininess) {
    float diff = max(dot(normal, lightDir), 0.0);
    vec3 halfway = normalize(lightDir + viewDir);
    float spec = pow(max(dot(normal, halfway), 0.0), shininess);
    return ambient + diffuseColor * diff + specularColor * spec;
}

// 矩形面光：4x4 采样近似面积积分
vec3 LGP_Area(AreaLight light, vec3 normal, vec3 viewDir, vec3 fragPos, float shininess) {
    vec3 total = vec3(0.0);
    const int N = 4;
    for (int i = 0; i < N; ++i) {
        for (int j = 0; j < N; ++j) {
            vec2 uv = (vec2(i, j) + 0.5) / float(N) * 2.0 - 1.0;
            vec3 samplePos = light.position
                           + light.right * uv.x * light.halfSize.x
                           + light.up    * uv.y * light.halfSize.y;
            vec3 toLight = samplePos - fragPos;
            float dist = length(toLight);
            vec3 L = toLight / max(dist, 1e-4);
            float atten = 1.0 / (1.0 + 0.05 * dist * dist);
            total += LGP_BlinnPhong(L, vec3(0.0), light.color, vec3(0.0),
                                    normal, viewDir, shininess) * atten;
        }
    }
    return total / float(N * N) * light.intensity;
}

// 统一光照计算：
//   albedo       = 纹理颜色
//   ambientBase  = 基础环境光
//   exposure     = 整体曝光缩放
//   ambientScale = 各光源 ambient 分量的缩放（夜晚场景调低以压暗环境，直接光保持不变）
//   tint         = 环境光色调（夜晚可给冷蓝，白天给白）
// 场景着色器可在结果上再做色调/雾等后处理。
vec3 LGP_ComputeLightingEx(vec3 albedo, vec3 normal, vec3 viewDir, vec3 fragPos,
                           vec3 emitColor, float ambientBase, float exposure,
                           float shininess, float ambientScale, vec3 tint) {
    vec3 lit = vec3(ambientBase) * tint;

    // 方向光（月光/太阳，可多个）
    for (int i = 0; i < LGP_MAX_LIGHTS; ++i) {
        if (i >= dir_count) break;
        DirLight light = dir_lights[i];
        vec3 L = normalize(-light.direction);
        lit += LGP_BlinnPhong(L, light.ambient * ambientScale,
                              light.diffuse, light.specular,
                              normal, viewDir, shininess);
    }
    // 点光
    for (int i = 0; i < LGP_MAX_LIGHTS; ++i) {
        if (i >= point_count) break;
        PointLight light = point_lights[i];
        vec3 toLight = light.position - fragPos;
        float dist = length(toLight);
        vec3 L = toLight / max(dist, 1e-4);
        float atten = 1.0 / max(light.constant + light.linear * dist
                                + light.quadratic * dist * dist, 1e-4);
        lit += LGP_BlinnPhong(L, light.ambient * ambientScale,
                              light.diffuse, light.specular,
                              normal, viewDir, shininess) * atten;
    }
    // 聚光
    for (int i = 0; i < LGP_MAX_LIGHTS; ++i) {
        if (i >= spot_count) break;
        SpotLight light = spot_lights[i];
        vec3 toLight = light.position - fragPos;
        float dist = length(toLight);
        vec3 L = toLight / max(dist, 1e-4);
        float theta = dot(L, normalize(-light.direction));
        float epsilon = light.cutOff - light.outerCutOff;
        float spotIntensity = clamp((theta - light.outerCutOff) / epsilon, 0.0, 1.0);
        float atten = 1.0 / max(light.constant + light.linear * dist
                                + light.quadratic * dist * dist, 1e-4);
        lit += LGP_BlinnPhong(L, light.ambient * ambientScale,
                              light.diffuse, light.specular,
                              normal, viewDir, shininess) * atten * spotIntensity;
    }
    // 天空光
    for (int i = 0; i < LGP_MAX_LIGHTS; ++i) {
        if (i >= sky_count) break;
        SkyLight light = sky_lights[i];
        float up = clamp(normal.y * 0.5 + 0.5, 0.0, 1.0);
        vec3 sky = mix(light.color * light.groundReflection, light.color, up);
        lit += sky * light.intensity * ambientScale;
    }
    // 面光
    for (int i = 0; i < LGP_MAX_LIGHTS; ++i) {
        if (i >= area_count) break;
        lit += LGP_Area(area_lights[i], normal, viewDir, fragPos, shininess);
    }

    lit = clamp(lit * exposure, 0.0, 1.0);
    return albedo * lit + emitColor;
}

// 通用场景快捷入口：环境光不额外压暗、中性色调
vec3 LGP_ComputeLighting(vec3 albedo, vec3 normal, vec3 viewDir, vec3 fragPos,
                         vec3 emitColor, float ambientBase, float exposure,
                         float shininess) {
    return LGP_ComputeLightingEx(albedo, normal, viewDir, fragPos, emitColor,
                                 ambientBase, exposure, shininess, 1.0, vec3(1.0));
}
