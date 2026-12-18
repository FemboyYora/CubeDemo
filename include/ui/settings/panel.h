// include/ui/settings/panel.h
#pragma once

namespace CubeDemo::UI {
class SettingsWindow;

// 设置内容绘制所需的上下文（尺寸 + 当前选项卡 + 绘制列表）。
// 由 SettingsWindow 提供，SettingPanel 只负责画内容，不关心是谁打开的。
struct SettingsBridge {
    ImVec2 MenuSize;
    int& CurrentTab;
    ImDrawList* draw_list;
};

class SettingPanel {
    friend class SettingsWindow;
    static void Render(SettingsBridge& bridge);
};
} // namespace CubeDemo::UI
