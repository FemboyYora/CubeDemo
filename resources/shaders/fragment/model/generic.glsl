// resources/shaders/fragment/model/generic.glsl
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

    // 通用场景：中性环境光与曝光
    vec3 color = LGP_ComputeLighting(texColor.rgb, normal, viewDir, FragPos,
                                     EmitColor, 0.25, 0.45, 32.0);
    FragColor = vec4(clamp(color, 0.0, 1.0), texColor.a);
}
