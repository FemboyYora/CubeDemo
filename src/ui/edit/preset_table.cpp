// src/ui/edit/preset_table.cpp
#include "pch.h"
#include "ui/edit/preset_table.h"
#include "ui/edit/model_table.h"
#include "ui/theme.h"
#include "ui/widgets.h"
#include "utils/font_defines.h"
#include "prefabs/preset_registry.h"
#include "utils/graphic_drawing.inl"

namespace CubeDemo::UI {

// 与 model_table.cpp 的卡片间距常量保持一致
constexpr float CARD_SPACING_X = 8.0f;
constexpr float CARD_SPACING_Y = 16.0f;

static int s_SelectedIndex = -1; // -1 = 列表页，>=0 = 二级详情页

// 等比例联动拖拽（与预设库面板一致）
static void LockedDrag3(const char* id, vec3& v, float speed, float min, float max,
                        const char* fmt, bool lock) {
    vec3 before = v;
    ImGui::SetNextItemWidth(-1);
    if (ImGui::DragFloat3(id, &v.x, speed, min, max, fmt)) {
        if (lock) {
            for (int i = 0; i < 3; ++i) {
                if (std::fabs(v[i] - before[i]) > 1e-6f) {
                    float ref = std::fabs(before[i]) > 1e-6f ? before[i] : v[i];
                    if (std::fabs(ref) > 1e-6f) {
                        float ratio = v[i] / ref;
                        for (int j = 0; j < 3; ++j) if (j != i) v[j] = before[j] * ratio;
                    }
                    break;
                }
            }
        }
    }
}

// 预制体卡片：样式与 CMTP::ModelCard 完全一致（圆角背景/预览框/名字底衬/截断/间距）
static void PresetInstanceCard(const Prefabs::PlacedInstance& inst, int index, float width, float height) {
    const bool isSelected = (s_SelectedIndex == index);
    ImGui::PushID(index);

    ImVec2 p = ImGui::GetCursorScreenPos();
    const ImVec2 card_size(width, height);

    // 添加垂直间距（与 ModelCard 一致）
    ImGui::Dummy(US::S(0.0f, CARD_SPACING_Y / 4));
    p = ImGui::GetCursorScreenPos();

    // 不可见按钮（覆盖整个卡片区域）
    if (ImGui::InvisibleButton("##card", card_size)) s_SelectedIndex = index;

    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float rounding = US::S(12.0f);
    const ImU32 bgColor = isSelected ? Theme::CardSelectedFill() : Theme::CardBg();
    Utils::AddRectFilledRounded(dl, p, ImVec2(p.x + card_size.x, p.y + card_size.y), bgColor, rounding);
    if (isSelected) {
        Utils::AddRectRounded(dl, p, ImVec2(p.x + card_size.x, p.y + card_size.y), Theme::CardSelectedBorder(), rounding, US::S(2.0f));
    }
    if (ImGui::IsItemHovered()) {
        Utils::AddRectFilledRounded(dl, p, ImVec2(p.x + card_size.x, p.y + card_size.y), Theme::CardHover(), rounding);
    }

    // 预览图区域（与 ModelCard 相同的方框位置/尺寸）
    const float imageSize = std::min(width * 0.8f, height * 0.6f);
    const float imageX = p.x + (width - imageSize) * 0.5f;
    const float imageY = p.y + US::S(15.0f);
    const float imgPad = US::S(5.0f);
    Utils::AddRectFilledRounded(dl,
        ImVec2(imageX - imgPad, imageY - imgPad),
        ImVec2(imageX + imageSize + imgPad, imageY + imageSize + imgPad),
        Theme::PreviewBg(), US::S(6.0f));
    // 预览图标：几何体/自定义模型画方块，光源画圆点
    const bool isLight = inst.handle.type != Prefabs::PresetType::Primitive &&
                         inst.handle.type != Prefabs::PresetType::CustomModel;
    const ImVec2 center(imageX + imageSize * 0.5f, imageY + imageSize * 0.5f);
    const float ic = imageSize * 0.24f;
    if (isLight) dl->AddCircleFilled(center, ic, ImColor(Theme::TextGold()));
    else Utils::AddRectFilledRounded(dl,
             ImVec2(center.x - ic, center.y - ic), ImVec2(center.x + ic, center.y + ic),
             Theme::CardIcon(), US::S(4.0f));

    // 名字处理：与 ModelCard 相同的截断逻辑，确保不超出卡片
    std::string displayName = inst.name;
    ImVec2 text_size = ImGui::CalcTextSize(displayName.c_str());
    const float maxTextWidth = width - US::S(30.0f);
    if (text_size.x > maxTextWidth) {
        int numChars = (int)displayName.length();
        while (numChars > 3 && ImGui::CalcTextSize((displayName.substr(0, numChars) + "...").c_str()).x > maxTextWidth) {
            numChars--;
        }
        displayName = displayName.substr(0, numChars) + "...";
        text_size = ImGui::CalcTextSize(displayName.c_str());
    }
    const float text_pos_x = p.x + (width - text_size.x) * 0.5f;
    const float text_pos_y = p.y + height - text_size.y - US::S(25.0f);
    const float txPad = US::S(10.0f), tyPad = US::S(5.0f);
    Utils::AddRectFilledRounded(dl,
        ImVec2(text_pos_x - txPad, text_pos_y - tyPad),
        ImVec2(text_pos_x + text_size.x + txPad, text_pos_y + text_size.y + tyPad),
        ImColor(0.12f, 0.12f, 0.14f, 0.9f), US::S(8.0f));
    dl->AddText(ImVec2(text_pos_x, text_pos_y),
        isSelected ? ImColor(0.9f, 0.9f, 1.0f, 1.0f) : ImColor(1.0f, 1.0f, 1.0f, 1.0f),
        displayName.c_str());

    // 更新光标位置并添加底部间距（与 ModelCard 一致）
    ImGui::SetCursorScreenPos(ImVec2(p.x, p.y + height));
    ImGui::Dummy(US::S(0.0f, CARD_SPACING_Y / 4));
    ImGui::PopID();
}

// 一级界面：预制体列表（结构逐行复制自 CMTP::RenderModelList）
static void DrawInstancesList() {
    const auto& instances = Prefabs::GetInstances();
    if (instances.empty()) {
        ImGui::Text(L("edit.no_models").c_str());
        return;
    }

    // 搜索+过滤（与模型列表一致）
    static char searchFilter[128] = "";
    ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x * 0.7f);
    ImGui::InputTextWithHint("##Search", (string(ICON_FA_SEARCH " ") + L("edit.search_model")).c_str(), searchFilter, IM_ARRAYSIZE(searchFilter));

    const string keyword = Utils::ToLower(string(searchFilter));
    std::vector<int> filtered;
    filtered.reserve(instances.size());
    for (int i = 0; i < (int)instances.size(); ++i) {
        if (keyword.empty() || Utils::ToLower(instances[i].name).find(keyword) != string::npos) {
            filtered.push_back(i);
        }
    }
    if (filtered.empty()) {
        ImGui::TextDisabled("%s", L("edit.no_model_found").c_str());
        return;
    }

    ImGui::Text(L("edit.available_models").c_str());
    ImGui::Spacing();

    // 网格布局 - 使用表格确保正确的从左到右排列（与 RenderModelList 完全一致）
    if (ImGui::BeginChild("PresetInstanceGrid", ImVec2(0, 0), false, ImGuiWindowFlags_AlwaysVerticalScrollbar)) {
        ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, US::S(CARD_SPACING_X, CARD_SPACING_Y));

        if (ImGui::BeginTable("PresetInstances", 3,
                ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_NoSavedSettings)) {
            for (size_t i = 0; i < filtered.size(); i++) {
                if (i % 3 == 0) ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(static_cast<int>(i % 3));

                const float cardWidth = ImGui::GetContentRegionAvail().x;
                const float cardHeight = cardWidth * 1.2f;
                PresetInstanceCard(instances[filtered[i]], filtered[i], cardWidth, cardHeight);
            }
            ImGui::EndTable();
        }
        ImGui::PopStyleVar();
    }
    ImGui::EndChild(); // 注意：与 RenderModelList 一样在 if 外无条件调用
}

static void DrawInstanceDetail(size_t index, Camera* camera) {
    auto& inst = Prefabs::GetInstances()[index];
    auto& p = inst.params;
    static bool lockScale = true, lockRot = true;

    const ImVec2 containerSize = ImGui::GetContentRegionAvail();
    const float previewHeight = containerSize.y * 0.4f;

    // 顶部返回按钮（与模型列表一致）
    if (WrappedButton((string(ICON_FA_ARROW_LEFT " ") + L("edit.back_to_list")).c_str(),
                      US::S(180.0f, 50.0f))) {
        s_SelectedIndex = -1;
        return;
    }
    // 居中标题
    float textWidth = ImGui::CalcTextSize(inst.name.c_str()).x;
    ImGui::SetCursorPosX((containerSize.x - textWidth) * 0.5f);
    ImGui::Text("%s", inst.name.c_str());
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    // 预览区（几何体复用模型列表的 FBO 预览；光源显示提示）
    ImGui::BeginChild("PresetPreview", ImVec2(containerSize.x, previewHeight), true);
    if (inst.type == Prefabs::PresetType::Primitive || inst.type == Prefabs::PresetType::CustomModel) {
        CMTP::RenderPreviewFor(static_cast<Model*>(inst.handle.object));
    } else {
        ImGui::SetCursorPosY((previewHeight - ImGui::CalcTextSize(L("edit.light_no_preview").c_str()).y) * 0.5f);
        ImGui::SetCursorPosX((containerSize.x - ImGui::CalcTextSize(L("edit.light_no_preview").c_str()).x) * 0.5f);
        ImGui::TextColored(Theme::TextMuted(), L("edit.light_no_preview").c_str());
    }
    ImGui::EndChild();
    ImGui::Spacing();

    // 基本信息（与模型列表 TransformCtrls 一致：灰字 ID / 类型）
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    ImGui::TextDisabled(L("edit.id").c_str(), inst.id.c_str());
    ImGui::TextDisabled(L("edit.type_label").c_str(), inst.typeName.c_str());
    ImGui::TextDisabled(L("edit.name_label").c_str(), inst.name.c_str());

    const float columnWidth = ImGui::GetContentRegionAvail().x * 0.7f;
    const auto undoSize = US::S(120.0f, 50.0f);
    const string idTag = inst.id;

    bool changed = false;
    p.absolutePos = true; // 编辑面板里改的是真实坐标

    // 位置
    ImGui::Text(L("edit.position").c_str());
    ImGui::PushID(("Pos" + idTag).c_str());
    ImGui::SetNextItemWidth(columnWidth);
    if (ImGui::DragFloat3(("##PPos_" + idTag).c_str(), &p.position.x, 0.05f, -50.0f, 50.0f, "%.2f")) changed = true;
    ImGui::SameLine();
    if (ImGui::Button(ICON_FA_UNDO, undoSize)) { p.position = inst.initialParams.position; changed = true; }
    ImGui::PopID();

    // 旋转
    ImGui::Text(L("edit.rotation").c_str());
    ImGui::SameLine(); ImGui::Checkbox(L("edit.lock_axes").c_str(), &lockRot);
    ImGui::PushID(("Rot" + idTag).c_str());
    ImGui::SetNextItemWidth(columnWidth);
    if (lockRot) {
        vec3 before = p.rotation;
        if (ImGui::DragFloat3(("##PRot_" + idTag).c_str(), &p.rotation.x, 1.0f, -180.0f, 180.0f, "%.0f\xC2\xB0")) {
            for (int i = 0; i < 3; ++i) if (std::fabs(p.rotation[i] - before[i]) > 1e-6f) {
                float ref = std::fabs(before[i]) > 1e-6f ? before[i] : p.rotation[i];
                if (std::fabs(ref) > 1e-6f) { float r = p.rotation[i] / ref; for (int j = 0; j < 3; ++j) if (j != i) p.rotation[j] = before[j] * r; }
                break;
            }
            changed = true;
        }
    } else {
        if (ImGui::DragFloat3(("##PRot_" + idTag).c_str(), &p.rotation.x, 1.0f, -180.0f, 180.0f, "%.0f\xC2\xB0")) changed = true;
    }
    ImGui::SameLine();
    if (ImGui::Button(ICON_FA_UNDO, undoSize)) { p.rotation = inst.initialParams.rotation; changed = true; }
    ImGui::PopID();

    // 缩放
    ImGui::Text(L("edit.scale").c_str());
    ImGui::SameLine(); ImGui::Checkbox(L("edit.lock_ratio").c_str(), &lockScale);
    ImGui::PushID(("Scl" + idTag).c_str());
    ImGui::SetNextItemWidth(columnWidth);
    if (lockScale) {
        vec3 before = p.scale;
        if (ImGui::DragFloat3(("##PScl_" + idTag).c_str(), &p.scale.x, 0.01f, 0.01f, 10.0f, "%.2f")) {
            for (int i = 0; i < 3; ++i) if (std::fabs(p.scale[i] - before[i]) > 1e-6f) {
                float ref = std::fabs(before[i]) > 1e-6f ? before[i] : p.scale[i];
                if (std::fabs(ref) > 1e-6f) { float r = p.scale[i] / ref; for (int j = 0; j < 3; ++j) if (j != i) p.scale[j] = before[j] * r; }
                break;
            }
            changed = true;
        }
    } else {
        if (ImGui::DragFloat3(("##PScl_" + idTag).c_str(), &p.scale.x, 0.01f, 0.01f, 10.0f, "%.2f")) changed = true;
    }
    ImGui::SameLine();
    if (ImGui::Button(ICON_FA_UNDO, undoSize)) { p.scale = inst.initialParams.scale; changed = true; }
    ImGui::PopID();

    // 颜色与材质（实时更新）
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Text(L("edit.base_color").c_str());
    ImGui::SetNextItemWidth(-1);
    ImGui::ColorEdit4("##p_color", &p.baseColor.x, ImGuiColorEditFlags_AlphaBar | ImGuiColorEditFlags_DisplayRGB);
    if (ImGui::IsItemEdited()) changed = true;
    ImGui::Text(L("edit.emission").c_str());
    ImGui::SetNextItemWidth(-1);
    ImGui::ColorEdit3("##p_emit", &p.emission.x);
    if (ImGui::IsItemEdited()) changed = true;
    ImGui::SliderFloat(L("edit.emission_strength").c_str(), &p.emissionStrength, 0.0f, 5.0f, "%.1f");
    if (ImGui::IsItemEdited()) changed = true;
    if (inst.type != Prefabs::PresetType::Primitive && inst.type != Prefabs::PresetType::CustomModel) {
        ImGui::SliderFloat(L("edit.light_intensity").c_str(), &p.intensity, 10.0f, 100.0f, "%.1f");
        if (ImGui::IsItemEdited()) changed = true;
        if (inst.type == Prefabs::PresetType::AreaLight) {
            ImGui::DragFloat2("面光半宽/半高", &p.lightSize.x, 0.1f, 0.1f, 10.0f, "%.1f");
            if (ImGui::IsItemEdited()) changed = true;
        }
    }
    if (changed) Prefabs::UpdateInstance(index, p); // 参数改动实时生效

    // 操作按钮组（与模型列表 ModelActions 一致，全宽单行）
    ImGui::Spacing();
    ImGui::Separator();
    const float buttonWidth = ImGui::GetContentRegionAvail().x;
    const auto buttonSize = ImVec2(buttonWidth, US::S(50.0f));
    if (WrappedButton((string(ICON_FA_ARROW_RIGHT " ") + L("edit.teleport_instance")).c_str(), buttonSize)) {
        Prefabs::TeleportInstanceToCamera(index, camera);
    }
    if (WrappedButton((string(ICON_FA_ARROW_LEFT " ") + L("edit.teleport_camera_instance")).c_str(), buttonSize)) {
        Prefabs::TeleportCameraToInstance(index, camera);
    }
    if (WrappedButton((string(ICON_FA_TRASH " ") + L("edit.delete_instance")).c_str(), buttonSize)) {
        Prefabs::DeleteInstance(index);
        s_SelectedIndex = -1;
        return;
    }
    if (WrappedButton((string(ICON_FA_CLONE " ") + L("edit.clone_instance")).c_str(), buttonSize)) {
        Prefabs::CloneInstance(index);
    }
}

void PresetTable::SelectInstance(size_t index) {
    if (index < Prefabs::GetInstances().size()) s_SelectedIndex = (int)index;
}

void PresetTable::Render(Camera* camera) {
    // 与 CMTP::Render 一致的外层容器（带边框），保持两个列表外观统一
    ImGui::BeginChild("PresetTableContainer", ImVec2(0, 0), true);
    if (s_SelectedIndex >= (int)Prefabs::GetInstances().size()) s_SelectedIndex = -1;
    if (s_SelectedIndex < 0) DrawInstancesList();
    else DrawInstanceDetail((size_t)s_SelectedIndex, camera);
    ImGui::EndChild();
}

}  // namespace CubeDemo::UI
