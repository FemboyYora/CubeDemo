// resources/shaders/fragment/model/night.glsl
// 夜晚场景：极低冷色环境光，直接光（点光/聚光/面光）突出，轻雾。
#version 460 core
out vec4 FragColor;

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords;
in vec4 FragPosLightSpace;
in vec3 EmitColor;

uniform sampler2D texture_diffuse1;
uniform vec3 viewPos;
uniform mat4 model;

#include "lib/lighting.glsl"

void main() {
    vec4 texColor = texture(texture_diffuse1, TexCoords);
    if (texColor.a < 0.1) discard;

    vec3 normal = normalize(Normal);
    vec3 viewDir = normalize(viewPos - FragPos);

    // 夜晚：环境压低并染成冷蓝，直接光完整保留（玩家放置的光源会很明显）
    vec3 color = LGP_ComputeLightingEx(
        texColor.rgb, normal, viewDir, FragPos,
        EmitColor,
        0.22,        // 基础环境光：提高以看清轮廓（之前过低导致背光死黑）
        0.55,        // 曝光：直接光适度
        48.0,        // 高光更锐利（夜里的点光/面光更"亮"）
        0.08,        // 光源 ambient 缩放：保留少量环境照明
        vec3(0.55, 0.65, 0.9) // 冷蓝环境色调
    );

    // 暗部兜底：背光面至少保留纹理本色的冷蓝灰，避免纯黑剪影显得诡异
    vec3 floorColor = texColor.rgb * vec3(0.15, 0.17, 0.24);
    color = max(color, floorColor);

    // 夜雾：远处融入深蓝夜色，让光源周围更聚焦
    float dist = length(viewPos - FragPos);
    float fog = 1.0 - exp(-dist * 0.012);
    vec3 nightFog = vec3(0.02, 0.03, 0.06);
    color = mix(color, nightFog, fog * 0.6);

    FragColor = vec4(clamp(color, 0.0, 1.0), texColor.a);
}
