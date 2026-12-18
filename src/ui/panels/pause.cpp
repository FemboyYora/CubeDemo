// src/ui/panels/pause.cpp
#include "pch.h"
#include "managers/ui.h"
#include "ui/theme.h"
#include "ui/panels/pause.h"
#include "ui/settings/window.h"
#include "ui/main_menu/panel.h"
#include "ui/widgets.h"
#include "core/settings.h"
#include "utils/font_defines.h"
#include "loaders/font.h"

namespace CubeDemo::UI {

// 单个菜单大按钮：渐变卡片 + 左侧图标 + 文字，悬停高亮，主题感知
static bool DrawMenuButton(const char* id, const char* icon, const char* label, ImVec2 size, ImU32 accent) {
    ImGui::PushID(id);
    ImVec2 pos = ImGui::GetCursorScreenPos();
    ImVec2 max = ImVec2(pos.x + size.x, pos.y + size.y);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    bool hovered = ImGui::IsMouseHoveringRect(pos, max);
    const float r = US::S(12.0f);

    ImU32 bg = hovered
        ? (UIMng::IsLightTheme() ? ImColor(0.80f, 0.84f, 0.92f, 1.0f) : ImColor(0.24f, 0.26f, 0.30f, 1.0f))
        : (UIMng::IsLightTheme() ? ImColor(0.93f, 0.94f, 0.97f, 1.0f) : ImColor(0.17f, 0.17f, 0.19f, 1.0f));
    dl->AddRectFilled(pos, max, bg, r);
    // 左侧强调竖条
    dl->AddRectFilled(pos, ImVec2(pos.x + US::S(5.0f), max.y), accent, r, ImDrawFlags_RoundCornersLeft);

    // 图标 + 文字（用副标题字体放大字号，避免按钮空旷）
    ImGui::PushFont(FL::GetSubtitleFont(), 0.0f);
    ImVec2 iconSz = ImGui::CalcTextSize(icon);
    ImVec2 textSz = ImGui::CalcTextSize(label);
    float totalW = iconSz.x + US::S(14.0f) + textSz.x;
    float x = pos.x + (size.x - totalW) * 0.5f;
    float y = pos.y + (size.y - iconSz.y) * 0.5f;
    dl->AddText(ImVec2(x, y), accent, icon);
    dl->AddText(ImVec2(x + iconSz.x + US::S(14.0f), y), ImColor(Theme::Text()), label);
    ImGui::PopFont();

    ImGui::SetCursorScreenPos(pos);
    bool clicked = ImGui::InvisibleButton("##btn", size);
    if (hovered) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    ImGui::PopID();
    return clicked;
}

void PausePanel::Render(GLFWwindow* window) {
    // 设置界面打开时让位，避免两个 Modal 抢占焦点；关闭后暂停界面自动恢复
    if (SettingsWindow::IsOpen()) return;

    const ImVec2 center = UIMng::GetWindowCenter(window);
    m_MenuSize = US::S(720.0f, 680.0f);

    ImGui::SetNextWindowPos(center, ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(m_MenuSize, ImGuiCond_Always);
    ImGui::PushStyleColor(ImGuiCol_ModalWindowDimBg, ImVec4(0.0f, 0.0f, 0.0f, 0.72f));

    if (ImGui::BeginPopupModal("PauseMenu", nullptr,
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoScrollbar)) {
        const ImVec2 p_min = ImGui::GetWindowPos();
        const ImVec2 p_max = ImVec2(p_min.x + m_MenuSize.x, p_min.y + m_MenuSize.y);
        DrawBackground(p_min, p_max, US::S(18.0f));
        DrawHeader();
        DrawMenuButtons(window);
        DrawFooter();
        ImGui::EndPopup();
    } else {
        ImGui::OpenPopup("PauseMenu");
    }
    ImGui::PopStyleColor();
}

void PausePanel::DrawBackground(ImVec2 p_min, ImVec2 p_max, float rounding) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    if (UIMng::IsLightTheme()) {
        dl->AddRectFilledMultiColor(p_min, p_max,
            ImColor(0.91f, 0.93f, 0.97f, 0.98f), ImColor(0.87f, 0.89f, 0.95f, 0.98f),
            ImColor(0.94f, 0.95f, 0.99f, 0.98f), ImColor(0.89f, 0.91f, 0.96f, 0.98f));
        dl->AddRectFilled(p_min, p_max, ImColor(0.89f, 0.91f, 0.95f, 0.97f), rounding);
    } else {
        dl->AddRectFilledMultiColor(p_min, p_max,
            ImColor(0.12f, 0.12f, 0.14f, 0.97f), ImColor(0.15f, 0.15f, 0.18f, 0.97f),
            ImColor(0.09f, 0.09f, 0.11f, 0.97f), ImColor(0.12f, 0.12f, 0.14f, 0.97f));
        dl->AddRectFilled(p_min, p_max, ImColor(0.14f, 0.14f, 0.16f, 0.97f), rounding);
    }
    // 顶部强调细线
    dl->AddRectFilled(ImVec2(p_min.x, p_min.y), ImVec2(p_max.x, p_min.y + US::S(3.0f)),
        ImColor(Theme::Accent()), rounding, ImDrawFlags_RoundCornersTop);
}

void PausePanel::DrawHeader() {
    // 图标居中
    ImGui::PushFont(FL::GetLargeTitleFont(), 0.0f);
    ImVec2 iconSz = ImGui::CalcTextSize(ICON_FA_GAMEPAD);
    ImGui::SetCursorPos(ImVec2((m_MenuSize.x - iconSz.x) * 0.5f, US::S(62.0f)));
    ImGui::TextColored(Theme::AccentText(), ICON_FA_GAMEPAD);
    ImGui::PopFont();

    // 标题居中（大字体）
    ImGui::PushFont(FL::GetLargeTitleFont(), 0.0f);
    string title = L("pause.title");
    ImGui::SetCursorPos(ImVec2((m_MenuSize.x - ImGui::CalcTextSize(title.c_str()).x) * 0.5f, US::S(112.0f)));
    ImGui::TextColored(Theme::Text(), "%s", title.c_str());
    ImGui::PopFont();

    // 副标题居中
    string subtitle = L("pause.subtitle");
    ImGui::SetCursorPos(ImVec2((m_MenuSize.x - ImGui::CalcTextSize(subtitle.c_str()).x) * 0.5f, US::S(178.0f)));
    ImGui::TextColored(Theme::TextFaint(), "%s", subtitle.c_str());

    ImGui::SetCursorPosY(US::S(232.0f));
    ImGui::Separator();
}

void PausePanel::DrawMenuButtons(GLFWwindow* window) {
    const float btnW = m_MenuSize.x - US::S(160.0f);
    const float btnH = US::S(64.0f);
    const float gap = US::S(12.0f);
    const float startX = US::S(80.0f);
    // 每个按钮显式定位 X/Y，避免 InvisibleButton 推进光标导致后续按钮错位
    auto placeBtn = [&](int index) {
        ImGui::SetCursorPos(ImVec2(startX, US::S(268.0f) + index * (btnH + gap)));
    };

    // 回到场景（主色，最常用的继续游戏）
    placeBtn(0);
    if (DrawMenuButton("resume", ICON_FA_PLAY, L("pause.back_to_scene").c_str(), ImVec2(btnW, btnH), ImColor(Theme::Accent()))) {
        INPUTS::s_isScenePaused = false;
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
        ImGui::CloseCurrentPopup();
    }

    // 设置（蓝色强调）
    placeBtn(1);
    if (DrawMenuButton("settings", ICON_FA_GEAR, L("pause.settings").c_str(), ImVec2(btnW, btnH), ImColor(Theme::Accent()))) {
        SettingsWindow::Open();
    }

    // 返回到主菜单（中性）
    placeBtn(2);
    if (DrawMenuButton("menu", ICON_FA_HOME, L("pause.back_to_menu").c_str(), ImVec2(btnW, btnH), ImColor(Theme::TextMuted()))) {
        INPUTS::s_isScenePaused = false;
        INPUTS::s_isEditMode = false;
        INPUTS::s_isPresetVsble = false;
        MainMenuPanel::s_isMainMenuPhase = true;
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
        ImGui::CloseCurrentPopup();
    }

    // 退出到桌面（危险红）
    placeBtn(3);
    const bool exitClicked = DrawMenuButton("exit", ICON_FA_POWER_OFF, L("pause.exit_desktop").c_str(), ImVec2(btnW, btnH), ImColor(Theme::ButtonDanger()));
    if (exitClicked) {
        glfwSetWindowShouldClose(window, true);
    }
}

void PausePanel::DrawFooter() {
    const char* copyright = L("pause.copyright").c_str();
    const float tw = ImGui::CalcTextSize(copyright).x;
    ImGui::SetCursorPos(ImVec2((m_MenuSize.x - tw) * 0.5f, m_MenuSize.y - US::S(52.0f)));
    ImGui::TextColored(Theme::TextFaint(), "%s", copyright);
}

} // namespace CubeDemo::UI
