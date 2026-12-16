// src/ui/settings/audio.cpp
#include "pch.h"
#include "ui/settings/audio.h"

namespace CubeDemo::UI {

void AudioSettings::Render() {
    ImGui::TextColored(ImVec4(0.26f, 0.59f, 0.98f, 1.0f), L("settings.audio.title").c_str());
    ImGui::Separator();
    
    // 主音量
    static float masterVolume = 0.8f;
    ImGui::Text(L("settings.audio.master").c_str());
    ImGui::SliderFloat("##MasterVolume", &masterVolume, 0.0f, 1.0f, "%.2f");
    
    // 音乐音量
    static float musicVolume = 0.7f;
    ImGui::Text(L("settings.audio.music").c_str());
    ImGui::SliderFloat("##MusicVolume", &musicVolume, 0.0f, 1.0f, "%.2f");
    
    // 音效音量
    static float sfxVolume = 0.9f;
    ImGui::Text(L("settings.audio.sfx").c_str());
    ImGui::SliderFloat("##SFXVolume", &sfxVolume, 0.0f, 1.0f, "%.2f");
    
    // 环境音量
    static float ambientVolume = 0.6f;
    ImGui::Text(L("settings.audio.ambient").c_str());
    ImGui::SliderFloat("##AmbientVolume", &ambientVolume, 0.0f, 1.0f, "%.2f");
    
    ImGui::Dummy(US::S(0.0f, 20.0f));
    ImGui::TextColored(ImVec4(0.26f, 0.59f, 0.98f, 1.0f), L("settings.audio.advanced").c_str());
    ImGui::Separator();
    
    // 音频设备选择
    static int audioDevice = 0;
    ImGui::Text(L("settings.audio.device").c_str());
    if (ImGui::BeginCombo("##AudioDevice", L("settings.audio.device_default").c_str())) {
        ImGui::Selectable(L("settings.audio.device_default").c_str(), audioDevice == 0);
        ImGui::Selectable(L("settings.audio.device_speaker").c_str(), audioDevice == 1);
        ImGui::Selectable(L("settings.audio.device_headphone").c_str(), audioDevice == 2);
        ImGui::EndCombo();
    }
    
    // 空间音频
    static bool spatialAudio = true;
    ImGui::Text(L("settings.audio.spatial").c_str());
    ImGui::SameLine();
    ImGui::Checkbox("##SpatialAudio", &spatialAudio);
    ImGui::SameLine();
    ImGui::TextDisabled("(?)");
    if (ImGui::IsItemHovered()) {
        ImGui::BeginTooltip();
        ImGui::Text(L("settings.audio.placeholder").c_str());
        ImGui::EndTooltip();
    }
}
}   // namespace CubeDemo::UI
