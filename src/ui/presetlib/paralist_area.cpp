// src/ui/panels/paralist_area.cpp
#include "pch.h"
#include "ui/presetlib/_areas.h"
#include "ui/theme.h"
#include "prefabs/preset_registry.h"

namespace CubeDemo::UI {

// 当前编辑参数（随选中预制体切换）
static Prefabs::PresetParams s_Params;

void ParalistArea::LoadPreset(int index) {
    const auto& presets = Prefabs::AllPresets();
    if (index < 0 || index >= static_cast<int>(presets.size())) return;
    // 光源用较小 scale，几何体用 1
    s_Params = Prefabs::PresetParams{};
    s_Params.scale = vec3(1.0f);
    s_Params.baseColor = vec4(1.0f);
}

static const Prefabs::PresetEntry* CurrentEntry() {
    const auto& presets = Prefabs::AllPresets();
    const int idx = PresetlistArea::s_SelectedPreset;
    return (idx >= 0 && idx < static_cast<int>(presets.size())) ? &presets[idx] : nullptr;
}

// 右侧参数面板
void ParalistArea::Render() {
    if (PresetlistArea::s_SelectedPreset == -1) {
        ImGui::SetCursorPosY(ImGui::GetWindowHeight() * 0.4f);
        ImGui::SetCursorPosX((ImGui::GetWindowWidth() - ImGui::CalcTextSize(L("preset.select_hint").c_str()).x) * 0.5f);
        ImGui::TextColored(Theme::TextMuted(), L("preset.select_hint").c_str());
        return;
    }

    PanelHeader();
    ImGui::Spacing();

    ImGui::BeginChild("ParamsArea", ImVec2(0, -ImGui::GetFrameHeightWithSpacing() * 1.8), true);
    TransformSection();
    ColorSection();
    // 着色器设置 / 物理材质 / 高级设置：PBR 与物理尚未实现，暂不展示
    ImGui::EndChild();

    ActionButtons();
}

// 位置输入缓冲（"-" 表示相对相机前方，输入三个数字则为绝对坐标）
static char s_PosBuf[64] = "-";
static bool s_LockScale = true;
static bool s_LockRotation = true;

// 解析位置字符串：返回是否绝对坐标
static bool ParsePos(const char* buf, vec3& out) {
    string s(buf);
    // 去掉括号
    for (char& c : s) if (c == '(' || c == ')' || c == '[' || c == ']') c = ' ';
    float v[3] = {0, 0, 0};
    int n = std::sscanf(s.c_str(), "%f %f %f", &v[0], &v[1], &v[2]);
    if (n >= 3) { out = vec3(v[0], v[1], v[2]); return true; }
    return false;
}

// 等比例联动：当某个分量变化时，按比值同步其它两个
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

// 模型变换参数组
void ParalistArea::TransformSection() {
    if (ImGui::CollapsingHeader(L("preset.transform").c_str(), ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::Spacing();
        // 位置：纯输入框，"-" 表示相对相机前方
        ImGui::Text(L("edit.position").c_str());
        ImGui::SameLine();
        ImGui::TextDisabled(L("preset.pos_hint").c_str());
        ImGui::SetNextItemWidth(-1);
        if (ImGui::InputText("##PositionText", s_PosBuf, IM_ARRAYSIZE(s_PosBuf))) {
            vec3 absPos;
            if (ParsePos(s_PosBuf, absPos)) {
                s_Params.absolutePos = true;
                s_Params.position = absPos;
            } else {
                s_Params.absolutePos = false;
                s_Params.position = vec3(0.0f);
            }
        }

        ImGui::Spacing();
        // 缩放 + 锁定比例
        ImGui::Text(L("edit.scale").c_str());
        ImGui::SameLine();
        ImGui::Checkbox(L("preset.lock_ratio").c_str(), &s_LockScale);
        LockedDrag3("##Scale", s_Params.scale, 0.01f, 0.01f, 10.0f, "%.2f", s_LockScale);

        ImGui::Spacing();
        // 旋转 + 锁定（光源现在也支持旋转）
        ImGui::Text(L("edit.rotation").c_str());
        ImGui::SameLine();
        ImGui::Checkbox(L("preset.lock_axes").c_str(), &s_LockRotation);
        LockedDrag3("##Rotation", s_Params.rotation, 1.0f, -180.0f, 180.0f, "%.0f\xC2\xB0", s_LockRotation);

        ImGui::Separator();
        ImGui::Spacing();
    }
}

// 颜色与材质参数组
void ParalistArea::ColorSection() {
    if (ImGui::CollapsingHeader(L("preset.color").c_str(), ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::Spacing();
        ImGui::Text(L("preset.base_color").c_str());
        ImGui::SetNextItemWidth(-1);
        ImGui::ColorEdit4("##BaseColor", &s_Params.baseColor.x,
            ImGuiColorEditFlags_AlphaBar | ImGuiColorEditFlags_DisplayRGB);

        ImGui::Spacing();
        ImGui::Text(L("preset.emission").c_str());
        ImGui::SetNextItemWidth(ImGui::GetWindowWidth() * 0.4f);
        ImGui::ColorEdit3("##EmissionColor", &s_Params.emission.x,
            ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel);
        ImGui::SameLine();
        ImGui::SetNextItemWidth(-1);
        ImGui::SliderFloat("##EmissionStrength", &s_Params.emissionStrength, 0.0f, 5.0f,
                           L("preset.strength").c_str(), 1.0f);

        const Prefabs::PresetEntry* entry = CurrentEntry();
        if (entry && entry->category == 2) {
            ImGui::Spacing();
            ImGui::Text(L("preset.intensity").c_str());
            ImGui::SetNextItemWidth(-1);
            ImGui::SliderFloat("##Intensity", &s_Params.intensity, 10.0f, 100.0f, "%.1f");
            if (entry->type == Prefabs::PresetType::AreaLight) {
                ImGui::Text(L("preset.half_size").c_str());
                ImGui::SetNextItemWidth(-1);
                ImGui::DragFloat2("##LightSize", &s_Params.lightSize.x, 0.1f, 0.1f, 10.0f, "%.1f");
            }
        }
        ImGui::Separator();
        ImGui::Spacing();
    }
}

// 面板标题栏（显示当前选中预制体名称）
void ParalistArea::PanelHeader() {
    ImGui::TextColored(Theme::Text(), L("preset.edit_params").c_str());
    ImGui::Spacing();
    const Prefabs::PresetEntry* entry = CurrentEntry();
    if (entry) {
        ImGui::PushStyleColor(ImGuiCol_Text, Theme::Text());
        ImGui::Text("%s", Prefabs::PresetName(*entry).c_str());
        ImGui::PopStyleColor();
    }
}

// 底部操作按钮
void ParalistArea::ActionButtons() {
    ImGui::Spacing();
    ImGui::PushStyleColor(ImGuiCol_Button, Theme::Accent());
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, Theme::AccentHover());
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, Theme::AccentActive());
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    const Prefabs::PresetEntry* entry = CurrentEntry();
    if (ImGui::Button(L("preset.place").c_str(), US::S(140.0f, 50.0f))) {
        if (entry) Prefabs::PlacePreset(*entry, s_Params, Camera::GetCamera());
    }
    ImGui::PopStyleColor(4);

    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Button, Theme::Button());
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, Theme::ButtonHovered());
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, Theme::ButtonActive());
    if (ImGui::Button(L("preset.apply").c_str(), US::S(200.0f, 50.0f))) {
        Prefabs::ApplyParams(Prefabs::LastPlaced(), s_Params);
    }
    ImGui::PopStyleColor(3);
}
} // namespace CubeDemo::UI
