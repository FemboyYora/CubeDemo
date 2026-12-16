// include/graphics/rt_scene.h
#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>
#include "kits/glm.h"

namespace CubeDemo {
class Model;
}

namespace CubeDemo::RT {

// 与tinybvh::bvhvec4内存布局一致（16字节对齐、4个float）；在rt_bvh.cpp中有static_assert校验。
// 这样公开头文件无需包含TinyBVH，避免非SIMD编译单元触发其指令集告警。
struct alignas(16) RTVec4 {
    float x = 0.0f, y = 0.0f, z = 0.0f, w = 0.0f;
    RTVec4() = default;
    constexpr RTVec4(float px, float py, float pz, float pw) : x(px), y(py), z(pz), w(pw) {}
};


// 光追材质表条目：16字节对齐，字段按16字节分组，便于后续直接打包进SSBO。
struct alignas(16) RTMaterial {
    vec3 diffuse{0.8f};
    float opacity = 1.0f;
    vec3 specular{0.0f};
    float shininess = 1.0f;
    vec3 emission{0.0f};
    float padding = 0.0f;
};

struct RTBounds {
    vec3 min{0.0f};
    vec3 max{0.0f};
    bool valid = false;
};

struct StaticSceneStats {
    size_t modelCount = 0;      // 贡献了有效三角形的模型数
    size_t meshCount = 0;       // 贡献了有效三角形的网格数
    size_t sourceTriangles = 0; // 输入索引中的三角形总数（含被跳过的）
    size_t triangleCount = 0;   // 最终有效世界空间三角形数
    size_t skippedTriangles = 0;// 越界索引、非有限值或退化三角形
    size_t materialCount = 0;   // 含索引0的默认材质
    double buildMs = 0.0;
};

// 静态场景的世界空间光追几何快照（纯CPU，不持有任何GL资源）。
// 加载完成后一次性烘焙；之后模型再被编辑不会自动同步，需要重建快照。
class StaticScene {
public:
    StaticScene() = default;

    // 从已完成加载的模型重建快照：使用LOD0基础网格，按模型当前模型矩阵变换到世界空间。
    // 不触碰OpenGL，可在工作线程或主线程调用；调用期间模型数据必须保持只读。
    void Build(const std::vector<::CubeDemo::Model*>& models);
    void Clear();

    bool IsEmpty() const { return m_triangleMaterialIndices.empty(); }
    size_t TriangleCount() const { return m_triangleMaterialIndices.size(); }
    size_t MaterialCount() const { return m_materials.size(); }

    // TinyBVH输入布局：每个三角形3个RTVec4，xyz为世界坐标，w恒为0。
    const std::vector<RTVec4>& GetTriangleVertices() const { return m_triangleVertices; }
    // 每个三角形对应的场景级材质索引；0保留给默认材质。
    const std::vector<uint32_t>& GetTriangleMaterialIndices() const { return m_triangleMaterialIndices; }
    const std::vector<RTMaterial>& GetMaterials() const { return m_materials; }
    const RTBounds& GetBounds() const { return m_bounds; }
    const StaticSceneStats& GetStats() const { return m_stats; }

private:
    std::vector<RTVec4> m_triangleVertices;
    std::vector<uint32_t> m_triangleMaterialIndices;
    std::vector<RTMaterial> m_materials;
    RTBounds m_bounds;
    StaticSceneStats m_stats;
};

} // namespace CubeDemo::RT
