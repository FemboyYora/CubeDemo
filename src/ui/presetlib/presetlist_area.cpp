// src/ui/presetlib/presetlist_area.cpp
#include "pch.h"
#include "ui/presetlib/presetlist_area.h"
#include "ui/presetlib/paralist_area.h"
#include "ui/theme.h"
#include "prefabs/preset_registry.h"
#include "utils/graphic_drawing.inl"

namespace CubeDemo::UI {

// 搜索/分类状态（供网格过滤使用）
static char s_Search[64] = "";
static int s_CurrentCat = 0;

// 左侧面板区域——预设列表区域（含搜索/分类/卡片网格）
void PresetlistArea::Render() {
    ImGui::Spacing();

    ImGui::SetNextItemWidth(-1);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, Theme::SearchBg());
    ImGui::InputTextWithHint("##Search", L("preset.search").c_str(), s_Search, IM_ARRAYSIZE(s_Search));
    ImGui::PopStyleColor();
    ImGui::Spacing();

    const char* categories[] = {
        L("preset.cat_0").c_str(), L("preset.cat_1").c_str(),
        L("preset.cat_2").c_str(), L("preset.cat_3").c_str()
    };
    ImGui::Text(L("preset.category").c_str());
    ImGui::SameLine();
    ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - US::S(100.0f));
    ImGui::Combo("##Category", &s_CurrentCat, categories, IM_ARRAYSIZE(categories));
    ImGui::Spacing();

    ImGui::BeginChild("PresetContainer", ImVec2(0, ImGui::GetContentRegionAvail().y - US::S(50.0f)), true);
    DrawPresetGrid();
    ImGui::EndChild();

    ImGui::Spacing();
    ImGui::Text(L("preset.current").c_str());
    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Text, Theme::TextGold());
    const auto& presets = Prefabs::AllPresets();
    const char* cur = m_CurrSelector.empty() ? L("preset.none").c_str() : m_CurrSelector.c_str();
    ImGui::Text("%s", cur);
    ImGui::PopStyleColor();
    (void)presets;
}

// 判断预制体是否通过搜索/分类过滤
static bool PassFilter(const Prefabs::PresetEntry& e) {
    if (s_CurrentCat == 1 && e.category != 1) return false; // 几何体
    if (s_CurrentCat == 2 && e.category != 2) return false; // 光源
    if (s_CurrentCat == 3 && e.category != 3) return false; // 自定义模型
    if (s_Search[0] != '\0') {
        const string name = Prefabs::PresetName(e);
        if (name.find(s_Search) == string::npos) return false;
    }
    return true;
}

// 预设卡片网格绘制（结构照抄 CMTP::RenderModelList，避免列宽/行高错位）
void PresetlistArea::DrawPresetGrid() {
    constexpr int columns = 3; // 三列让卡片更宽，英文显示更完整
    constexpr float cellPadX = 8.0f, cellPadY = 12.0f;

    const auto& presets = Prefabs::AllPresets();
    std::vector<int> visible;
    visible.reserve(presets.size());
    for (int i = 0; i < static_cast<int>(presets.size()); ++i) {
        if (PassFilter(presets[i])) visible.push_back(i);
    }

    ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, US::S(cellPadX, cellPadY));
    if (ImGui::BeginTable("PresetGrid", columns,
            ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_NoSavedSettings)) {
        for (size_t i = 0; i < visible.size(); i++) {
            if (i % columns == 0) ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(static_cast<int>(i % columns));
            const int presetIndex = visible[i];
            // 卡片宽度取单元格实际可用宽度，与 ImGui 列宽完全一致（不再手动计算）
            const float cardWidth = ImGui::GetContentRegionAvail().x;
            const float cardHeight = cardWidth * 1.5f; // 竖长方形：容纳图标 + 两行英文
            DrawPresetCard(Prefabs::PresetName(presets[presetIndex]).c_str(), presetIndex,
                           cardWidth, cardHeight);
        }
        ImGui::EndTable();
    }
    ImGui::PopStyleVar();
}

// 绘制单个预设卡片
void PresetlistArea::DrawPresetCard(const char* name, int id, float width, float height) {
    bool isSelected = (s_SelectedPreset == id);
    ImGui::PushID(id);

    // 与 ModelCard 一致：先加垂直间距再取坐标，卡片末尾复位光标
    ImGui::Dummy(US::S(0.0f, 4.0f));
    ImVec2 p = ImGui::GetCursorScreenPos();
    ImVec2 card_size(width, height);

    const bool clicked = ImGui::InvisibleButton("##card", card_size);
    // 双击判定独立于按钮返回：鼠标双击且悬停在本卡片上时加载参数
    const bool dblClicked = ImGui::IsMouseDoubleClicked(0) && ImGui::IsItemHovered();
    if (clicked || dblClicked) {
        s_SelectedPreset = id;
        UpdateSelector();
        if (dblClicked) ParalistArea::LoadPreset(id);
    }

    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImVec2 card_max(p.x + card_size.x, p.y + card_size.y);
    if (isSelected) {
        draw_list->AddRectFilled(p, card_max, Theme::CardSelectedFill(), US::S(8.0f));
        draw_list->AddRect(p, card_max, Theme::CardSelectedBorder(), US::S(8.0f), 0, US::S(2.0f));
    } else {
        draw_list->AddRectFilled(p, card_max, Theme::CardBg(), US::S(8.0f));
    }

    // 名字折成最多两行（英文尽量完整显示），放在卡片下部
    // 留出底衬左右 padding(4px) + 额外余量，确保文字底衬绝不超出卡片边界
    const float maxTextWidth = width - US::S(20.0f);
    // 严格截断：任何单个单词超宽也逐字符裁断加省略号，保证每行宽度 <= maxTextWidth
    auto truncate = [&](const string& s) -> string {
        if (s.empty() || ImGui::CalcTextSize(s.c_str()).x <= maxTextWidth) return s;
        const float ellipsis = ImGui::CalcTextSize("...").x;
        string out;
        for (char ch : s) {
            const string t = out + ch;
            if (ImGui::CalcTextSize(t.c_str()).x + ellipsis > maxTextWidth) break;
            out = t;
        }
        return out + "...";
    };
    std::vector<string> lines;
    {
        std::istringstream iss(name);
        string word, cur;
        while (iss >> word) {
            const string wordT = truncate(word); // 先截断超长单词
            const string test = cur.empty() ? wordT : cur + " " + wordT;
            if (ImGui::CalcTextSize(test.c_str()).x <= maxTextWidth) {
                cur = test;
            } else {
                if (!cur.empty()) { lines.push_back(cur); cur.clear(); }
                if (lines.size() >= 2) break;
                cur = wordT;
            }
        }
        if (lines.size() < 2 && !cur.empty()) lines.push_back(truncate(cur));
    }
    const float lineH = ImGui::GetTextLineHeight();
    const float textBlockH = lineH * (float)lines.size();
    const ImU32 textColor = isSelected ? ImColor(0.9f, 0.9f, 1.0f, 1.0f) : ImColor(1.0f, 1.0f, 1.0f, 1.0f);
    const float textTop = p.y + height - textBlockH - US::S(12.0f);
    for (size_t li = 0; li < lines.size(); ++li) {
        const float lw = ImGui::CalcTextSize(lines[li].c_str()).x;
        const float lx = p.x + (width - lw) * 0.5f;
        const float ly = textTop + lineH * (float)li;
        Utils::AddRectFilledRounded(draw_list,
            ImVec2(lx - US::S(4.0f), ly - US::S(3.0f)),
            ImVec2(lx + lw + US::S(4.0f), ly + lineH - US::S(1.0f)),
            ImColor(0.12f, 0.12f, 0.14f, 0.9f), US::S(6.0f));
        draw_list->AddText(ImVec2(lx, ly), textColor, lines[li].c_str());
    }

    // 图标：放在卡片上部居中，与下方文字分离
    const auto& presets = Prefabs::AllPresets();
    bool isLight = (id >= 0 && id < static_cast<int>(presets.size())) && presets[id].category == 2;
    const float icon_size = std::min(width * 0.5f, height * 0.34f);
    const ImVec2 center(p.x + width * 0.5f, p.y + height * 0.32f);
    if (isLight) {
        draw_list->AddCircleFilled(center, icon_size * 0.45f, ImColor(Theme::TextGold()));
    } else {
        ImVec2 a(center.x - icon_size*0.4f, center.y - icon_size*0.25f);
        ImVec2 b(center.x + icon_size*0.4f, center.y - icon_size*0.25f);
        ImVec2 c(center.x + icon_size*0.4f, center.y + icon_size*0.3f);
        ImVec2 d(center.x - icon_size*0.4f, center.y + icon_size*0.3f);
        draw_list->AddQuadFilled(a, b, c, d, Theme::CardIcon());
    }

    ImGui::SetCursorScreenPos(ImVec2(p.x, p.y + height));
    ImGui::Dummy(US::S(0.0f, 4.0f));
    ImGui::PopID();
}

// 更新选择器状态
void PresetlistArea::UpdateSelector() {
    const auto& presets = Prefabs::AllPresets();
    if (s_SelectedPreset >= 0 && s_SelectedPreset < static_cast<int>(presets.size())) {
        m_CurrSelector = Prefabs::PresetName(presets[s_SelectedPreset]);
    }
}
}   // namespace CubeDemo::UI
