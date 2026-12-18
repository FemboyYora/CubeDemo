// src/ui/settings/about_section.cpp
#include "pch.h"
#include "ui/settings/about_section.h"
#include "loaders/image.h"

namespace CubeDemo { extern const char* APPLICATION_VERSION; }

namespace CubeDemo::UI {

// 关于页 Logo：把应用图标 PNG 上传为GL纹理，静态缓存，只加载一次
static ImTextureID GetLogoTex() {
    static ImTextureID tex = []() -> ImTextureID {
        auto img = IL::LoadWindowIcon("../resources/images/icon/Cubewright.png");
        if (!img || img->channels != 4) return ImTextureID(0);
        GLuint glTex = 0;
        glGenTextures(1, &glTex);
        glBindTexture(GL_TEXTURE_2D, glTex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, img->width, img->height, 0,
                     GL_RGBA, GL_UNSIGNED_BYTE, img->data.get());
        return reinterpret_cast<ImTextureID>(static_cast<uintptr_t>(glTex));
    }();
    return tex;
}

void AboutSection::Render() {

    // Logo区域（应用图标，正方形居中）
    const float logoSize = US::S(120.0f);
    const ImTextureID logoTex = GetLogoTex();
    if (logoTex) {
        ImGui::SetCursorPosX((ImGui::GetWindowWidth() - logoSize) * 0.5f);
        ImGui::Image(logoTex, ImVec2(logoSize, logoSize));
    }
    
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