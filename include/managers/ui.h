// include/managers/ui.h
#pragma once
#include "managers/fwd.h"

namespace CubeDemo {
class UIMng {
public:
    static void Init();
    static void RenderLoop(GLFWwindow* window, Camera* camera);    // 放进渲染循环的主函数
    static ImVec2 GetWindowCenter(GLFWwindow* window);
    static void PanelUpdate();
    // 添加分辨率错误渲染方法
    static void RenderResolutionError();

    // 主题：0=深色(默认) 1=浅色 2=浅色(Skyhelp风格，暂用浅色配色)
    static void SetTheme(int theme);
    static int GetTheme() { return s_Theme; }
    static bool IsLightTheme() { return s_Theme != 0; }

private:
    static void InitImGui();
    static void ConfigureImGuiStyle(int theme);
    static int s_Theme;
};
}   // namespace CubeDemo
