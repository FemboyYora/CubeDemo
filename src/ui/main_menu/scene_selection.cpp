// src/ui/main_menu/scene_selection.cpp
#include "pch.h"
#include "ui/main_menu/scene_selection.h"
#include "utils/font_defines.h"
#include "loaders/font.h"
#include "loaders/texture.h"
#include "managers/scene.h"
#include "utils/graphic_drawing.inl"

namespace CubeDemo { extern Managers::SceneMng* SCENE_MNG; }

namespace CubeDemo::UI::MainMenu {


void SceneSelection::Render() {
    // 左侧场景选择区域 - 调整为25%宽度
    ImGui::BeginChild("SceneSelection", 
        ImVec2(
            ImGui::GetWindowWidth() * SELECTION_WIDTH_RATIO,
            ImGui::GetWindowHeight() * 0.5f
        ), true,
        ImGuiWindowFlags_NoScrollbar
    );
    
    ImGui::TextColored(ImVec4(0.26f, 0.59f, 0.98f, 1.00f), (string(ICON_FA_FOLDER_OPEN " ") + L("menu.select_scene")).c_str());
    ImGui::Separator();
    ImGui::Spacing();
    
    // 搜索输入框
    static char search[32] = "";
    ImGui::SetNextItemWidth(-1);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.15f, 0.15f, 0.15f, 1.0f));
    ImGui::InputTextWithHint("##Search", L("menu.search_scene").c_str(), search, IM_ARRAYSIZE(search));
    ImGui::PopStyleColor();
    ImGui::Spacing();
    
    // 增加表格间距（响应式）
    ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, US::S(CARD_SPACING_X, CARD_SPACING_Y));
    
    // 使用MainMenuBase中的场景列表
    auto& sceneList = MainMenuBase::m_sceneList;
    
    if (ImGui::BeginTable("SceneGrid", 2, ImGuiTableFlags_SizingFixedFit)) {
        for (int i = 0; i < sceneList.size(); i++) {
            if (i % 2 == 0) {
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
            } else {
                ImGui::TableSetColumnIndex(1);
            }
            
            // 增加卡片间距（响应式）
            ImGui::Dummy(US::S(0.0f, CARD_SPACING_Y / 4));
            
            // 传递正确的SceneItem类型（尺寸按比例缩放）
            SceneCard(sceneList[i], i, US::S(CARD_WIDTH), US::S(CARD_HEIGHT));
            
            ImGui::Dummy(US::S(0.0f, CARD_SPACING_Y / 4));
        }
        ImGui::EndTable();
    }
    
    ImGui::PopStyleVar();
    ImGui::EndChild();
}

void SceneSelection::SceneCard(const SceneItem& scene, int id, float width, float height) {
    bool isSelected = (m_selectedScene == id);
    ImGui::PushID(id);
    
    // 获取当前绘制位置
    ImVec2 p = ImGui::GetCursorScreenPos();
    ImVec2 card_size(width, height);
    
    // 不可见按钮（覆盖整个卡片区域）
    if (ImGui::InvisibleButton("##card", card_size)) {
        m_selectedScene = id;
    }
    
    // 绘制卡片背景
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    
    // 卡片圆角
    const float rounding = US::S(12.0f);
    
    // 卡片背景颜色
    ImU32 bgColor = isSelected ? 
        ImColor(0.20f, 0.20f, 0.22f, 1.0f) : 
        ImColor(0.15f, 0.15f, 0.17f, 1.0f);
    
    // 使用兼容方法绘制圆角矩形
    Utils::AddRectFilledRounded(draw_list, p, ImVec2(p.x + card_size.x, p.y + card_size.y), bgColor, rounding);
    
    // 绘制高亮边框（选中状态）
    if (isSelected) {
        Utils::AddRectRounded(draw_list, p, ImVec2(p.x + card_size.x, p.y + card_size.y), ImColor(0.26f, 0.59f, 0.98f, 1.0f), rounding, US::S(2.0f));
    }
    
    // 添加卡片悬停效果
    if (ImGui::IsItemHovered()) {
        Utils::AddRectFilledRounded(draw_list, p, ImVec2(p.x + card_size.x, p.y + card_size.y), ImColor(255, 255, 255, 20), rounding);
    }
    
    // 预览图
    GLuint texID = scene.preview->ID.load();
    ImTextureID imguiTexID = reinterpret_cast<ImTextureID>(static_cast<uintptr_t>(texID));
    
    // 计算预览图位置（居中）
    float imageSize = std::min(width * 0.8f, height * 0.6f);
    float imageX = p.x + (width - imageSize) * 0.5f;
    float imageY = p.y + US::S(15.0f);
    const float imgPad = US::S(5.0f);
    
    // 绘制预览图背景
    Utils::AddRectFilledRounded(draw_list,
        ImVec2(imageX - imgPad, imageY - imgPad),
        ImVec2(imageX + imageSize + imgPad, imageY + imageSize + imgPad),
        ImColor(0.10f, 0.10f, 0.12f, 1.0f),
        US::S(6.0f)
    );
    
    // 绘制预览图
    draw_list->AddImageRounded(
        imguiTexID, 
        ImVec2(imageX, imageY), 
        ImVec2(imageX + imageSize, imageY + imageSize),
        ImVec2(0, 0), ImVec2(1, 1),
        IM_COL32_WHITE,
        US::S(6.0f)
    );
    
    // 场景名称（居中）
    ImGui::PushFont(FL::GetDefaultFont(), 0.0f);
    ImVec2 text_size = ImGui::CalcTextSize(scene.name.c_str());
    float text_pos_x = p.x + (width - text_size.x) * 0.5f;
    float text_pos_y = p.y + height - text_size.y - US::S(15.0f);
    const float txPad = US::S(10.0f), tyPad = US::S(5.0f);
    
    // 绘制场景名称背景
    Utils::AddRectFilledRounded(draw_list,
        ImVec2(text_pos_x - txPad, text_pos_y - tyPad),
        ImVec2(text_pos_x + text_size.x + txPad, text_pos_y + text_size.y + tyPad),
        ImColor(0.12f, 0.12f, 0.14f, 0.9f),
        US::S(8.0f)
    );
    
    // 绘制场景名称
    draw_list->AddText(
        ImVec2(text_pos_x, text_pos_y), 
        isSelected ? ImColor(0.9f, 0.9f, 1.0f, 1.0f) : ImColor(1.0f, 1.0f, 1.0f, 1.0f),
        scene.name.c_str()
    );
    ImGui::PopFont();
    
    // 更新光标位置
    ImGui::SetCursorScreenPos(ImVec2(p.x, p.y + height));
    
    ImGui::PopID();
}
}   // namespace CubeDemo::UI::MainMenu
