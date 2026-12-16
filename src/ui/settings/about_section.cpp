// src/ui/settings/about_section.cpp
#include "pch.h"
#include "ui/settings/about_section.h"

namespace CubeDemo { extern const char* APPLICATION_VERSION; }

namespace CubeDemo::UI {

void AboutSection::Render() {

    // Logo区域
    ImGui::SetCursorPosX((ImGui::GetWindowWidth() - US::S(200.0f)) * 0.5f);
    // 假设0是占位纹理ID
    ImGui::Image(
        ImTextureRef( (ImTextureID)(intptr_t) 0 ),
        US::S(200.0f, 100.0f)
    );
    
    // 版本号来自APPLICATION_VERSION，文本模板来自语言文件
    const string versionText = LF("settings.about.version", CubeDemo::APPLICATION_VERSION);
    ImGui::SetCursorPosX((ImGui::GetWindowWidth() - ImGui::CalcTextSize(versionText.c_str()).x) * 0.5f);
    ImGui::Text("%s", versionText.c_str());
    
    ImGui::SetCursorPosX((ImGui::GetWindowWidth() - ImGui::CalcTextSize(L("settings.about.subtitle").c_str()).x) * 0.5f);
    ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), L("settings.about.subtitle").c_str());
    
    ImGui::Dummy(US::S(0.0f, 20.0f));
    
    // 开发团队
    ImGui::TextColored(ImVec4(0.26f, 0.59f, 0.98f, 1.0f), L("settings.about.team").c_str());
    ImGui::Separator();
    

    ImGui::BulletText(L("settings.about.no_team").c_str());
    ImGui::BulletText(L("settings.about.author").c_str());
    ImGui::SameLine();
    ImGui::TextDisabled("(?)");
    if (ImGui::IsItemHovered()) {
        ImGui::BeginTooltip();
        ImGui::Text("QwQ");
        ImGui::EndTooltip();
    }

    ImGui::Dummy(US::S(0.0f, 20.0f));
    
    // 技术特性
    ImGui::TextColored(ImVec4(0.26f, 0.59f, 0.98f, 1.0f), L("settings.about.features").c_str());
    ImGui::Separator();

    ImGui::BulletText(L("settings.about.f1").c_str());
    ImGui::BulletText(L("settings.about.f2").c_str());
    ImGui::BulletText(L("settings.about.f3").c_str());
    
    ImGui::Dummy(US::S(0.0f, 20.0f));
    

    ImGui::TextColored(ImVec4(0.26f, 0.59f, 0.98f, 1.0f), L("settings.about.about_author").c_str());
    ImGui::Separator();
    ImGui::TextWrapped(L("settings.about.desc").c_str());
    
    ImGui::Dummy(US::S(0.0f, 10.0f));
    ImGui::Text(L("settings.about.bilibili").c_str());
    ImGui::SameLine();
    ImGui::TextColored(ImVec4(0.26f, 0.59f, 0.98f, 1.0f), "https://space.bilibili.com/23009587");
    
    ImGui::Text("GitHub: ");
    ImGui::SameLine();
    ImGui::TextColored(ImVec4(0.26f, 0.59f, 0.98f, 1.0f), "https://github.com/FemboyYora");

    ImGui::Text("QQ: ");
    ImGui::SameLine();
    ImGui::TextColored(ImVec4(0.26f, 0.59f, 0.98f, 1.0f), "1424040082");
}
}