// include/resources/mesh.h
#pragma once
#include "resources/fwd.h"

using UnsignedArray = std::vector<unsigned>;

namespace CubeDemo {
// 向前声明
class Shader;

struct Vertex {
    vec3
        Position, Normal,
        Tangent, emitColor;
    vec2 TexCoords;
};

using TexPtrArray = std::vector<TexturePtr>;
using VertexArray = std::vector<Vertex>;

// 一个额外的LOD层级几何（LOD0直接复用Mesh本身的Vertices/m_Indices/m_VAO）
struct LODGeometry {
    VertexArray Vertices;
    UnsignedArray Indices;
    unsigned VAO = 0, VBO = 0, EBO = 0;
    size_t indexCount = 0;
};

class Mesh {
public:
    VertexArray Vertices;
    TexPtrArray m_textures;

    // 提供一个默认的构造函数
    Mesh();
    // 普通版本的构造函数
    Mesh(const VertexArray& vertices, const UnsignedArray& indices, const TexPtrArray& textures, MaterialPtr material);
        
    // 声明移动构造函数.
    // 注意：noexcept声明该函数​​不抛出异常​​，这是关键设计！若未标记noexcept，标准库（如std::vector扩容）可能回退到低效的拷贝操作.
    Mesh(Mesh&& other) noexcept;

    // 赋值运算符重载为移动操作
    Mesh& operator=(Mesh&& other) noexcept;

    // 禁用拷贝构造函数
    Mesh(const Mesh&) = delete;

    // 禁用拷贝赋值运算符（避免默认浅拷贝，即仅复制对象指针地址）
    Mesh& operator=(const Mesh&) = delete;

    // 构造函数的深拷贝实现(左移运算符重载)
    Mesh& operator<<(const Mesh& other);

    void Draw(Shader* shader) const;
    // 绘制指定LOD层级（0=原始，>0为简化级）。纹理/材质在所有层级间共享。
    void Draw(Shader* shader, int lodLevel) const;
    void UpdateTextures(const TexPtrArray& newTextures);
    // 更新所有顶点的自发光颜色并刷新 VBO（主线程调用）
    void UpdateEmitColor(const vec3& color);
    // 在主线程创建VAO/VBO/EBO并上传顶点数据（异步加载时由主线程回调调用）
    void UploadGL();

    // LOD：CPU阶段（IO线程）按ratios生成简化几何，不触碰GL
    void BuildLODs(const std::vector<float>& ratios);
    bool HasLODs() const { return !m_LODs.empty(); }
    size_t LODCount() const { return m_LODs.size(); } // 不含LOD0
    size_t LODIndexCount(int level) const;            // 0=原始

    ~Mesh();

    // Getters
    const UnsignedArray& GetIndices() const;
    unsigned int GetVAO() const;
    unsigned int GetVBO() const;
    unsigned int GetEBO() const;
    unsigned int GetIndexCount() const;
    void ReleaseGLResources();
    void SetMaterial(MaterialPtr material) { m_Material = material; }
    MaterialPtr GetMaterial() const { return m_Material; }

private:
    unsigned m_VAO, m_VBO, m_EBO;
    size_t m_indexCount;
    mutable std::mutex m_TextureMutex;
    MaterialPtr m_Material; // 网格材质
    UnsignedArray m_Indices;
    std::vector<LODGeometry> m_LODs; // 简化层级：m_LODs[0] 对应LOD1
};
}   // namespace CubeDemo
