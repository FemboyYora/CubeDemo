// src/ui/settings/generic.cpp
#include "pch.h"
#include "ui/settings/generic.h"
#include "resources/lang.h"
#include "managers/ui.h"
#include "core/settings.h"

namespace CubeDemo::UI {

// 当前选中的语言索引（由Lang::Current()推断）
static int s_SelectedLanguage = 0;
static bool s_LangIndexInited = false;
// 主题选项直接绑定到 Settings::Data().theme：即时生效，且随"恢复默认"自动刷新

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

    // 语言选项显示名（从Lang::Available() 动态扫描得到，显示各语言文件中的language值）
    const auto& langs = Lang::Available();
    std::vector<const char*> langNames;
    for (const auto& info : langs) langNames.push_back(info.displayName.c_str());

    if (langs.empty()) {
        ImGui::TextDisabled("(no language files)");
    } else if (ImGui::Combo("##Language", &s_SelectedLanguage, langNames.data(), static_cast<int>(langNames.size()))) {
        // 切换语言：加载对应.lang文件，全部文本即时刷新，并持久化到设置
        const string& code = langs[s_SelectedLanguage].code;
        Lang::Load(code);
        Settings::Data().language = code;
        Settings::Save();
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
    int& selectedTheme = Settings::Data().theme;
    if (ImGui::Combo("##Theme", &selectedTheme, themeOptions, IM_ARRAYSIZE(themeOptions))) {
        UIMng::SetTheme(selectedTheme); // 即时生效；落盘由"应用设置"统一处理
    }
}
} // namespace CubeDemo::UI
