// src/ui/panels/pause.cpp
#include "pch.h"
#include "managers/ui.h"
#include "ui/panels/pause.h"
#include "ui/settings/panel.h"
#include "ui/main_menu/panel.h"
#include "ui/widgets.h"
#include "core/settings.h"
#include "utils/font_defines.h"

namespace CubeDemo::UI {
// 当前选中的选项卡
static int s_CurrentTab = 0;


void PausePanel::Render(GLFWwindow* window) {
    const ImVec2 window_center = UIMng::GetWindowCenter(window);
    
    // 调整窗口大小（响应式：以1920x1080为基准等比缩放）
    m_MenuSize = US::S(1680.0f, 1024.0f);
    
    // 居中显示
    ImGui::SetNextWindowPos(window_center, ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(m_MenuSize, ImGuiCond_Always);
    
    // 半透明背景效果
    ImGui::PushStyleColor(ImGuiCol_ModalWindowDimBg, ImVec4(0.0f, 0.0f, 0.0f, 0.7f));
    
    if (ImGui::BeginPopupModal("PauseMenu", nullptr, 
        ImGuiWindowFlags_NoResize | 
        ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_NoSavedSettings |
        ImGuiWindowFlags_NoScrollbar
    )) 
    {
        // 获取窗口位置和大小
        ImVec2 p_min = ImGui::GetWindowPos();
        ImVec2 p_max = ImVec2(p_min.x + m_MenuSize.x, p_min.y + m_MenuSize.y);
        const float corner_rounding = US::S(12.0f);
        
        // 绘制各个组件
        Render(p_min, p_max, corner_rounding);
        TitleArea();
        ContentArea(m_MenuSize);
        
        // 底部区域
        const float button_area_topY = m_MenuSize.y * 0.85f;
        BottomButtons(window, button_area_topY);
        Copyright(button_area_topY);
        
        ImGui::EndPopup();
    } else {
        ImGui::OpenPopup("PauseMenu");
    }
    
    ImGui::PopStyleColor();
}

// 绘制背景
void PausePanel::Render(ImVec2 p_min, ImVec2 p_max, float corner_rounding) {
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    
    // 渐变背景
    draw_list->AddRectFilledMultiColor(
        p_min, p_max,
        ImColor(0.10f, 0.10f, 0.10f, 0.95f),
        ImColor(0.12f, 0.12f, 0.12f, 0.95f),
        ImColor(0.08f, 0.08f, 0.08f, 0.95f),
        ImColor(0.10f, 0.10f, 0.10f, 0.95f)
    );
    
    // 圆角效果
    draw_list->AddRectFilled(p_min, p_max, ImColor(0.15f, 0.15f, 0.15f, 0.95f), corner_rounding);
}

// 绘制标题区域
void PausePanel::TitleArea() {
    ImGui::SetCursorPos(US::S(40.0f, 40.0f));
    ImGui::BeginGroup();
    {
        ImGui::TextColored(ImVec4(0.26f, 0.59f, 0.98f, 1.0f), ICON_FA_GAMEPAD);
        ImGui::SameLine();
        ImGui::TextColored(ImVec4(0.95f, 0.95f, 0.95f, 1.0f), L("pause.title").c_str());
    }
    ImGui::EndGroup();
}

// 绘制内容区域
void PausePanel::ContentArea(const ImVec2& menu_size) {
    ImGui::SetCursorPos(US::S(40.0f, 140.0f));
    PausePanelBridge bridge = { menu_size, s_CurrentTab, ImGui::GetWindowDrawList() };
    // 绘制设置面板——class SettingPanel
    SettingPanel::Render(bridge);
}

// 绘制底部按钮
void PausePanel::BottomButtons(GLFWwindow* window, float button_area_topY) {
    // 退出游戏按钮
    ImGui::SetCursorPos(ImVec2(US::S(40.0f), button_area_topY));
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.45f, 0.05f, 0.05f, 0.9f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.55f, 0.10f, 0.10f, 0.9f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.35f, 0.03f, 0.03f, 1.0f));
    
    if (WrappedButton(L("pause.exit_desktop").c_str(), US::S(180.0f, 60.0f))) {
        glfwSetWindowShouldClose(window, true);
    }
    ImGui::PopStyleColor(3);

    // 返回到主菜单按钮（中性色）
    ImGui::SameLine(0, US::S(20.0f));
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.20f, 0.20f, 0.24f, 0.9f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.28f, 0.28f, 0.34f, 0.95f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.15f, 0.15f, 0.20f, 1.0f));
    if (WrappedButton(L("pause.back_to_menu").c_str(), US::S(180.0f, 60.0f))) {
        INPUTS::s_isGamePaused = false;
        INPUTS::s_isEditMode = false;
        INPUTS::s_isPresetVsble = false;
        MainMenuPanel::s_isMainMenuPhase = true;
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
        ImGui::CloseCurrentPopup();
    }
    ImGui::PopStyleColor(3);
    
    // 右侧按钮组
    ImGui::SetCursorPos(ImVec2(m_MenuSize.x - US::S(680.0f), button_area_topY));
    ImGui::BeginGroup();
    {
        // 应用按钮
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.15f, 0.35f, 0.75f, 0.9f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.20f, 0.45f, 0.85f, 0.9f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.10f, 0.30f, 0.65f, 1.0f));

        if (WrappedButton(L("pause.apply").c_str(), US::S(180.0f, 60.0f))) {
            Settings::ApplyAll(Camera::GetCamera());
        }
        ImGui::PopStyleColor(3);
        
        ImGui::SameLine(0, US::S(20.0f));
        
        // 重置按钮
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.25f, 0.25f, 0.25f, 0.8f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.35f, 0.35f, 0.35f, 0.9f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.20f, 0.20f, 0.20f, 1.0f));
        
        if (WrappedButton(L("pause.reset").c_str(), US::S(180.0f, 60.0f))) {
            Settings::ResetAndApply(Camera::GetCamera());
        }
        ImGui::PopStyleColor(3);
        ImGui::SameLine(0, US::S(20.0f));
        
        // 回到游戏按钮
        if (WrappedButton(L("pause.back_to_game").c_str(), US::S(180.0f, 60.0f))) {
            INPUTS::s_isGamePaused = false;
            glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
            ImGui::CloseCurrentPopup();
        }
    }
    ImGui::EndGroup();
}

// 绘制版权信息
void PausePanel::Copyright(float button_area_topY) {
    const char* copyright_text = L("pause.copyright").c_str();
    const float text_width = ImGui::CalcTextSize(copyright_text).x;
    ImGui::SetCursorPos(ImVec2(
        (m_MenuSize.x - text_width) * 0.5f,
        button_area_topY + US::S(70.0f)
    ));
    ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 0.8f), "%s", copyright_text);
}
} // namespace CubeDemo::UI