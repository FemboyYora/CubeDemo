// include/ui/panels/pause.h
#pragma once

namespace CubeDemo::UI {
class PausePanel {
    // 菜单尺寸
    inline static ImVec2 m_MenuSize = ImVec2(0, 0);

    static void DrawBackground(ImVec2 p_min, ImVec2 p_max, float rounding);
    static void DrawHeader();
    static void DrawMenuButtons(GLFWwindow* window);
    static void DrawFooter();

public:
    static void Init();
    static void Render(GLFWwindow* window);
};

} // namespace CubeDemo::UI
