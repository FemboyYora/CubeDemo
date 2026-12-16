// include/graphics/lod.h
#pragma once
#include "resources/mesh.h"

namespace CubeDemo {

// LOD配置：每个模型可单独覆盖（见models.json的lod字段）
struct LODConfig {
    bool enabled = true;
    // 相对原始顶点数的保留比例，LOD0恒为1.0（原始网格）
    std::vector<float> ratios = {0.40f, 0.15f};
    // 屏幕空间覆盖率阈值：覆盖率低于thresholds[i] 时使用LOD(i+1)
    std::vector<float> thresholds = {0.22f, 0.07f};
};

// QEM（Quadric Error Metrics）边折叠简化（纯CPU，可在IO工作线程安全调用）
// 以二次误差度量迭代折叠代价最低的边，较顶点聚类能更好地保留模型轮廓与表面细节。
// 返回简化后的顶点与索引；若ratio无效或无法简化则返回空数组。
void LOD_QEMSimplify(
    const VertexArray& srcVertices,
    const UnsignedArray& srcIndices,
    float ratio,
    VertexArray& outVertices,
    UnsignedArray& outIndices
);

// 兼容旧接口（内部转发到QEM实现）
void LOD_ClusterSimplify(
    const VertexArray& srcVertices,
    const UnsignedArray& srcIndices,
    float ratio,
    VertexArray& outVertices,
    UnsignedArray& outIndices
);

// 调试统计（按层级累计三角形数，主循环每帧调用一次Report）
class LODStats {
public:
    static void Reset();
    static void Record(int level, size_t triangles);
    static void Report(unsigned int infoLevel);
};

} // namespace CubeDemo
