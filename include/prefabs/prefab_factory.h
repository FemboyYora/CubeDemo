// include/prefabs/prefab_factory.h
// 运行时预制体工厂：程序化几何体 -> 可用 Model；纯色纹理供颜色参数编辑。
#pragma once
#include "prefabs/geometry.h"
#include "resources/model.h"

namespace CubeDemo::Prefabs {

// 创建一个 1x1 纯色纹理（type 固定 texture_diffuse1），颜色可用 Update 修改
TexturePtr CreateSolidTexture(const vec3& color, float alpha = 1.0f);
void UpdateSolidTexture(const TexturePtr& tex, const vec3& color, float alpha = 1.0f);

// 从程序化几何体创建一个已就绪的 Model，并加入当前场景
// 返回创建的 Model 指针（失败返回 nullptr）
::CubeDemo::Model* SpawnPrimitive(
    PrimitiveKind kind,
    const vec3& position,
    const vec3& rotationDeg,
    const vec3& scale,
    const vec3& color,
    float alpha = 1.0f,
    const vec3& emission = vec3(0.0f),
    TexturePtr* outSolidTex = nullptr,
    ::CubeDemo::Model* shaderSource = nullptr
);

} // namespace CubeDemo::Prefabs
