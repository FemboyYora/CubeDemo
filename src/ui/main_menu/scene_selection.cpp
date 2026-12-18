// src/ui/main_menu/scene_selection.cpp
#include "pch.h"
#include "ui/main_menu/scene_selection.h"
#include "utils/font_defines.h"
#include "loaders/font.h"
#include "loaders/texture.h"
#include "managers/scene.h"
#include "utils/graphic_drawing.inl"
#include "ui/theme.h"

namespace CubeDemo { extern Managers::SceneMng* SCENE_MNG; }

namespace CubeDemo::UI::MainMenu {


void SceneSelection::Render() {
    // 左侧场景选择区域 - 调整为25%宽度。
    // 高度占满从起始位置(窗口40%)到底栏上方的空间，不再固定 0.5 倍窗口高度，
    // 避免低分辨率下卡片被固定高度裁掉；允许滚动作为内容过多时的兜底。
    const float panelHeight = ImGui::GetWindowHeight() * 0.6f - US::S(90.0f);
    ImGui::BeginChild("SceneSelection",
        ImVec2(
            ImGui::GetWindowWidth() * SELECTION_WIDTH_RATIO,
            panelHeight
        ), true
    );
    
    ImGui::TextColored(ImVec4(0.26f, 0.59f, 0.98f, 1.00f), (string(ICON_FA_FOLDER_OPEN " ") + L("menu.select_scene")).c_str());
    ImGui::Separator();
    ImGui::Spacing();
    
    // 搜索输入框
    static char search[128] = "";
    ImGui::SetNextItemWidth(-1);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, Theme::SearchBg());
    ImGui::InputTextWithHint("##Search", L("menu.search_scene").c_str(), search, IM_ARRAYSIZE(search));
    ImGui::PopStyleColor();
    ImGui::Spacing();

    // 使用MainMenuBase中的场景列表
    auto& sceneList = MainMenuBase::m_sceneList;

    // 按搜索词过滤，保存原始索引，保证选中映射(m_selectedScene)不因过滤而错位。
    // 大小写不敏感子串匹配；同时匹配名称/描述/作者/路径，中文按 UTF-8 字节子串匹配。
    std::vector<int> matched;
    matched.reserve(sceneList.size());
    const string keyword = Utils::ToLower(string(search));
    for (int i = 0; i < static_cast<int>(sceneList.size()); ++i) {
        const SceneItem& s = sceneList[i];
        if (keyword.empty()
            || Utils::ToLower(s.name).find(keyword) != string::npos
            || Utils::ToLower(s.description).find(keyword) != string::npos
            || Utils::ToLower(s.author).find(keyword) != string::npos
            || Utils::ToLower(s.path).find(keyword) != string::npos) {
            matched.push_back(i);
        }
    }

    if (matched.empty()) {
        ImGui::TextDisabled("%s", L("menu.no_scene_found").c_str());
        ImGui::EndChild();
        return;
    }

    // ===== 卡片尺寸自适应 =====
    // 面板宽 = 窗口宽 * 25%，但卡片宽原先固定 US::S(CARD_WIDTH)（按屏幕缩放）。
    // 当程序窗口明显小于屏幕时，面板变窄而卡片不变 → 第二列被面板边界裁掉。
    // 因此卡片宽、高都必须依据面板实际可用空间收敛，保证两列完整可见。
    const ImVec2 avail = ImGui::GetContentRegionAvail();
    const int rows = (static_cast<int>(matched.size()) + 1) / 2;

    const float designW = US::S(CARD_WIDTH);
    const float designH = US::S(CARD_HEIGHT);
    const float cellPadX = US::S(CARD_SPACING_X);
    const float colGap = ImGui::GetStyle().ItemSpacing.x;
    // 两列：2*cardW + 两侧 cell padding + 列间距 <= 可用宽
    const float fitW = (avail.x - cellPadX * 2.0f - colGap) * 0.5f;
    const float cardW = std::clamp(std::min(designW, fitW), US::S(70.0f), designW);

    const float rowGap = US::S(CARD_SPACING_Y);
    float cardH = designH;
    if (rows > 0) {
        const float fitH = (avail.y - rowGap * rows) / static_cast<float>(rows);
        cardH = std::clamp(std::min(designH, fitH), US::S(70.0f), designH);
    }

    // 增加表格间距（响应式）
    ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, US::S(CARD_SPACING_X, CARD_SPACING_Y));

    // FixedFit：列宽由卡片宽度决定，cardW 已按面板可用宽收敛，不会溢出被裁剪
    if (ImGui::BeginTable("SceneGrid", 2, ImGuiTableFlags_SizingFixedFit)) {
        for (int slot = 0; slot < static_cast<int>(matched.size()); ++slot) {
            if (slot % 2 == 0) {
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
            } else {
                ImGui::TableSetColumnIndex(1);
            }

            // 增加卡片间距（响应式）
            ImGui::Dummy(US::S(0.0f, CARD_SPACING_Y / 4));

            // 用原始索引作为卡片 id，保持与预览面板的选中映射一致
            const int originalIndex = matched[slot];
            SceneCard(sceneList[originalIndex], originalIndex, cardW, cardH);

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
        Theme::PreviewBg(),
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
        Theme::CardLabelBg(),
        US::S(8.0f)
    );

    // 绘制场景名称（标签为深色底，文字始终用白字保证可读）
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
