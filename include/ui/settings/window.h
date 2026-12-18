// include/ui/settings/window.h
#pragma once

namespace CubeDemo::UI {

// 独立的设置界面（Modal 窗口）。
// 可从暂停菜单或主菜单打开，二者共用同一实例与状态。
class SettingsWindow {
public:
    // 请求打开设置界面（下一帧弹出）
    static void Open();
    // 关闭
    static void Close();
    // 是否正在显示
    static bool IsOpen();

    // 每帧调用（在主 UI 渲染阶段）。内部自管理 Modal 的打开/关闭。
    static void Render();

private:
    static void DrawBackground(ImVec2 p_min, ImVec2 p_max, float rounding);
    static void DrawHeader();
    static void DrawBottomBar(GLFWwindow* window);

    inline static bool s_OpenRequested = false;
    inline static bool s_IsShowing = false;
    inline static int s_CurrentTab = 0;
    inline static ImVec2 m_WindowSize = ImVec2(0, 0);
};

} // namespace CubeDemo::UI
