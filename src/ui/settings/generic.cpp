// src/ui/settings/generic.cpp
#include "pch.h"
#include "ui/settings/generic.h"
#include "resources/lang.h"

namespace CubeDemo::UI {

// 当前选中的语言索引（由Lang::Current() 推断）
static int s_SelectedLanguage = 0;
static bool s_LangIndexInited = false;
// 主题界面选项
static int s_SelectedTheme = 0; // 默认深色主题

void GenericSettings::Render() {
    ImGui::TextColored(ImVec4(0.26f, 0.59f, 0.98f, 1.0f), L("settings.generic.title").c_str());
    ImGui::Separator();

    // 语言设置
    ImGui::Text(L("settings.generic.language").c_str());
    ImGui::SetNextItemWidth(US::S(240.0f));

    // 首次渲染时根据当前语言代码初始化下拉索引
    if (!s_LangIndexInited) {
        const auto& langs = Lang::Available();
        for (int i = 0; i < static_cast<int>(langs.size()); ++i) {
            if (Lang::Current() == langs[i].code) { s_SelectedLanguage = i; break; }
        }
        s_LangIndexInited = true;
    }

    // 语言选项显示名（从Lang::Available() 获取，保证当前语言下正确显示）
    const auto& langs = Lang::Available();
    std::vector<const char*> langNames;
    for (const auto& info : langs) langNames.push_back(info.displayName);

    if (ImGui::Combo("##Language", &s_SelectedLanguage, langNames.data(), static_cast<int>(langNames.size()))) {
        // 切换语言：加载对应 .lang文件，全部文本即时刷新
        Lang::Load(langs[s_SelectedLanguage].code);
    }

    ImGui::Dummy(US::S(0.0f, 20.0f));

    // 主题模式
    ImGui::Text(L("settings.generic.theme").c_str());
    const char* themeOptions[] = {
        L("settings.generic.theme_0").c_str(),
        L("settings.generic.theme_1").c_str(),
        L("settings.generic.theme_2").c_str()
    };
    ImGui::SetNextItemWidth(US::S(240.0f));
    ImGui::Combo("##Theme", &s_SelectedTheme, themeOptions, IM_ARRAYSIZE(themeOptions));
}
} // namespace CubeDemo::UI
