#include "pch.h"
#include "resources/texture.h"
#include "resources/place_holder.h"
#include "graphics/lod.h"

namespace CubeDemo {

// 外部变量声明
extern bool DEBUG_SYNC_MODE;

// OpenGL错误检查函数(注意，这是个普通函数，不是成员函数)
void OpenGL_error_check(GLenum err, bool notice) {
    notice = true; string error;

    switch (err) {
        case GL_INVALID_ENUM: error = "GL_INVALID_ENUM"; break;
        case GL_INVALID_VALUE: error = "GL_INVALID_VALUE"; break;
        case GL_INVALID_OPERATION: error = "GL_INVALID_OPERATION"; break;
        case GL_INVALID_FRAMEBUFFER_OPERATION: error = "GL_INVALID_FRAMEBUFFER_OPERATION"; break;
        case GL_OUT_OF_MEMORY: error = "GL_OUT_OF_MEMORY"; break;
        default: error = "未知错误";
    }

    std::cerr << "[OpenGL错误] 在Mesh构造函数中: " << error << " (0x" << std::hex << err << ")" << std::dec << std::endl;
}

// 普通版本的构造函数（只保存CPU数据，不做任何GL调用）
// 原因：异步加载时网格在IO工作线程构造，没有OpenGL上下文，若在此调用gl* 会导致驱动崩溃（nvoglv64 SIGSEGV）。
// GL资源改由主线程调用UploadGL()创建。
Mesh::Mesh(
    const VertexArray& vertices, const UnsignedArray& indices,
    const TexPtrArray& textures, MaterialPtr material
)   : m_textures(textures),
      m_indexCount(indices.size()),
      m_Indices(indices),
      m_Material(material),
      m_VAO(0), m_VBO(0), m_EBO(0)
{
    this->Vertices = vertices;
}

// 上传一份几何数据到GL，写出VAO/VBO/EBO。仅主线程调用。
static void UploadGeometry(
    const VertexArray& vertices, const UnsignedArray& indices,
    unsigned& vao, unsigned& vbo, unsigned& ebo
) {
    if (vao != 0 || vertices.empty() || indices.empty()) return;

    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glGenBuffers(1, &ebo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), &vertices[0], GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned), &indices[0], GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, Normal));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, TexCoords));
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, Tangent));
    glEnableVertexAttribArray(4);
    glVertexAttribPointer(4, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, emitColor));

    glBindVertexArray(0);
}

// 在主线程创建并上传GL资源（含所有LOD层级）
void Mesh::UploadGL() {
    UploadGeometry(Vertices, m_Indices, m_VAO, m_VBO, m_EBO);
    for (auto& lod : m_LODs)
        UploadGeometry(lod.Vertices, lod.Indices, lod.VAO, lod.VBO, lod.EBO);

    GLenum err; static bool notice = false;
    while (notice == false && (err = glGetError()) != GL_NO_ERROR) OpenGL_error_check(err, notice);
}

// CPU阶段生成简化网格（可在IO工作线程调用，无任何GL操作）
void Mesh::BuildLODs(const std::vector<float>& ratios) {
    m_LODs.clear();
    if (Vertices.empty() || m_Indices.empty()) return;

    // 小网格简化收益极小，跳过以节省内存与加载时间
    if (m_Indices.size() < 300) return;

    extern unsigned int DEBUG_INFO_LV;
    m_LODs.reserve(ratios.size());
    for (float r : ratios) {
        VertexArray sv;
        UnsignedArray si;
        LOD_QEMSimplify(Vertices, m_Indices, r, sv, si);
        if (sv.empty() || si.empty()) continue;

        LODGeometry lod;
        lod.Vertices = std::move(sv);
        lod.Indices = std::move(si);
        lod.indexCount = lod.Indices.size();
        m_LODs.push_back(std::move(lod));

        if (DEBUG_INFO_LV > 1)
            std::cout << "[LOD] 生成层级 ratio=" << r
                      << " 顶点 " << Vertices.size() << "->" << m_LODs.back().Vertices.size()
                      << " 索引 " << m_Indices.size() << "->" << lod.indexCount << std::endl;
    }
}

size_t Mesh::LODIndexCount(int level) const {
    if (level <= 0) return m_indexCount;
    const size_t i = static_cast<size_t>(level - 1);
    return i < m_LODs.size() ? m_LODs[i].indexCount : m_indexCount;
}

// 提供一个默认的构造函数
Mesh::Mesh() 
    : m_textures{}, m_Indices{},
      m_indexCount(0), m_VAO(0), m_VBO(0), m_EBO(0) // 设置为空数据
{}

// 纹理更新
void Mesh::UpdateTextures(const TexPtrArray& newTextures) {
    if(!DEBUG_SYNC_MODE) std::lock_guard lock(m_TextureMutex);
    m_textures = newTextures;
}

// 更新所有顶点的自发光颜色并刷新 VBO（主线程调用）
void Mesh::UpdateEmitColor(const vec3& color) {
    if (Vertices.empty()) return;
    for (auto& v : Vertices) v.emitColor = color;
    if (m_VBO != 0) {
        glBindBuffer(GL_ARRAY_BUFFER, m_VBO);
        glBufferSubData(GL_ARRAY_BUFFER, 0, Vertices.size() * sizeof(Vertex), Vertices.data());
        glBindBuffer(GL_ARRAY_BUFFER, 0);
    }
}

// 渲染循环中网格绘制（默认LOD0）
void Mesh::Draw(Shader* shader) const {
    Draw(shader, 0);
}

// 绘制指定LOD层级；纹理/材质共享，仅切换几何VAO/索引数
void Mesh::Draw(Shader* shader, int lodLevel) const {

    // 选中该层级的几何
    unsigned vao = m_VAO;
    unsigned indexCount = static_cast<unsigned>(m_indexCount);
    if (lodLevel > 0 && !m_LODs.empty()) {
        const size_t idx = static_cast<size_t>(lodLevel - 1);
        if (idx < m_LODs.size()) {
            const auto& lod = m_LODs[idx];
            vao = lod.VAO;
            indexCount = static_cast<unsigned>(lod.indexCount);
        }
    }

     // VAO惰性创建：Draw一定在主线程，可安全上传GL资源
    if(vao == 0) {
        const_cast<Mesh*>(this)->UploadGL();
        vao = (lodLevel > 0 && !m_LODs.empty() && static_cast<size_t>(lodLevel - 1) < m_LODs.size())
            ? m_LODs[static_cast<size_t>(lodLevel - 1)].VAO : m_VAO;
        if (vao == 0) {
            std::cerr << "[错误] 无效的VAO!" << std::endl;
            return;
        }
        if (lodLevel > 0 && !m_LODs.empty() && static_cast<size_t>(lodLevel - 1) < m_LODs.size())
            indexCount = static_cast<unsigned>(m_LODs[static_cast<size_t>(lodLevel - 1)].indexCount);
    }
     // 在绑定纹理前启用混合
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); // 标准混合模式

    // 计数器初始化
    unsigned int
        diffuse_count = 1,
        specular_count = 1,
        normal_count = 1,
        ao_count = 1;

     // 遍历所有纹理
    for (size_t i = 0; i < m_textures.size(); ++i) {

        glActiveTexture(GL_TEXTURE0 + i); // 激活对应纹理单元

        const auto& tex = m_textures[i];
        string type = tex->Type;
        string uniform_name;

        if(!m_textures[i] || !m_textures[i]->m_Valid.load()) {
            std::cerr << "[警告] 跳过无效纹理: 索引" << i << std::endl;
            continue;
        }

        /* 动态生成uniform名称
            注意：名称后缀有数字, 因此在glsl代码设置uniform时, 一定要加上数字后缀
            如：texture_diffuse1, texture_specular1.
        */

        if (type == "texture_diffuse") {
            uniform_name = type + std::to_string(diffuse_count++);
        } else if (type == "texture_specular") {
            uniform_name = type + std::to_string(specular_count++);
        } else if (type == "texture_normal") {
            uniform_name = type + std::to_string(normal_count++);
        } else if (type == "texture_ao") {
            uniform_name = type + std::to_string(ao_count++);
        } else {
            uniform_name = type + "_unknown";
        }

        // 设置Shader参数并绑定纹理
        shader->SetInt(uniform_name.c_str(), i);
        tex->Bind(i);
    }

    // 绘制网格
    glBindVertexArray(vao);
    glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
    extern unsigned int DEBUG_INFO_LV;
    LODStats::Record(lodLevel, indexCount / 3);

    // 重置纹理单元
    glActiveTexture(GL_TEXTURE0);

}

// 构造函数的移动实现
Mesh::Mesh(Mesh&& other) noexcept
    : Vertices(std::move(other.Vertices)),
      m_Indices(std::move(other.m_Indices)),
      m_textures(std::move(other.m_textures)),
      m_VAO(other.m_VAO), m_VBO(other.m_VBO), m_EBO(other.m_EBO),
      m_indexCount(other.m_indexCount),
      m_Material(other.m_Material),
      m_LODs(std::move(other.m_LODs))
{
    other.m_VAO = other.m_VBO = other.m_EBO = 0;
    other.m_indexCount = 0;
}

// 将等号重载为移动
Mesh& Mesh::operator=(Mesh&& other) noexcept {
    if(this != &other) {
        ReleaseGLResources();
        
        Vertices = std::move(other.Vertices);
        m_Indices = std::move(other.m_Indices);
        m_textures = std::move(other.m_textures);
        m_VAO = other.m_VAO;
        m_VBO = other.m_VBO;
        m_EBO = other.m_EBO;
        m_indexCount = other.m_indexCount;
        m_Material = other.m_Material;
        m_LODs = std::move(other.m_LODs);

        other.m_VAO = other.m_VBO = other.m_EBO = 0;
        other.m_indexCount = 0;
    }
    return *this;
}

// 构造函数的深拷贝实现(左移运算符重载)
Mesh& Mesh::operator<<(const Mesh& other) {
    // 将other的数据拷贝到this这里
    Vertices = other.Vertices;
    m_Indices = other.m_Indices;
    m_textures = other.m_textures;
    m_indexCount = other.m_indexCount;
    m_Material = other.m_Material;

    // 重新生成OpenGL资源
    glGenVertexArrays(1, &m_VAO);
    glGenBuffers(1, &m_VBO);
    glGenBuffers(1, &m_EBO);

    // 绑定并复制顶点数据
    glBindVertexArray(m_VAO);
    glBindBuffer(GL_ARRAY_BUFFER, m_VBO);
    glBufferData(GL_ARRAY_BUFFER, Vertices.size() * sizeof(Vertex), Vertices.data(), GL_STATIC_DRAW);

    // 绑定并复制索引数据
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, m_Indices.size() * sizeof(unsigned), m_Indices.data(), GL_STATIC_DRAW);

    // 设置顶点属性指针（与构造函数一致）
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
    
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, Normal));
    
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, TexCoords));
    
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, Tangent));

    // emitColor
    glEnableVertexAttribArray(4);
    glVertexAttribPointer(4, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, emitColor));

    glBindVertexArray(0);

    // 检查OpenGL错误
    GLenum err;
    while ((err = glGetError()) != GL_NO_ERROR) {
        std::cerr << "[OpenGL Error] 在拷贝构造函数中: 0x" << std::hex << err << std::dec << std::endl;
    }
    return *this;
}

void Mesh::ReleaseGLResources() {
     if (m_VAO) {
        glDeleteVertexArrays(1, &m_VAO);
        m_VAO = 0;
    }
    if (m_VBO) {
        glDeleteBuffers(1, &m_VBO);
        m_VBO = 0;
    }
    if (m_EBO) {
        glDeleteBuffers(1, &m_EBO);
        m_EBO = 0;
    }
    for (auto& lod : m_LODs) {
        if (lod.VAO) glDeleteVertexArrays(1, &lod.VAO);
        if (lod.VBO) glDeleteBuffers(1, &lod.VBO);
        if (lod.EBO) glDeleteBuffers(1, &lod.EBO);
        lod.VAO = lod.VBO = lod.EBO = 0;
    }
}

Mesh::~Mesh() {
    ReleaseGLResources();
}

// 乱七八糟的Getters
const UnsignedArray& Mesh::GetIndices() const { return m_Indices; }
unsigned int Mesh::GetVAO() const { return m_VAO; }
unsigned int Mesh::GetVBO() const { return m_VBO; }
unsigned int Mesh::GetEBO() const { return m_EBO; }
unsigned int Mesh::GetIndexCount() const { return m_indexCount; }
}
