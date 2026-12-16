// src/ui/settings/video.cpp
#include "pch.h"
#include "ui/settings/video.h"
#include "core/settings.h"

namespace CubeDemo::UI {

void VideoSettings::Render() {
    auto& cfg = Settings::Data();
    bool changed = false;

    ImGui::TextColored(ImVec4(0.26f, 0.59f, 0.98f, 1.0f), L("settings.video.title").c_str());
    ImGui::Separator();

    // 分辨率（选项文本与索引由Settings统一管理）
    ImGui::Text(L("settings.video.resolution").c_str());
    ImGui::SetNextItemWidth(US::S(200.0f));
    static const char* resolutionLabels[] = {
        Settings::ResolutionLabel(0), Settings::ResolutionLabel(1),
        Settings::ResolutionLabel(2), Settings::ResolutionLabel(3)
    };
    if (ImGui::Combo("##Resolution", &cfg.resolution, resolutionLabels, IM_ARRAYSIZE(resolutionLabels))) {
        changed = true;
    }

    // 全屏模式
    ImGui::Text(L("settings.video.fullscreen").c_str());
    ImGui::SameLine();
    if (ImGui::Checkbox("##Fullscreen", &cfg.fullscreen)) changed = true;

    // 垂直同步
    ImGui::Text(L("settings.video.vsync").c_str());
    ImGui::SameLine();
    if (ImGui::Checkbox("##VSync", &cfg.vsync)) changed = true;

    // HUD大小：任一档位被点击都立即应用
    int hudBefore = cfg.hudSize;
    ImGui::Text(L("settings.video.hud_size").c_str());
    ImGui::RadioButton("x1", &cfg.hudSize, 1); ImGui::SameLine();
    ImGui::RadioButton("x2", &cfg.hudSize, 2); ImGui::SameLine();
    ImGui::RadioButton("x3", &cfg.hudSize, 3); ImGui::SameLine();
    ImGui::RadioButton("x4", &cfg.hudSize, 4);
    if (cfg.hudSize != hudBefore) changed = true;

    // 有任何改动立即应用
    if (changed) Settings::ApplyVideo();

    ImGui::Dummy(US::S(0.0f, 20.0f));
    ImGui::TextColored(ImVec4(0.26f, 0.59f, 0.98f, 1.0f), L("settings.video.advanced").c_str());
    ImGui::Separator();

    // 异步加载资源：直接写入设置数据源，切换后下次加载场景即时生效
    ImGui::Text(L("settings.video.async_load").c_str());
    ImGui::SameLine();
    if (ImGui::Checkbox("##AsyncLoading", &cfg.asyncLoading)) {
        Settings::ApplyLoading();
    }
    ImGui::SameLine();
    ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.0f, 1.0f), L("settings.video.next_launch").c_str());

    // 画质预设（占位）
    static int qualityPreset = 2;
    ImGui::Text(L("settings.video.quality").c_str());
    ImGui::SetNextItemWidth(US::S(200.0f));
    const char* qualityOptions[] = {
        L("settings.video.quality_0").c_str(), L("settings.video.quality_1").c_str(),
        L("settings.video.quality_2").c_str(), L("settings.video.quality_3").c_str(),
        L("settings.video.quality_4").c_str()
    };
    ImGui::Combo("##QualityPreset", &qualityPreset, qualityOptions, IM_ARRAYSIZE(qualityOptions));
}
} // namespace CubeDemo::UI
