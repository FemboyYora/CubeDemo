// include/ui/edit/model_table.h
#pragma once
#include "resources/fwd.h"

namespace CubeDemo::UI {

// 模型列表面板类 (CMTP = CubeDemo::UI::ModelTablePanel)
class ModelTablePanel {
public:
    // 核心渲染函数 - 面板入口点
    static void Render(Camera* camera);
    static void Cleanup();
    // 重新加载当前场景中模型的预览图（模型目录下的preview.png）
    static void LoadPreviews();
    // 把指定模型渲染到预览区（复用模型列表的 FBO/预览着色器）。
    // 供预制体编辑页展示几何体预览；调用方需已 BeginChild 并提供合适的内容区大小。
    static void RenderPreviewFor(Model* model);
    // 通过模型指针选中并跳转到详情二级界面（鼠标点选用）
    static void SelectModelByName(const string& name);

    // 标记FBO是否已初始化
    static bool s_FBO_Inited;
    // 可用模型列表
    static std::vector<string> s_AvailableModels;

private:
    // 状态变量
    static string m_SelectedModel;  // 当前选中的模型名称
    static ImVec2 m_PreviewSize;         // 预览区域尺寸
    
    
    static void RenderModelList(const std::vector<string>& models);
    static void RenderModelDetail(Camera* camera);
    static void ModelCard(const string& model_name, float width, float height);
    static void RenderModelPreview();
    static void TransformCtrls(Model* model);
    static void ModelActions(Model* model, Camera* camera);

    // 模型预览图：按模型名称索引，纹理随场景切换而更新
    inline static std::unordered_map<string, TexturePtr> s_PreviewTextures = {};

    // 帧缓冲相关
    static unsigned int m_Framebuffer; // 帧缓冲对象
    static unsigned int m_Texture;     // 颜色附件纹理
    static unsigned int m_RBO;         // 渲染缓冲对象（用于深度和模板测试）
    static Shader* m_PreviewShader;    // 预览用的着色器
    
    // 初始化帧缓冲
    static void InitFramebuffer();
};

} // namespace CubeDemo::UI
using CMTP = CubeDemo::UI::ModelTablePanel;
