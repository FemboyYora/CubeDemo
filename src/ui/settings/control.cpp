// src/ui/settings/control.cpp
#include "pch.h"
#include "ui/settings/control.h"
#include "ui/theme.h"
#include "core/settings.h"

namespace CubeDemo::UI {

// 绘制一个分组标题（居中文字 + 两侧横线）
static void DrawGroupHeader(const char* label) {
    ImGui::Spacing();
    ImVec2 p = ImGui::GetCursorScreenPos();
    float w = ImGui::GetContentRegionAvail().x;
    ImVec2 textSz = ImGui::CalcTextSize(label);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    float y = p.y + textSz.y * 0.5f;
    ImU32 line = UIMng::IsLightTheme() ? ImColor(0.60f, 0.63f, 0.70f, 90.0f/255.0f) : ImColor(0.45f, 0.45f, 0.50f, 90.0f/255.0f);
    float gap = US::S(10.0f);
    dl->AddLine(ImVec2(p.x, y), ImVec2(p.x + (w - textSz.x) * 0.5f - gap, y), line, 1.0f);
    dl->AddLine(ImVec2(p.x + (w + textSz.x) * 0.5f + gap, y), ImVec2(p.x + w, y), line, 1.0f);
    ImGui::SetCursorPosX((w - textSz.x) * 0.5f);
    ImGui::TextColored(Theme::TextMuted(), "%s", label);
    ImGui::Spacing();
}

// 绘制一行按键绑定：操作名 + [按键按钮] + [重置]
static void DrawBindingRow(const char* actionName, BindAction action, float keyBtnW, float labelColW) {
    auto& cfg = Settings::Data();
    int idx = static_cast<int>(action);

    // 操作名列（左对齐，固定列宽，按钮列从这里开始）
    const float rowStartX = ImGui::GetCursorPosX();
    ImGui::Text("%s", actionName);

    // 按键按钮紧跟操作名列，不再推到最右
    const float resetW = US::S(88.0f);
    const float spacing = ImGui::GetStyle().ItemSpacing.x;
    ImGui::SameLine();
    ImGui::SetCursorPosX(rowStartX + labelColW);

    bool listening = INPUTS::s_IsListeningBind && INPUTS::s_ListenTarget == action;

    // 按键按钮：监听时金色 [>W<]，平时 [W]
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, US::S(6.0f, 5.0f));
    if (listening) {
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.85f, 0.65f, 0.10f, 0.95f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.90f, 0.72f, 0.18f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.80f, 0.58f, 0.06f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    } else {
        ImGui::PushStyleColor(ImGuiCol_Button, Theme::Button());
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, Theme::ButtonHovered());
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, Theme::ButtonActive());
        ImGui::PushStyleColor(ImGuiCol_Text, Theme::Text());
    }

    string keyLabel = (listening
        ? ("[>" + Settings::KeyName(cfg.keys[idx]) + "<]")
        : ("[" + Settings::KeyName(cfg.keys[idx]) + "]"))
        + ("##key_" + std::to_string(idx));
    if (ImGui::Button(keyLabel.c_str(), ImVec2(keyBtnW, 0))) {
        INPUTS::s_ListenTarget = action;
        INPUTS::s_IsListeningBind = true;
    }
    ImGui::PopStyleColor(4);
    ImGui::PopStyleVar();

    // 单项重置按钮
    ImGui::SameLine(0, spacing);
    if (ImGui::Button((string(L("settings.control.reset")) + "##reset_" + std::to_string(idx)).c_str(), ImVec2(resetW, 0))) {
        cfg.keys[idx] = Settings::DefaultKey(action);
        INPUTS::RebuildKeyMappings();
    }
}

void CtrlSettings::Render() {
    auto& cfg = Settings::Data();

    ImGui::TextColored(Theme::AccentText(), L("settings.control.bindings").c_str());
    ImGui::Separator();
    ImGui::Spacing();

    const float keyBtnW = US::S(116.0f);
    const float labelColW = US::S(200.0f); // 操作名列宽，容纳英文长名称，按钮紧随其后

    // ===== 移动 =====
    DrawGroupHeader(L("settings.control.group_move").c_str());
    DrawBindingRow(Settings::ActionName(BindAction::MoveForward),  BindAction::MoveForward,  keyBtnW, labelColW);
    DrawBindingRow(Settings::ActionName(BindAction::MoveBackward), BindAction::MoveBackward, keyBtnW, labelColW);
    DrawBindingRow(Settings::ActionName(BindAction::MoveLeft),     BindAction::MoveLeft,     keyBtnW, labelColW);
    DrawBindingRow(Settings::ActionName(BindAction::MoveRight),    BindAction::MoveRight,    keyBtnW, labelColW);
    DrawBindingRow(Settings::ActionName(BindAction::Jump),         BindAction::Jump,         keyBtnW, labelColW);
    DrawBindingRow(Settings::ActionName(BindAction::Descend),      BindAction::Descend,      keyBtnW, labelColW);

    // ===== 杂项 / 面板 =====
    DrawGroupHeader(L("settings.control.group_misc").c_str());
    DrawBindingRow(Settings::ActionName(BindAction::EditPanel),   BindAction::EditPanel,   keyBtnW, labelColW);
    DrawBindingRow(Settings::ActionName(BindAction::PresetPanel), BindAction::PresetPanel, keyBtnW, labelColW);
    DrawBindingRow(Settings::ActionName(BindAction::DebugPanel),  BindAction::DebugPanel,  keyBtnW, labelColW);

    ImGui::Dummy(US::S(0.0f, 16.0f));
    ImGui::TextColored(Theme::AccentText(), L("settings.control.mouse").c_str());
    ImGui::Separator();

    // 鼠标灵敏度：滑块直接绑定Settings，改动立即应用到相机
    if (ImGui::SliderFloat("##MouseSensvty", &cfg.mouseSensitivity, 0.01f, 1.0f, "%.3f")) {
        Settings::ApplyControl();
    }
    ImGui::SameLine();
    ImGui::Text(L("settings.control.sensitivity").c_str());

    if (ImGui::Checkbox("##InvertMouse", &cfg.invertMouseY)) {}
    ImGui::SameLine();
    ImGui::Text(L("settings.control.invert_y").c_str());

    static bool mouseSmoothing = true;
    if (ImGui::Checkbox("##MouseSmoothing", &mouseSmoothing)) {}
    ImGui::SameLine();
    ImGui::Text(L("settings.control.smoothing").c_str());
}
} // namespace CubeDemo::UI
