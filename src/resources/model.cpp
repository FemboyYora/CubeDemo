// src/resources/model.cpp
#include "pch.h"
#include "resources/model.h"
#include "loaders/model.h"

using ML = CubeDemo::Loaders::Model;

namespace CubeDemo {

extern std::vector<::CubeDemo::Model*> MODEL_POINTERS;
extern unsigned int DEBUG_INFO_LV;
extern bool DEBUG_LOD_ENABLED;

// Model构造函数传递路径到Loaders:Model类
Model::Model(const string& path)
    : m_Path(path), Managers::ModelGetter(this) {}

void Model::Init() {
}

// 根据屏幕空间覆盖率选级。覆盖率近似 = 半径 / 距离 / tan(fov/2)，
// 再乘以一个经验系数以匹配阈值；带滞回防止阈值边界来回跳变。
int Model::SelectLOD(Camera* camera) {
    // 未启用/无简化层级/无相机：恒为LOD0
    if (!DEBUG_LOD_ENABLED || !m_LODConfig.enabled || m_Meshes.empty())
        return 0;

    bool hasAnyLOD = false;
    for (const auto& mesh : m_Meshes) { if (mesh.HasLODs()) { hasAnyLOD = true; break; } }
    if (!hasAnyLOD || camera == nullptr) return 0;

    // 世界空间包围球中心与半径（含模型矩阵缩放）
    const vec3 worldCenter = vec3(m_ModelMatrix * vec4(bounds.Center, 1.0f));
    const vec3 scaleAbs = abs(m_Scale);
    const float maxScale = std::max({scaleAbs.x, scaleAbs.y, scaleAbs.z});
    const float worldRadius = bounds.Rad * maxScale;

    const float distance = std::max(glm::length(camera->Position - worldCenter), 0.001f);
    const float tanHalfFov = std::max(std::tan(glm::radians(camera->attribute.zoom) * 0.5f), 0.01f);
    // 屏幕半径占比（1.0约等于半屏高）
    const float coverage = worldRadius / (distance * tanHalfFov);

    const auto& thresholds = m_LODConfig.thresholds;
    const int maxLevel = static_cast<int>(thresholds.size());

    // 基于当前级平滑推进：变粗糙需低于阈值下界，变精细需高于阈值上界。
    // 这样在两个方向都保留 ±15% 滞回带，避免边界处反复跳变。
    int level = m_CurrentLOD;
    const float HYST = 0.15f;
    while (level < maxLevel && coverage < thresholds[level] * (1.0f - HYST))
        ++level;
    while (level > 0 && coverage > thresholds[level - 1] * (1.0f + HYST))
        --level;
    level = std::clamp(level, 0, maxLevel);

    // 确保选中的层级至少有一个网格具备该几何；否则回退到可用最高级
    while (level > 0) {
        bool available = false;
        for (const auto& mesh : m_Meshes) {
            if (static_cast<size_t>(level) <= mesh.LODCount()) { available = true; break; }
        }
        if (available) break;
        --level;
    }
    m_CurrentLOD = level;
    return level;
}

// 绘制函数. 判断是否符合条件，若符合条件则调用NormalDraw来更进一步地绘制网格
void Model::DrawCall(Camera* camera, bool is_mainloop_draw) {
    // 主循环绘制时确保模型着色器处于激活状态；预览渲染传false，
    // 由调用方自行激活预览着色器，这里不能覆盖。
    if (is_mainloop_draw && ModelShader) ModelShader->Use();

    // 模型绘制循环
    if (!IsReady()) {
        std::cout << "[Render] 模型未就绪: " << this << std::endl;
        return;
    }
    // 视椎体裁剪判断
    // if (IsReady() && camera->isSphereVsble(bounds.Center, bounds.Rad)) { ... }
    // 预览面板强制LOD0（保证编辑时看到原始精度）
    const int lod = is_mainloop_draw ? SelectLOD(camera) : 0;
    NormalDraw(is_mainloop_draw, lod);
}
// 普通模式绘制模型
void Model::NormalDraw(bool is_mainloop_draw, int lod) {

    if(is_mainloop_draw) ModelShader->SetMat4("model", m_ModelMatrix);

    if(m_isLoading.load() || m_Meshes.empty() ) return; // 加载中不绘制
    // 绘制该模型中的所有网格（共享纹理/材质，仅几何按LOD切换）
    for (const Mesh& mesh : m_Meshes) mesh.Draw(ModelShader, lod);
}

void Model::UseShaders(
    Camera* camera,
    const std::vector<DL*>& dirLights,
    const std::vector<SL*>& spotLights,
    const std::vector<PL*>& pointLights,
    const std::vector<SkL*>& skyLights,
    const std::vector<AL*>& areaLights)
{
    // 使用着色器
    ModelShader->Use();
    // 摄像机参数传递
    ModelShader->ApplyCamera(camera, WINDOW::GetAspectRatio());
    // 设置视点
    ModelShader->SetViewPos(camera->Position);

    // 传递光源数量与数据（上限 16，与 shader 的 LGP_MAX_LIGHTS 一致）
    ModelShader->SetInt("dir_count",   std::min((int)dirLights.size(),  16));
    ModelShader->SetInt("spot_count",  std::min((int)spotLights.size(), 16));
    ModelShader->SetInt("point_count", std::min((int)pointLights.size(),16));
    ModelShader->SetInt("sky_count",   std::min((int)skyLights.size(),  16));
    ModelShader->SetInt("area_count",  std::min((int)areaLights.size(), 16));
    for (int i = 0; i < (int)dirLights.size()   && i < 16; ++i) if (dirLights[i])   dirLights[i]->SetShader(*ModelShader, i);
    for (int i = 0; i < (int)spotLights.size()  && i < 16; ++i) if (spotLights[i])  spotLights[i]->SetShader(*ModelShader, i);
    for (int i = 0; i < (int)pointLights.size() && i < 16; ++i) if (pointLights[i]) pointLights[i]->SetShader(*ModelShader, i);
    for (int i = 0; i < (int)skyLights.size()   && i < 16; ++i) if (skyLights[i])   skyLights[i]->SetShader(*ModelShader, i);
    for (int i = 0; i < (int)areaLights.size()  && i < 16; ++i) if (areaLights[i])  areaLights[i]->SetShader(*ModelShader, i);

    // 设置模型变换
    ModelShader->SetMat4("model", GetModelMatrix());
}
// 更新模型矩阵
const void Model::UpdateModelMatrix() {
    m_ModelMatrix = mat4(1.0f);
    m_ModelMatrix = translate(m_ModelMatrix, m_Position);
    
    m_ModelMatrix = rotate(m_ModelMatrix, m_Rotation.x, vec3(1.0f, 0.0f, 0.0f));
    m_ModelMatrix = rotate(m_ModelMatrix, m_Rotation.y, vec3(0.0f, 1.0f, 0.0f));
    m_ModelMatrix = rotate(m_ModelMatrix, m_Rotation.z, vec3(0.0f, 0.0f, 1.0f));
    
    m_ModelMatrix = scale(m_ModelMatrix, m_Scale);
}

void Model::Delete() {
    if(m_isLoading.load()) return;

    // 找到当前对象在容器中的迭代器
    auto it = std::find(MODEL_POINTERS.begin(), MODEL_POINTERS.end(), this);

    if (it == MODEL_POINTERS.end()) return; // 如果找不到，则直接返回

    // 交换当前迭代器与末尾元素
    std::iter_swap(it, MODEL_POINTERS.end() - 1);

    // 从容器移除末尾指针
    MODEL_POINTERS.pop_back();

    if(DEBUG_INFO_LV > 0) std::cout << "[DELETER] 删除模型: " << this << " (" << this->GetID() << ")" << std::endl;

    delete this;
}

Model::~Model() {
    // 删除着色器
    if(DEBUG_INFO_LV > 1) std::cout << "  删除" << m_ID << "的着色器: " << ModelShader << std::endl;
    delete ModelShader;
    ModelShader = nullptr;
}
}   // namespace CubeDemo
