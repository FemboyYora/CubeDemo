// include/core/inputs.h
#pragma once

namespace CubeDemo {
class INPUTS {
    // 状态管理结构体
    struct MouseState {
        double lastX, lastY, savedX, savedY;
        bool firstMove, isVsble;

        MouseState(): 
        lastX(0.0), lastY(0.0),
        savedX(0.0), savedY(0.0),
        firstMove(true),
        isVsble(false) {}
    };

    // 静态私有成员
    inline static MouseState m_Mouse;
    inline static float m_LastToggleTime = 0.0f;
    inline static bool m_AltPressed{false}, m_needCameraReset{false};

    static std::unordered_map<int, std::function<void()>> s_PanelkeyMap;
    static std::unordered_map<int, std::function<void(Camera* camera, float velocity)>> s_CamerakeyMap;
    static std::unordered_map<int, bool> s_KeyState;

    static constexpr float TOGGLE_CD = 0.3f;
    static constexpr float ESC_CD = 0.1f;

    static void UpdateCursorMode(GLFWwindow* window);
    static bool isOpeningPanel();
    
public:
        // 公有状态
    inline static bool 
        s_isPresetVsble = false, 
        s_isScenePaused = false,
        s_isDebugVsble = false,
        s_isEditMode = false;

    // 核心方法
    static void ProcPanelKeys(GLFWwindow* window);
    static void ProcCameraKeys(GLFWwindow* window, Camera* camera, float deltaTime);
    static void SetPaused(GLFWwindow* window, bool paused);

    // 用当前Settings中的按键绑定重建映射表（换绑后调用）
    static void RebuildKeyMappings();

    // 按键换绑状态（供控制设置界面使用）
    inline static bool s_IsListeningBind = false;
    inline static BindAction s_ListenTarget = BindAction::MoveForward;
    // UI 模态窗（设置界面）打开时屏蔽全局面板/ESC 快捷键，避免冲突
    inline static bool s_UiModalOpen = false;
    // ESC 已被“取消按键监听”消费，本帧不再用于关闭设置窗口
    inline static bool s_EscConsumedByBind = false;

    // 回调函数
    static void MouseCallback(double xpos, double ypos);
    static void ScrollCallback(double yoffset);
};
} // namespace CubeDemo
