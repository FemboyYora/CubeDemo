// src/ui/edit/model_table.cpp
#include "pch.h"
#include "ui/widgets.h"
#include "ui/edit/model_table.h"
#include "ui/edit/preset_table.h"
#include "resources/model.h"
#include "loaders/texture.h"
#include "managers/scene.h"
#include "utils/defines.h"
#include "utils/font_defines.h"
#include "utils/graphic_drawing.inl"
#include "ui/theme.h"

namespace CubeDemo {
    extern std::vector<::CubeDemo::Model*> MODEL_POINTERS;
    extern Managers::SceneMng* SCENE_MNG;
}

namespace CubeDemo::UI {
constexpr float CARD_SPACING_X = 8.0f;   // 卡片所在单元格的左右内边距
constexpr float CARD_SPACING_Y = 16.0f;  // 卡片所在单元格的上下内边距

// 静态成员初始化
std::vector<string> CMTP::s_AvailableModels;
string CMTP::m_SelectedModel = "";
ImVec2 CMTP::m_PreviewSize = ImVec2(0, 0);
unsigned int CMTP::m_Framebuffer = 0;
unsigned int CMTP::m_Texture = 0;
unsigned int CMTP::m_RBO = 0;
Shader* CMTP::m_PreviewShader = nullptr;
bool CMTP::s_FBO_Inited = false;

// 重新加载当前场景中模型的预览图
// 预览图统一使用模型目录下的preview.png（仅支持方形图），按以下顺序查找：
//   1. resources/scenes/<当前场景>/models/<模型文件夹>/preview.png
//   2. resources/prefabs/<模型文件夹>/preview.png（预设库回退）
void CMTP::LoadPreviews() {
    // 释放上一场景的预览纹理
    s_PreviewTextures.clear();

    for (auto* model : MODEL_POINTERS) {
        if (model == nullptr) continue;

        const fs::path modelDir = fs::path(model->m_Path).parent_path();
        const string modelFolder = modelDir.filename().string();
        const string modelName = model->GetName();

        std::vector<fs::path> candidates;
        candidates.push_back(modelDir / "preview.png");

        // 预设库回退：资源尚未随场景发布时，可从resources/prefabs找到预览图
        candidates.push_back(fs::path(PREFAB_PATH) / modelFolder / "preview.png");

        for (const auto& previewPath : candidates) {
            std::error_code ec;
            if (!fs::exists(previewPath, ec) || ec) continue;

            TexturePtr texture = TL::LoadSync(previewPath.string(), "preview");
            if (texture && texture->State.load() == Texture::LoadState::Ready) {
                s_PreviewTextures[modelName] = texture;
                break;
            }
        }
    }
}


void CMTP::Render(Camera* camera) {

    // 创建窗口容器 - 模型列表和详情共享的容器
    ImGui::BeginChild("PresetTableContainer", ImVec2(0, 0), true);
    
    // 状态驱动渲染：根据是否有选中的模型决定显示内容
    if (m_SelectedModel.empty()) {

        // 搜索+过滤功能
        static char searchFilter[128] = "";
        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x * 0.7f);
        ImGui::InputTextWithHint("##Search", (string(ICON_FA_SEARCH " ") + L("edit.search_model")).c_str(), searchFilter, IM_ARRAYSIZE(searchFilter));

        // 大小写不敏感子串过滤（中文按 UTF-8 字节子串匹配）
        const string keyword = Utils::ToLower(string(searchFilter));
        std::vector<string> filtered;
        filtered.reserve(s_AvailableModels.size());
        for (const string& name : s_AvailableModels) {
            if (keyword.empty() || Utils::ToLower(name).find(keyword) != string::npos) {
                filtered.push_back(name);
            }
        }

        // 一级界面：模型列表
        RenderModelList(filtered);

    } else RenderModelDetail(camera); // 二级界面：模型详情

    ImGui::EndChild();
}

// 一级界面：模型列表
void CMTP::RenderModelList(const std::vector<string>& models) {
    if (s_AvailableModels.empty()) {
        ImGui::Text(L("edit.no_models").c_str());
        return;
    }
    if (models.empty()) {
        ImGui::TextDisabled("%s", L("edit.no_model_found").c_str());
        return;
    }

    ImGui::Text(L("edit.available_models").c_str());
    ImGui::Spacing();
    
    // 网格布局 - 使用表格确保正确的从左到右排列
    if (ImGui::BeginChild("ModelGrid", ImVec2(0, 0), false, ImGuiWindowFlags_AlwaysVerticalScrollbar)) {
        // 使用等宽三列表格；卡片宽度取单元格实际可用宽度，
        // 这样横向滚动条与单元格内边距都不会让第三列超出可显示区域。
        ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, US::S(CARD_SPACING_X, CARD_SPACING_Y));
        
        if (ImGui::BeginTable("ModelTable", 3,
                ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_NoSavedSettings)) {
            for (size_t i = 0; i < models.size(); i++) {
                if (i % 3 == 0) ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(static_cast<int>(i % 3));

                const float cardWidth = ImGui::GetContentRegionAvail().x;
                const float cardHeight = cardWidth * 1.2f;
                ModelCard(models[i], cardWidth, cardHeight);
            }
            ImGui::EndTable();
        }
        
        ImGui::PopStyleVar();
    }
    ImGui::EndChild();
}

// 模型卡片组件
void CMTP::ModelCard(const string& model_name, float width, float height) {
    bool isSelected = (m_SelectedModel == model_name);
    ImGui::PushID(model_name.c_str());
    
    // 获取当前绘制位置
    ImVec2 p = ImGui::GetCursorScreenPos();
    ImVec2 card_size(width, height);
    
    // 添加垂直间距
    ImGui::Dummy(US::S(0.0f, CARD_SPACING_Y / 4));
    p = ImGui::GetCursorScreenPos(); // 更新位置
    
    // 不可见按钮（覆盖整个卡片区域）
    if (ImGui::InvisibleButton("##card", card_size)) {
        m_SelectedModel = model_name; // 设置选中模型
    }
    
    // 绘制卡片背景
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    
    // 卡片圆角
    const float rounding = US::S(12.0f);
    
    // 卡片背景颜色（随主题）
    ImU32 bgColor = isSelected
        ? Theme::CardSelectedFill()
        : Theme::CardBg();

    // 使用兼容方法绘制圆角矩形
    Utils::AddRectFilledRounded(draw_list, p, ImVec2(p.x + card_size.x, p.y + card_size.y), bgColor, rounding);

    // 绘制高亮边框（选中状态）
    if (isSelected) {
        Utils::AddRectRounded(draw_list, p, ImVec2(p.x + card_size.x, p.y + card_size.y), Theme::CardSelectedBorder(), rounding, US::S(2.0f));
    }

    // 添加卡片悬停效果
    if (ImGui::IsItemHovered()) {
        Utils::AddRectFilledRounded(draw_list, p, ImVec2(p.x + card_size.x, p.y + card_size.y), Theme::CardHover(), rounding);
    }
    
    // 预览图区域
    float imageSize = std::min(width * 0.8f, height * 0.6f);
    float imageX = p.x + (width - imageSize) * 0.5f;
    float imageY = p.y + US::S(15.0f);
    const float imgPad = US::S(5.0f);
    
    // 绘制预览图背景
    Utils::AddRectFilledRounded(draw_list,
        ImVec2(imageX - imgPad, imageY - imgPad),
        ImVec2(imageX + imageSize + imgPad, imageY + imageSize + imgPad),
        Theme::PreviewBg(),
        US::S(6.0f)
    );
    
    // 绘制预览图：使用模型目录下的preview.png（方形图），缺失时显示占位图标
    ImVec4 tintColor = ImGui::IsItemHovered() ? 
        ImVec4(1.0f, 1.0f, 1.0f, 1.0f) : 
        ImVec4(0.8f, 0.8f, 0.8f, 1.0f);

    unsigned int previewID = 0;
    if (auto it = s_PreviewTextures.find(model_name); it != s_PreviewTextures.end()) {
        const TexturePtr& preview = it->second;
        if (preview && preview->State.load() == Texture::LoadState::Ready) {
            previewID = preview->ID.load();
        }
    }

    if (previewID != 0) {
        draw_list->AddImageRounded(
            (ImTextureID)(intptr_t)previewID,
            ImVec2(imageX, imageY),
            ImVec2(imageX + imageSize, imageY + imageSize),
            ImVec2(0, 0), ImVec2(1, 1),
            ImGui::GetColorU32(tintColor),
            US::S(6.0f)
        );
    } else {
        // 未提供preview.png时显示图片占位图标，避免出现一块纯黑区域
        const char* placeholderIcon = ICON_FA_IMAGE;
        ImVec2 iconSize = ImGui::CalcTextSize(placeholderIcon);
        draw_list->AddText(
            ImVec2(
                imageX + (imageSize - iconSize.x) * 0.5f,
                imageY + (imageSize - iconSize.y) * 0.5f
            ),
            IM_COL32(115, 120, 132, 170),
            placeholderIcon
        );
    }
    
    // 模型名称处理 - 确保不会超出卡片
    std::string displayName = model_name;
    ImVec2 text_size = ImGui::CalcTextSize(displayName.c_str());
    float maxTextWidth = width - US::S(30.0f); // 留出边距
    
    if (text_size.x > maxTextWidth) {
        // 计算可以显示的字符数
        int numChars = displayName.length();
        while (numChars > 3 && ImGui::CalcTextSize((displayName.substr(0, numChars) + "...").c_str()).x > maxTextWidth) {
            numChars--;
        }
        displayName = displayName.substr(0, numChars) + "...";
        text_size = ImGui::CalcTextSize(displayName.c_str());
    }
    
    float text_pos_x = p.x + (width - text_size.x) * 0.5f;
    float text_pos_y = p.y + height - text_size.y - US::S(25.0f);
    const float txPad = US::S(10.0f), tyPad = US::S(5.0f);
    
    // 绘制模型名称背景
    Utils::AddRectFilledRounded(draw_list,
        ImVec2(text_pos_x - txPad, text_pos_y - tyPad),
        ImVec2(text_pos_x + text_size.x + txPad, text_pos_y + text_size.y + tyPad),
        ImColor(0.12f, 0.12f, 0.14f, 0.9f),
        US::S(8.0f)
    );
    
    // 绘制模型名称
    draw_list->AddText(
        ImVec2(text_pos_x, text_pos_y), 
        isSelected ? ImColor(0.9f, 0.9f, 1.0f, 1.0f) : ImColor(1.0f, 1.0f, 1.0f, 1.0f),
        displayName.c_str()
    );
    
    // 更新光标位置并添加底部间距
    ImGui::SetCursorScreenPos(ImVec2(p.x, p.y + height));
    ImGui::Dummy(US::S(0.0f, CARD_SPACING_Y / 4));
    
    ImGui::PopID();
}

// 二级界面：模型详情
void CMTP::RenderModelDetail(Camera* camera) {
    // 获取容器尺寸用于布局
    const ImVec2 containerSize = ImGui::GetContentRegionAvail();
    const float previewHeight = containerSize.y * 0.4f; // 调整为40%
    
    // 顶部返回按钮
    if (WrappedButton((string(ICON_FA_ARROW_LEFT " ") + L("edit.back_to_list")).c_str(), US::S(180.0f, 50.0f))) {
        m_SelectedModel.clear(); // 清除选中状态
    }
    
    // 模型名称标题
    float textWidth = ImGui::CalcTextSize(m_SelectedModel.c_str()).x;
    ImGui::SetCursorPosX((containerSize.x - textWidth) * 0.5f);
    ImGui::Text("%s", m_SelectedModel.c_str());
    
    ImGui::Spacing(); // 减少间距
    ImGui::Separator();
    ImGui::Spacing(); // 减少间距
    
    // 模型预览区域 - 使用固定高度
    ImGui::BeginChild("ModelPreview", ImVec2(containerSize.x, previewHeight), true);
    RenderModelPreview();
    ImGui::EndChild();
    
    ImGui::Spacing(); // 减少间距
    
    // 模型控制区域 
    // 查找对应的模型实例
    Model* targetModel = nullptr;
    for (auto* model : MODEL_POINTERS) {
        if (model->GetName() == m_SelectedModel) {
            targetModel = model;
            break;
        }
    }
    // 渲染变换控件和操作按钮
    if (targetModel) {
        TransformCtrls(targetModel);
        ImGui::Spacing();
        ModelActions(targetModel, camera);
    } else {
        ImGui::Text(L("edit.model_not_loaded").c_str(), m_SelectedModel.c_str());
    }
}

// 模型预览渲染
void CMTP::RenderModelPreview() {
    using namespace glm;

    // 确保FBO已初始化
    if (!s_FBO_Inited) InitFramebuffer();
    
    // 保存当前OpenGL状态
    GLint last_framebuffer;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &last_framebuffer);
    GLint last_viewport[4];
    glGetIntegerv(GL_VIEWPORT, last_viewport);
    GLboolean last_depth_test = glIsEnabled(GL_DEPTH_TEST);
    GLint last_program;
    glGetIntegerv(GL_CURRENT_PROGRAM, &last_program);
    GLint last_texture;
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &last_texture);
    GLboolean last_cull_face = glIsEnabled(GL_CULL_FACE);
    GLboolean last_blend = glIsEnabled(GL_BLEND);
    
    // 获取预览区域尺寸
    const ImVec2 preview_size = ImGui::GetContentRegionAvail();
    m_PreviewSize = preview_size; // 存储尺寸供外部使用
    
    // 调整FBO纹理大小以匹配预览窗口
    if (preview_size.x > 0 && preview_size.y > 0) {
        glBindTexture(GL_TEXTURE_2D, m_Texture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, preview_size.x, preview_size.y, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
        glBindTexture(GL_TEXTURE_2D, 0);
        
        glBindRenderbuffer(GL_RENDERBUFFER, m_RBO);
        glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, preview_size.x, preview_size.y);
        glBindRenderbuffer(GL_RENDERBUFFER, 0);
    }
    
    // 绑定FBO并渲染场景
    glBindFramebuffer(GL_FRAMEBUFFER, m_Framebuffer);
    glViewport(0, 0, preview_size.x, preview_size.y);
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    
    // 设置透视投影矩阵 - 为预览窗口专门设置
    mat4 projection = perspective(
        radians(45.0f), 
        preview_size.x / preview_size.y, 
        0.1f, 100.0f
    );
    
    // 设置视图矩阵（相机位置）- 为预览窗口专门设置
    mat4 view = lookAt(
        vec3(0.0f, 1.0f, 3.0f),  // 相机位置
        vec3(0.0f, 0.0f, 0.0f),  // 目标位置
        vec3(0.0f, 1.0f, 0.0f)   // 相机朝向
    );
    
    // 使用预览着色器
    m_PreviewShader->Use();
    m_PreviewShader->SetMat4("projection", projection);
    m_PreviewShader->SetMat4("view", view);
    
    // 查找选中的模型并渲染
    if (!m_SelectedModel.empty()) {
        Model* model = nullptr;
        for (auto m : MODEL_POINTERS) {
            if (m->GetName() == m_SelectedModel) {
                model = m;
                break;
            }
        }
        if (model) {
            mat4 modelMat = mat4(1.0f);

            // 为了预览，我们可以将模型放在原点，并应用一个固定的缩放
            modelMat = translate(modelMat, vec3(0.0f, -1.0f, 0.0f));
            modelMat = scale(modelMat, model->m_Scale * 0.3f);
            modelMat = rotate(modelMat, model->m_Rotation.x, vec3(1.0f, 0.0f, 0.0f));
            modelMat = rotate(modelMat, model->m_Rotation.y, vec3(0.0f, 1.0f, 0.0f));
            modelMat = rotate(modelMat, model->m_Rotation.z, vec3(0.0f, 0.0f, 1.0f));
            
            m_PreviewShader->SetMat4("model", modelMat);
            
            // 设置纹理位置（预览着色器只需要一个基础纹理）
            m_PreviewShader->SetInt("texture_diffuse1", 0);
            
            // 保存当前模型矩阵状态
            mat4 originalModelMatrix = model->GetModelMatrix();
            
            // 临时设置模型矩阵为预览矩阵
            model->SetModelMatrix(modelMat);
            
            // 绘制模型
            model->DrawCall(nullptr, false);
            
            // 恢复原始模型矩阵
            model->SetModelMatrix(originalModelMatrix);
        }
    }
    
    // 解绑FBO
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    
    // 恢复OpenGL状态
    glBindFramebuffer(GL_FRAMEBUFFER, last_framebuffer);
    glViewport(last_viewport[0], last_viewport[1], last_viewport[2], last_viewport[3]);
    
    if (last_depth_test) {
        glEnable(GL_DEPTH_TEST);
    } else {
        glDisable(GL_DEPTH_TEST);
    }
    
    if (last_cull_face) {
        glEnable(GL_CULL_FACE);
    } else {
        glDisable(GL_CULL_FACE);
    }
    
    if (last_blend) {
        glEnable(GL_BLEND);
    } else {
        glDisable(GL_BLEND);
    }
    
    glUseProgram(last_program);
    glBindTexture(GL_TEXTURE_2D, last_texture);
    
    // 在ImGui中显示纹理
    ImGui::Image(
        ImTextureRef( (ImTextureID)(intptr_t) m_Texture ),
        preview_size,
        ImVec2(0,1), ImVec2(1,0)
    );

    // 添加叠加信息
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImVec2 p_min = ImGui::GetCursorScreenPos();
    ImVec2 p_max = ImVec2(p_min.x + preview_size.x, p_min.y + preview_size.y);
    
    // 提示文本
    const string hintStr = L("edit.model_preview_area"); const char* hint = hintStr.c_str();
    ImVec2 hintSize = ImGui::CalcTextSize(hint);
    ImVec2 hintPos(p_min.x + US::S(10.0f), p_max.y - hintSize.y - US::S(10.0f));
    draw_list->AddText(hintPos, IM_COL32(150, 150, 150, 180), hint);
}

// 初始化帧缓冲
void CMTP::InitFramebuffer() {
    if (s_FBO_Inited) return;
    
    // 创建帧缓冲
    glGenFramebuffers(1, &m_Framebuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, m_Framebuffer);
    
    // 创建纹理附件
    glGenTextures(1, &m_Texture);
    glBindTexture(GL_TEXTURE_2D, m_Texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 800, 600, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_Texture, 0);
    
    // 创建渲染缓冲对象（用于深度和模板附件）
    glGenRenderbuffers(1, &m_RBO);
    glBindRenderbuffer(GL_RENDERBUFFER, m_RBO);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, 800, 600);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, m_RBO);
    
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "Framebuffer is not complete!" << std::endl;
    }
    
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    
    // 创建简化的预览着色器
    m_PreviewShader = new Shader(
        VSH_PATH + string("model/preview.glsl"),
        FSH_PATH + string("model/preview.glsl")
    );
    
    s_FBO_Inited = true;
}

// 模型变换控件组
void CMTP::TransformCtrls(Model* model) {
    const float columnWidth = ImGui::GetContentRegionAvail().x * 0.7f;
    
    ImGui::Spacing();
    ImGui::Separator();  // 视觉分隔线
    ImGui::Spacing();
    
    // 模型基本信息显示
    ImGui::TextDisabled("ID: %s", model->m_ID.c_str());
    ImGui::TextDisabled(L("edit.model_type").c_str(), model->m_Type.c_str());

    // 位置控件
    ImGui::Text(L("edit.position").c_str());
    ImGui::PushID(("Position" + model->m_ID).c_str());
    ImGui::SetNextItemWidth(columnWidth);
    // 三轴拖拽控件
    if (ImGui::DragFloat3(string(
        "##Pos_" + model->m_ID).c_str(),
        &model->m_Position.x,
        0.05f, -50.0f, 50.0f, "%.2f"
    )) { model->UpdateModelMatrix(); }
    
    ImGui::SameLine();  // 同行显示重置按钮
    if (ImGui::Button(ICON_FA_UNDO, US::S(120.0f, 50.0f))) {
        model->m_Position = model->m_PosCopy;
        model->UpdateModelMatrix();
    }
    ImGui::PopID();
    
    // 旋转控件
    ImGui::Text(L("edit.rotation").c_str());
    ImGui::PushID(("Rotation" + model->m_ID).c_str());
    ImGui::SetNextItemWidth(columnWidth);

    if (ImGui::DragFloat3(string(
        "##Rot_" + model->m_ID).c_str(), 
        &model->m_Rotation.x,
        0.01f, 0.0f, 6.28f, "%.2f"
        )) { model->UpdateModelMatrix(); }

    ImGui::SameLine();
    if (ImGui::Button(ICON_FA_UNDO, US::S(120.0f, 50.0f))) {
        model->m_Rotation = model->m_RotCopy;
        model->UpdateModelMatrix();
    }
    ImGui::PopID();
    
    // 缩放控件
    ImGui::Text(L("edit.scale").c_str());
    ImGui::PushID(("Scale" + model->m_ID).c_str());
    ImGui::SetNextItemWidth(columnWidth);
    if (ImGui::DragFloat3(string(
        "##Scl_" + model->m_ID).c_str(), 
        &model->m_Scale.x,
        0.01f, 0.1f, 10.0f, "%.2f"
        )) { model->UpdateModelMatrix(); }

    ImGui::SameLine();
    if (ImGui::Button(ICON_FA_UNDO, US::S(120.0f, 50.0f))) {
        model->m_Scale = model->m_ScaleCopy;
        model->UpdateModelMatrix();
    }
    ImGui::PopID();
}

// 模型操作按钮组
void CMTP::ModelActions(Model* model, Camera* camera) {

    // 原两列布局下，“传送相机至模型”文字宽度超过半个面板宽度，
    // WrappedButton自动换行后第二行会溢出按钮底部（表现为文字偏移）。
    // 这里改为单列全宽按钮，保证所有操作按钮都能单行完整显示。
    const float buttonWidth = ImGui::GetContentRegionAvail().x;
    const float buttonHeight = US::S(50.0f);
    const auto buttonSize = ImVec2(buttonWidth, buttonHeight);

    // 传送模型到相机位置
    ImGui::PushID(("##TPModel_toCam_"+ model->m_ID).c_str());
    if (WrappedButton((string(ICON_FA_ARROW_RIGHT " ") + L("edit.teleport_model")).c_str(), buttonSize)) {
        if(camera != nullptr) model->SetPosition(camera->Position - vec3(0.0f, 4.5f, 0.0f));
    }
    ImGui::PopID();

    // 传送相机到模型位置
    ImGui::PushID(("##TPtoModel_"+ model->m_ID).c_str());
    if (WrappedButton((string(ICON_FA_ARROW_LEFT " ") + L("edit.teleport_camera")).c_str(), buttonSize)) {
        if (camera != nullptr) camera->TeleportTo(model->m_Position, 4.5f);  // 引擎集成点
    }
    ImGui::PopID();

    // 删除按钮
    ImGui::PushID(("##Remove_"+ model->m_ID).c_str());
    if (WrappedButton((string(ICON_FA_TRASH " ") + L("edit.delete_model")).c_str(), buttonSize)) {
        model->Delete();
    }
    ImGui::PopID();

    // 克隆按钮
    ImGui::PushID(("##Clone_"+ model->m_ID).c_str());
    if (WrappedButton((string(ICON_FA_CLONE " ") + L("edit.clone_model")).c_str(), buttonSize)) {
        // 克隆模型逻辑
    }
    ImGui::PopID();
}

void CMTP::Cleanup() {
    if (s_FBO_Inited) {
        glDeleteFramebuffers(1, &m_Framebuffer);
        glDeleteTextures(1, &m_Texture);
        glDeleteRenderbuffers(1, &m_RBO);
        delete m_PreviewShader;
        s_FBO_Inited = false;
    }
}
} // namespace CubeDemo::UI
