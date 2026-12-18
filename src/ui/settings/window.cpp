// src/ui/settings/window.cpp
#include "pch.h"
#include "ui/settings/window.h"
#include "ui/settings/_all.h"
#include "ui/widgets.h"
#include "ui/theme.h"
#include "core/settings.h"
#include "utils/font_defines.h"
#include "loaders/font.h"

namespace CubeDemo::UI {

void SettingsWindow::Open()  { s_OpenRequested = true; INPUTS::s_UiModalOpen = true; }
void SettingsWindow::Close() {
    s_IsShowing = false; s_OpenRequested = false;
    INPUTS::s_IsListeningBind = false; INPUTS::s_UiModalOpen = false;
}
bool SettingsWindow::IsOpen(){ return s_IsShowing || s_OpenRequested; }

void SettingsWindow::Render() {
    GLFWwindow* window = WINDOW::GetWindow();

    // 处理外部打开请求
    if (s_OpenRequested) {
        ImGui::OpenPopup("SettingsWindow");
        s_OpenRequested = false;
    }

    // 居中、固定尺寸（响应式）
    const ImVec2 center = UIMng::GetWindowCenter(window);
    m_WindowSize = US::S(1680.0f, 1024.0f);
    ImGui::SetNextWindowPos(center, ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(m_WindowSize, ImGuiCond_Always);

    ImGui::PushStyleColor(ImGuiCol_ModalWindowDimBg, ImVec4(0.0f, 0.0f, 0.0f, 0.72f));
    const bool opened = ImGui::BeginPopupModal("SettingsWindow", nullptr,
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoScrollbar);
    if (opened) {
        s_IsShowing = true;
        const ImVec2 p_min = ImGui::GetWindowPos();
        const ImVec2 p_max = ImVec2(p_min.x + m_WindowSize.x, p_min.y + m_WindowSize.y);
        DrawBackground(p_min, p_max, US::S(16.0f));
        DrawHeader();

        // 设置内容（左侧选项卡 + 右侧页面）
        SettingsBridge bridge{ m_WindowSize, s_CurrentTab, ImGui::GetWindowDrawList() };
        ImGui::SetCursorPos(US::S(40.0f, 150.0f));
        SettingPanel::Render(bridge);

        DrawBottomBar(window);

        // Esc 关闭（未处于按键监听、且未被“取消监听”消费时）
        if (!INPUTS::s_IsListeningBind && !INPUTS::s_EscConsumedByBind
            && ImGui::IsKeyPressed(ImGuiKey_Escape)) {
            Close();
            ImGui::CloseCurrentPopup();
        }
        INPUTS::s_EscConsumedByBind = false; // 每帧清除消费标记
        ImGui::EndPopup();
    } else {
        // 模态已关闭（如被外部关闭），同步状态，避免屏蔽全局快捷键
        if (s_IsShowing) {
            s_IsShowing = false;
            INPUTS::s_UiModalOpen = false;
            INPUTS::s_IsListeningBind = false;
        }
    }
    ImGui::PopStyleColor();
}

void SettingsWindow::DrawBackground(ImVec2 p_min, ImVec2 p_max, float rounding) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    if (UIMng::IsLightTheme()) {
        dl->AddRectFilledMultiColor(p_min, p_max,
            ImColor(0.90f, 0.92f, 0.96f, 0.98f), ImColor(0.87f, 0.89f, 0.94f, 0.98f),
            ImColor(0.93f, 0.94f, 0.98f, 0.98f), ImColor(0.89f, 0.91f, 0.96f, 0.98f));
        dl->AddRectFilled(p_min, p_max, ImColor(0.88f, 0.90f, 0.94f, 0.97f), rounding);
    } else {
        dl->AddRectFilledMultiColor(p_min, p_max,
            ImColor(0.11f, 0.11f, 0.13f, 0.97f), ImColor(0.14f, 0.14f, 0.16f, 0.97f),
            ImColor(0.09f, 0.09f, 0.11f, 0.97f), ImColor(0.11f, 0.11f, 0.13f, 0.97f));
        dl->AddRectFilled(p_min, p_max, ImColor(0.13f, 0.13f, 0.15f, 0.97f), rounding);
    }
}

void SettingsWindow::DrawHeader() {
    ImGui::SetCursorPos(US::S(40.0f, 38.0f));
    ImGui::BeginGroup();
    {
        if (ImFont* h = FL::GetHeaderFont()) ImGui::PushFont(h, 0.0f);
        ImGui::TextColored(Theme::AccentText(), ICON_FA_GEAR);
        ImGui::SameLine();
        ImGui::TextColored(Theme::Text(), L("menu.settings").c_str());
        if (ImFont* h = FL::GetHeaderFont()) ImGui::PopFont();
    }
    ImGui::EndGroup();
    ImGui::SetCursorPosY(US::S(120.0f));
    ImGui::Separator();
}

void SettingsWindow::DrawBottomBar(GLFWwindow* window) {
    (void)window;
    const float topY = m_WindowSize.y - US::S(96.0f);
    ImGui::SetCursorPos(ImVec2(US::S(40.0f), topY));

    // 应用设置（主色）
    ImGui::PushStyleColor(ImGuiCol_Button, Theme::ButtonPrimary());
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, Theme::ButtonPrimaryHovered());
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, Theme::ButtonPrimaryActive());
    if (WrappedButton((string(ICON_FA_CHECK " ") + L("pause.apply")).c_str(), US::S(200.0f, 56.0f))) {
        Settings::ApplyAll(Camera::GetCamera());
        Settings::Save();
    }
    ImGui::PopStyleColor(3);

    // 恢复默认（中性）
    ImGui::SameLine(0, US::S(16.0f));
    ImGui::PushStyleColor(ImGuiCol_Button, Theme::Button());
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, Theme::ButtonHovered());
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, Theme::ButtonActive());
    if (WrappedButton((string(ICON_FA_UNDO " ") + L("pause.reset")).c_str(), US::S(200.0f, 56.0f))) {
        Settings::ResetAndApply(Camera::GetCamera());
        Settings::Save();
        UIMng::SetTheme(Settings::Data().theme);
    }
    ImGui::PopStyleColor(3);

    // 关闭（右侧）
    ImGui::SameLine(ImGui::GetWindowWidth() - US::S(160.0f) - US::S(40.0f));
    if (WrappedButton(L("settings.close").c_str(), US::S(160.0f, 56.0f))) {
        Close();
        ImGui::CloseCurrentPopup();
    }
}

} // namespace CubeDemo::UI
