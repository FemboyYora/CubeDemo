// src/graphics/rt_scene.cpp
#include "pch.h"
#include "graphics/rt_scene.h"
#include "resources/model.h"
#include "resources/material.h"

#include <chrono>
#include <cmath>
#include <iomanip>

namespace CubeDemo {
extern unsigned int DEBUG_INFO_LV;
}

namespace CubeDemo::RT {
namespace {

// 世界空间两条边叉积长度的平方下限，用于剔除零面积/含NaN的三角形
constexpr float kDegenerateAreaEps2 = 1e-24f;

bool IsFinite(const vec4& v) {
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

void ExpandBounds(RTBounds& bounds, const vec4& p) {
    const vec3 q(p.x, p.y, p.z);
    if (!bounds.valid) {
        bounds.min = bounds.max = q;
        bounds.valid = true;
        return;
    }
    bounds.min = glm::min(bounds.min, q);
    bounds.max = glm::max(bounds.max, q);
}

} // namespace

void StaticScene::Clear() {
    // 场景切换后旧场景对象仍驻留在SceneMng中，swap释放大块显存前的CPU快照内存
    std::vector<RTVec4>().swap(m_triangleVertices);
    std::vector<uint32_t>().swap(m_triangleMaterialIndices);
    std::vector<RTMaterial>().swap(m_materials);
    m_bounds = RTBounds{};
    m_stats = StaticSceneStats{};
}

void StaticScene::Build(const std::vector<::CubeDemo::Model*>& models) {
    Clear();
    const auto buildStart = steady_clock::now();

    // 预估容量，避免逐三角形push_back带来的多次扩容与拷贝
    size_t estimatedTriangles = 0;
    size_t estimatedMeshes = 0;
    for (auto* model : models) {
        if (!model) continue;
        for (const auto& mesh : model->GetMeshes()) {
            if (mesh.Vertices.empty() || mesh.GetIndices().empty()) continue;
            estimatedTriangles += mesh.GetIndices().size() / 3;
            ++estimatedMeshes;
        }
    }
    m_triangleVertices.reserve(estimatedTriangles * 3);
    m_triangleMaterialIndices.reserve(estimatedTriangles);
    m_materials.reserve(estimatedMeshes + 1);

    // 索引0固定为默认材质，网格没有材质时三角形落到这里
    m_materials.push_back(RTMaterial{});

    // 以源Material对象地址去重，保证同一材质实例下的所有网格共享同一个索引
    std::unordered_map<const ::CubeDemo::Material*, uint32_t> materialMap;
    materialMap.reserve(estimatedMeshes);

    for (auto* model : models) {
        if (!model) continue;
        const mat4& modelMatrix = model->GetModelMatrix();
        bool modelHasTriangles = false;

        for (const Mesh& mesh : model->GetMeshes()) {
            const VertexArray& vertices = mesh.Vertices;
            const UnsignedArray& indices = mesh.GetIndices();
            const size_t triangleCount = indices.size() / 3;
            m_stats.sourceTriangles += triangleCount;

            if (vertices.empty() || triangleCount == 0) continue;

            uint32_t materialIndex = 0;
            if (const MaterialPtr& material = mesh.GetMaterial()) {
                const ::CubeDemo::Material* key = material.get();
                auto it = materialMap.find(key);
                if (it == materialMap.end()) {
                    RTMaterial rtMat;
                    rtMat.diffuse = material->diffuse;
                    rtMat.opacity = material->opacity;
                    rtMat.specular = material->specular;
                    rtMat.shininess = material->shininess;
                    rtMat.emission = material->emission;
                    rtMat.padding = 0.0f;

                    materialIndex = static_cast<uint32_t>(m_materials.size());
                    materialMap.emplace(key, materialIndex);
                    m_materials.push_back(rtMat);
                } else {
                    materialIndex = it->second;
                }
            }

            const size_t trianglesBefore = m_triangleMaterialIndices.size();
            for (size_t i = 0; i + 2 < indices.size(); i += 3) {
                const uint32_t i0 = indices[i];
                const uint32_t i1 = indices[i + 1];
                const uint32_t i2 = indices[i + 2];
                if (i0 >= vertices.size() || i1 >= vertices.size() || i2 >= vertices.size()) {
                    ++m_stats.skippedTriangles;
                    continue;
                }

                // 模型矩阵在加载前已由配置写入，这里做与光栅渲染一致的局部→世界变换
                const vec4 p0 = modelMatrix * vec4(vertices[i0].Position, 1.0f);
                const vec4 p1 = modelMatrix * vec4(vertices[i1].Position, 1.0f);
                const vec4 p2 = modelMatrix * vec4(vertices[i2].Position, 1.0f);
                if (!IsFinite(p0) || !IsFinite(p1) || !IsFinite(p2)) {
                    ++m_stats.skippedTriangles;
                    continue;
                }

                // 零面积三角形没有几何法线，后续光追着色会产生NaN，直接剔除
                const vec3 normal = glm::cross(vec3(p1 - p0), vec3(p2 - p0));
                if (!(glm::dot(normal, normal) > kDegenerateAreaEps2)) {
                    ++m_stats.skippedTriangles;
                    continue;
                }

                m_triangleVertices.emplace_back(p0.x, p0.y, p0.z, 0.0f);
                m_triangleVertices.emplace_back(p1.x, p1.y, p1.z, 0.0f);
                m_triangleVertices.emplace_back(p2.x, p2.y, p2.z, 0.0f);
                m_triangleMaterialIndices.push_back(materialIndex);

                ExpandBounds(m_bounds, p0);
                ExpandBounds(m_bounds, p1);
                ExpandBounds(m_bounds, p2);
            }

            if (m_triangleMaterialIndices.size() > trianglesBefore) {
                ++m_stats.meshCount;
                modelHasTriangles = true;
            }
        }

        if (modelHasTriangles) ++m_stats.modelCount;
    }

    m_stats.triangleCount = m_triangleMaterialIndices.size();
    m_stats.materialCount = m_materials.size();
    m_stats.buildMs = std::chrono::duration<double, std::milli>(
        steady_clock::now() - buildStart).count();

    if (DEBUG_INFO_LV > 0) {
        std::cout << "[RT] 静态场景几何: 模型 " << m_stats.modelCount
                  << ", 网格 " << m_stats.meshCount
                  << ", 世界空间三角形 " << m_stats.triangleCount
                  << ", 材质 " << m_stats.materialCount << " (含默认)"
                  << ", 跳过退化/无效 " << m_stats.skippedTriangles
                  << ", 构建 " << std::fixed << std::setprecision(1) << m_stats.buildMs << " ms"
                  << std::endl;
        if (DEBUG_INFO_LV > 1 && m_bounds.valid) {
            std::cout << "[RT] 静态场景包围盒: min=(" << m_bounds.min.x << ", " << m_bounds.min.y
                      << ", " << m_bounds.min.z << ") max=(" << m_bounds.max.x << ", "
                      << m_bounds.max.y << ", " << m_bounds.max.z << ")" << std::endl;
        }
    }
}

} // namespace CubeDemo::RT
