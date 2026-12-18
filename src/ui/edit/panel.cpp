// src/ui/edit/panel.cpp
#include "pch.h"
#include "ui/edit/panel.h"
#include "ui/edit/_all.h"
#include "resources/model.h"
#include "managers/model.h"
#include "utils/font_defines.h"
#include "ui/theme.h"
#include "prefabs/preset_registry.h"
#include "ui/edit/picking.h"

// 外部变量声明
namespace CubeDemo {
    extern std::vector<Model*> MODEL_POINTERS;
    extern SceneMng* SCENE_MNG;
    extern ModelMng* MODEL_MNG;
}

namespace CubeDemo::UI {

// 鼠标拾取后要跳转到的标签页：-1=无 0=场景管理 1=模型列表 2=预制体列表
static int s_JumpTab = -1;

// 初始化函数
void EditPanel::Init() {
    // 备份原始ImGui样式
    ImGuiStyle& style = ImGui::GetStyle();
    m_OriginalStyle = style;
    
    // 切换场景会重新调用 Init：清空预制体实例记录（对象由场景统一释放，这里只清记录）
    Prefabs::ClearInstances();

    // 初始化模型列表（切换场景会重新调用，先清空避免旧场景卡片残留与重复）
    CMTP::s_AvailableModels.clear();
    for(const auto& model : MODEL_POINTERS) {
        CMTP::s_AvailableModels.push_back(model->GetName());
    }
    // 模型列表卡片的预览图（模型目录下的preview.png）
    CMTP::LoadPreviews();
}

// 主渲染入口函数
void EditPanel::Render(Camera* camera) {
    // 如果不是编辑模式，则返回
    if (!INPUTS::s_isEditMode) return;

    // 每帧捕获当前（已被 BeginFrame 处理过的主题基准）样式，渲染后恢复，
    // 避免切主题后恢复到过期的旧基准造成闪烁。
    m_OriginalStyle = ImGui::GetStyle();

    // 应用编辑面板主题（跟随全局浅色/深色）
    ApplyModernDarkTheme();
    
    // 创建主窗口
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, US::S(8.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, US::S(1.0f));
    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(ImGui::GetMainViewport()->Size);
    
    // 创建一个名为EditPanel的窗口
    ImGui::Begin("EditPanel", nullptr, 
        ImGuiWindowFlags_NoTitleBar |           // 没有标题栏
        ImGuiWindowFlags_NoCollapse |            // 不可折叠
        ImGuiWindowFlags_NoResize |              // 不可调整大小
        ImGuiWindowFlags_NoMove |                // 不可移动
        ImGuiWindowFlags_NoBringToFrontOnFocus | // 焦点时不会前置
        ImGuiWindowFlags_NoNavFocus |            // 导航焦点
        ImGuiWindowFlags_NoSavedSettings |       // 不保存设置
        ImGuiWindowFlags_NoBackground);          // 无背景
    
    // 计算面板尺寸
    const float width = ImGui::GetContentRegionAvail().x;
    const float height = ImGui::GetContentRegionAvail().y;
    const float panel_width = width * 0.25f; // 比例

    // 鼠标点选：在左侧 3D 视口区点击时拾取模型并跳转到对应详情
    if (ImGui::IsMouseClicked(0)) {
        const ImVec2 mp = ImGui::GetMousePos();
        const float panelLeft = width - panel_width - 20.0f;
        if (mp.x < panelLeft && mp.y > 20.0f && mp.y < height - 20.0f) {
            const auto& vp = ImGui::GetMainViewport()->Size;
            PickResult pick = PickModelAtScreen(mp.x, mp.y, (int)vp.x, (int)vp.y);
            if (pick.hit) {
                if (pick.presetIndex >= 0) {
                    PresetTable::SelectInstance((size_t)pick.presetIndex);
                    s_JumpTab = 2; // 切到预制体列表
                } else if (pick.model) {
                    CMTP::SelectModelByName(pick.model->GetName());
                    s_JumpTab = 1; // 切到模型列表
                }
            }
        }
    }
    
    // 右侧模型管理面板
    ImGui::SetNextWindowPos(ImVec2(width - panel_width - 20, 20));
    ImGui::SetNextWindowSize(ImVec2(panel_width, height - 40));
    
    CtrlPanel(camera);

    ImGui::End();
    ImGui::PopStyleVar(2);
    
    // 恢复原始样式
    ImGui::GetStyle() = m_OriginalStyle;
}

// 应用编辑面板主题（跟随全局浅色/深色）
void EditPanel::ApplyModernDarkTheme() {
    ImGuiStyle& style = ImGui::GetStyle();
    const bool light = Theme::Light();

    // 基础颜色（两套主题）
    style.Colors[ImGuiCol_WindowBg] = Theme::WindowBg();
    style.Colors[ImGuiCol_ChildBg] = Theme::ChildBg();
    style.Colors[ImGuiCol_PopupBg] = Theme::PopupBg();
    style.Colors[ImGuiCol_FrameBg] = Theme::FrameBg();
    style.Colors[ImGuiCol_FrameBgHovered] = Theme::FrameBgHovered();
    style.Colors[ImGuiCol_FrameBgActive] = Theme::FrameBgActive();
    style.Colors[ImGuiCol_TitleBg] = light ? ImVec4(0.86f, 0.88f, 0.92f, 1.00f) : ImVec4(0.08f, 0.08f, 0.09f, 1.00f);
    style.Colors[ImGuiCol_TitleBgActive] = light ? ImVec4(0.86f, 0.88f, 0.92f, 1.00f) : ImVec4(0.10f, 0.10f, 0.11f, 1.00f);
    style.Colors[ImGuiCol_CheckMark] = Theme::Accent();
    style.Colors[ImGuiCol_SliderGrab] = Theme::Accent();
    style.Colors[ImGuiCol_SliderGrabActive] = Theme::AccentHover();
    style.Colors[ImGuiCol_Button] = Theme::Button();
    style.Colors[ImGuiCol_ButtonHovered] = Theme::ButtonHovered();
    style.Colors[ImGuiCol_ButtonActive] = Theme::ButtonActive();
    style.Colors[ImGuiCol_Header] = Theme::Button();
    style.Colors[ImGuiCol_HeaderHovered] = Theme::ButtonHovered();
    style.Colors[ImGuiCol_HeaderActive] = Theme::ButtonActive();
    style.Colors[ImGuiCol_Separator] = Theme::Separator();
    style.Colors[ImGuiCol_SeparatorHovered] = Theme::Accent();
    style.Colors[ImGuiCol_SeparatorActive] = Theme::AccentHover();
    style.Colors[ImGuiCol_Tab] = light ? ImVec4(0.82f, 0.85f, 0.90f, 1.00f) : ImVec4(0.15f, 0.15f, 0.16f, 1.00f);
    style.Colors[ImGuiCol_TabHovered] = Theme::Accent();
    style.Colors[ImGuiCol_TabSelected] = Theme::Accent();
    style.Colors[ImGuiCol_TabDimmed] = light ? ImVec4(0.84f, 0.86f, 0.90f, 1.00f) : ImVec4(0.15f, 0.15f, 0.16f, 1.00f);
    style.Colors[ImGuiCol_TabDimmedSelected] = Theme::Accent();
    style.Colors[ImGuiCol_Text] = Theme::Text();
    style.Colors[ImGuiCol_TextDisabled] = Theme::TextMuted();

    // 圆角设置（响应式）
    style.WindowRounding = US::S(8.0f);
    style.ChildRounding = US::S(8.0f);
    style.FrameRounding = US::S(6.0f);
    style.PopupRounding = US::S(8.0f);
    style.ScrollbarRounding = US::S(6.0f);
    style.GrabRounding = US::S(6.0f);
    style.TabRounding = US::S(8.0f);
}

void EditPanel::CtrlPanel(Camera* camera) {
    // 创建不可折叠的窗口容器
    ImGui::Begin(" ", nullptr, ImGuiWindowFlags_NoCollapse);
    
    // 拾取模型后需要切到对应标签；GetTabFlag 只在匹配的 tab 上返回 SetSelected 一次
    auto tabFlag = [](int target) -> ImGuiTabItemFlags {
        if (s_JumpTab == target) { s_JumpTab = -1; return ImGuiTabItemFlags_SetSelected; }
        return ImGuiTabItemFlags_None;
    };

    // 创建选项卡栏：ImGui的核心布局组件，用于组织多个功能面板
    if (ImGui::BeginTabBar("ModelMngTabs", ImGuiTabBarFlags_None)) {
        // 场景管理
        if (ImGui::BeginTabItem((string(ICON_FA_EDIT " ") + L("edit.tab.scene")).c_str(), nullptr, tabFlag(0))) {
            ScenePanel::Render();
            ImGui::EndTabItem();
        }
        
        // 模型列表选项卡
        if (ImGui::BeginTabItem((string(ICON_FA_EDIT " ") + L("edit.tab.model")).c_str(), nullptr, tabFlag(1))) {
            CMTP::Render(camera);    // 渲染模型编辑子面板
            ImGui::EndTabItem();
        }

        // 选项卡
        if (ImGui::BeginTabItem((string(ICON_FA_EYE " ") + L("edit.tab.preset")).c_str(), nullptr, tabFlag(2))) {
            PresetTable::Render(camera);
            ImGui::EndTabItem();         // 结束当前选项卡
        }

        ImGui::EndTabBar();  // 必须调用以结束选项卡栏
    }
    ImGui::End();  // 结束窗口
}
} // namespace CubeDemo::UI
