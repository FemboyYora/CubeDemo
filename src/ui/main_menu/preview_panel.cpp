// src/ui/main_menu/preview_panel.cpp
#include "pch.h"
#include "ui/widgets.h"
#include "ui/screens/loading.h"
#include "ui/main_menu/preview_panel.h"
#include "ui/main_menu/panel.h"
#include "utils/font_defines.h"
#include "ui/theme.h"
#include "loaders/font.h"
#include "loaders/texture.h"
#include "managers/scene.h"
#include "ui/panels/unsaved_dialog.h"

using MainMenuPanel = CubeDemo::UI::MainMenuPanel;

namespace CubeDemo { extern Managers::SceneMng* SCENE_MNG; }

namespace CubeDemo::UI::MainMenu {

void PreviewPanel::Render() {
    // 右侧预览区域
    // 与场景选择面板同高，占满从起始位置到底栏上方的空间
    const float panelHeight = ImGui::GetWindowHeight() * 0.6f - US::S(90.0f);
    ImGui::BeginChild("PreviewPanel",
        ImVec2(
            ImGui::GetWindowWidth() * PREVIEW_WIDTH_RATIO,
            panelHeight
        ), true
    );

    // 当前选中的场景（未选择时为nullptr）
    const bool hasSelection =
        m_selectedScene >= 0 && m_selectedScene < static_cast<int>(m_sceneList.size());
    const SceneItem* selected = hasSelection ? &m_sceneList[m_selectedScene] : nullptr;

    // ===== 标题行：左侧标题，右侧主操作按钮 =====
    const ImVec2 headerPos = ImGui::GetCursorPos();
    const float headerWidth = ImGui::GetContentRegionAvail().x;
    const ImVec2 loadButtonSize(US::S(200.0f), US::S(48.0f));
    const float titleLineHeight = ImGui::GetTextLineHeight();
    const float headerHeight = selected ? loadButtonSize.y : titleLineHeight;
    const float titleOffsetY = selected
        ? std::max(0.0f, (loadButtonSize.y - titleLineHeight) * 0.5f)
        : 0.0f;

    // 标题在标题行内垂直居中
    ImGui::SetCursorPos(ImVec2(headerPos.x, headerPos.y + titleOffsetY));
    ImGui::TextColored(ImVec4(0.26f, 0.59f, 0.98f, 1.00f), (string(ICON_FA_EYE " ") + L("menu.scene_preview")).c_str());

    // “加载场景”主按钮：仅选中场景后显示，固定在标题行右侧
    if (selected) {
        string selectedSceneID;
        for (const auto& [id, scenePtr] : SCENE_MNG->GetAllScenes()) {
            if (scenePtr->GetSceneInfo().resourcePath == selected->path) {
                selectedSceneID = id;
                break;
            }
        }

        const bool loading = LoadingScreen::s_isLoading;
        const bool loadingSelected = loading && selectedSceneID == LoadingScreen::s_targetSceneID;
        const bool loadingOther = loading && !loadingSelected;
        ImGui::SetCursorPos(ImVec2(headerPos.x + headerWidth - loadButtonSize.x, headerPos.y));
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, US::S(8.0f));
        if (loadingOther) {
            // 正在加载另一个场景：保留“加载场景”文案，但置灰并显示禁止光标。
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.28f, 0.28f, 0.30f, 0.95f));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.30f, 0.30f, 0.32f, 0.95f));
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.28f, 0.28f, 0.30f, 0.95f));
        } else {
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.19f, 0.49f, 0.89f, 0.95f));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.26f, 0.59f, 0.98f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.14f, 0.39f, 0.76f, 1.0f));
        }

        // 加载期间始终禁用点击；仍可切换场景卡片及操作主菜单的其他按钮。
        ImGui::BeginDisabled(loading);
        const string buttonLabel = loadingSelected
            ? (string(ICON_FA_COGS " ") + L("menu.loading"))
            : (string(ICON_FA_PLAY " ") + L("menu.load_scene"));
        if (UI::WrappedButton(buttonLabel.c_str(), loadButtonSize)) {
            if (!selectedSceneID.empty()) {
                // 只登记请求，实际加载在主循环逐帧推进，UI不会卡死。
                UnsavedDialog::RequestSwitch(selectedSceneID, true);
            } else {
                std::cerr << "未找到匹配的场景ID: " << selected->path << std::endl;
            }
        }
        ImGui::EndDisabled();

        // 禁用状态下IsItemHovered默认返回false，需要显式允许。
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
            if (loadingOther) {
                ImGui::SetMouseCursor(ImGuiMouseCursor_NotAllowed);
                ImGui::SetTooltip("%s", L("menu.loading_tip").c_str());
            } else if (loadingSelected) {
                ImGui::SetTooltip("%s", L("menu.loading_tip").c_str());
            } else {
                ImGui::SetTooltip(L("menu.load_scene_tip").c_str(), selected->name.c_str());
            }
        }

        ImGui::PopStyleColor(3);
        ImGui::PopStyleVar();
    }

    // 标题行之后的分隔线
    ImGui::SetCursorPosY(headerPos.y + headerHeight);
    ImGui::Separator();
    ImGui::Spacing();

    if (selected) {
        const auto& scene = *selected;

        // ===== 左右两栏：左侧预览图(约42%)，右侧文字信息 =====
        const float totalW = ImGui::GetContentRegionAvail().x;
        const float contentH = ImGui::GetContentRegionAvail().y;
        const float imageColW = totalW * 0.42f;
        const float infoColW = totalW - imageColW - ImGui::GetStyle().ItemSpacing.x;

        // ---------- 左栏：预览图 ----------
        ImGui::BeginChild("PreviewImageCol", ImVec2(imageColW, contentH), false,
            ImGuiWindowFlags_NoScrollbar);
        {
            GLuint texID = scene.preview->ID.load();
            ImTextureID imguiTexID = reinterpret_cast<ImTextureID>(static_cast<uintptr_t>(texID));

            // 预览图尺寸：受本栏宽高双重约束，居中显示
            float availW = ImGui::GetContentRegionAvail().x;
            float availH = ImGui::GetContentRegionAvail().y;
            float previewSize = std::min(availW * 0.92f, availH * 0.92f);
            ImGui::SetCursorPosX((availW - previewSize) * 0.5f);
            ImGui::SetCursorPosY((availH - previewSize) * 0.5f);

            // 预览图边框
            ImVec2 p = ImGui::GetCursorScreenPos();
            const float pBorder = US::S(5.0f);
            ImDrawList* draw_list = ImGui::GetWindowDrawList();
            draw_list->AddRectFilled(
                ImVec2(p.x - pBorder, p.y - pBorder),
                ImVec2(p.x + previewSize + pBorder, p.y + previewSize + pBorder),
                Theme::PreviewFrame()
            );
            ImGui::Image(imguiTexID, ImVec2(previewSize, previewSize));
        }
        ImGui::EndChild();

        ImGui::SameLine();

        // ---------- 右栏：文字信息 ----------
        ImGui::BeginChild("PreviewInfoCol", ImVec2(infoColW, contentH), false,
            ImGuiWindowFlags_NoScrollbar);
        {
            // 信息行之间稍微收紧，给标题行里的按钮留出足够的空间
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, US::S(15.0f, 8.0f));

            // 场景名称
            ImGui::TextColored(Theme::Text(), L("menu.scene_name").c_str());
            ImGui::SameLine();
            ImGui::Text("%s", scene.name.c_str());

            // 作者
            ImGui::TextColored(Theme::Text(), L("menu.author").c_str());
            ImGui::SameLine();
            ImGui::TextWrapped("%s", scene.author.c_str());

            // 描述
            ImGui::TextColored(Theme::Text(), L("menu.description").c_str());
            ImGui::SameLine();
            ImGui::TextWrapped("%s", scene.description.c_str());

            // 文件路径（次要信息，颜色稍微弱化）
            ImGui::TextColored(Theme::Text(), L("menu.file_path").c_str());
            ImGui::PushFont(FL::GetDefaultFont(), 22.0f);
            ImGui::PushStyleColor(ImGuiCol_Text, Theme::TextMuted());
            ImGui::TextWrapped("%s", scene.path.c_str());
            ImGui::PopStyleColor();
            ImGui::PopFont();

            ImGui::PopStyleVar();
        }
        ImGui::EndChild();
    } else {
        // 未选择场景时的提示
        ImGui::SetCursorPosY(ImGui::GetWindowHeight() * 0.4f);
        ImGui::SetCursorPosX((ImGui::GetWindowWidth() - US::S(300.0f)) * 0.5f);
        ImGui::TextColored(Theme::TextFaint(), L("menu.select_scene_hint").c_str());
    }
    ImGui::EndChild();
}
} // namespace CubeDemo::UI::MainMenu
