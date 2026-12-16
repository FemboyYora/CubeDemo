// src/ui/settings/control.cpp
#include "pch.h"
#include "ui/settings/control.h"
#include "core/settings.h"

namespace CubeDemo::UI {
void CtrlSettings::Render() {
    auto& cfg = Settings::Data();

    ImGui::TextColored(ImVec4(0.26f, 0.59f, 0.98f, 1.0f), L("settings.control.bindings").c_str());
    ImGui::Separator();

    // 按键绑定表格（收紧单元格内边距，避免行距过大、“修改”按钮显示不全）
    ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, US::S(8.0f, 3.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, US::S(6.0f, 3.0f));
    if (ImGui::BeginTable("KeyBindings", 3, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg)) {
        ImGui::TableSetupColumn(L("settings.control.col_action").c_str());
        ImGui::TableSetupColumn(L("settings.control.col_key").c_str());
        ImGui::TableSetupColumn(L("settings.control.col_change").c_str(), ImGuiTableColumnFlags_WidthFixed, US::S(96.0f));
        ImGui::TableHeadersRow();

        const int actionCount = static_cast<int>(BindAction::Count);
        for (int i = 0; i < actionCount; i++) {
            BindAction action = static_cast<BindAction>(i);
            ImGui::TableNextRow();

            // 操作列
            ImGui::TableSetColumnIndex(0);
            ImGui::Text("%s", Settings::ActionName(action));

            // 按键列
            ImGui::TableSetColumnIndex(1);
            bool isListeningThis = INPUTS::s_IsListeningBind && INPUTS::s_ListenTarget == action;
            if (isListeningThis) {
                ImGui::TextColored(ImVec4(1.0f, 0.85f, 0.3f, 1.0f), L("settings.control.listening").c_str());
            } else {
                ImGui::Text("%s", Settings::KeyName(cfg.keys[i]).c_str());
            }

            // 修改列
            ImGui::TableSetColumnIndex(2);
            if (ImGui::SmallButton((L("settings.control.col_change") + "##" + std::to_string(i)).c_str())) {
                INPUTS::s_ListenTarget = action;
                INPUTS::s_IsListeningBind = true;
            }
        }

        ImGui::EndTable();
    }
    ImGui::PopStyleVar(2);

    ImGui::Dummy(US::S(0.0f, 20.0f));
    ImGui::TextColored(ImVec4(0.26f, 0.59f, 0.98f, 1.0f), L("settings.control.mouse").c_str());
    ImGui::Separator();

    // 鼠标灵敏度：滑块直接绑定Settings，改动立即应用到相机
    if (ImGui::SliderFloat("##MouseSensvty", &cfg.mouseSensitivity, 0.01f, 1.0f, "%.3f")) {
        Settings::ApplyControl();
    }
    ImGui::SameLine();
    ImGui::Text(L("settings.control.sensitivity").c_str());

    // 反转鼠标Y轴
    if (ImGui::Checkbox("##InvertMouse", &cfg.invertMouseY)) {
        // 反转逻辑在输入回调中实时读取Settings，无需额外应用
    }
    ImGui::SameLine();
    ImGui::Text(L("settings.control.invert_y").c_str());

    // 鼠标平滑（占位）
    static bool mouseSmoothing = true;
    if (ImGui::Checkbox("##MouseSmoothing", &mouseSmoothing)) {}
    ImGui::SameLine();
    ImGui::Text(L("settings.control.smoothing").c_str());
}
} // namespace CubeDemo::UI
