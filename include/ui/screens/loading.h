// include/ui/screens/loading.h
#pragma once

namespace CubeDemo::UI {
class LoadingScreen {
public:
    inline static bool s_Inited = false;
    // 是否正在加载（UI各处读取）
    inline static bool s_isLoading = false;
    // 本次加载是否由主菜单发起：true时主菜单保持可交互，只显示底部进度条；
    // false时（场景内切换）显示全屏纯色加载画面。
    inline static bool s_fromMainMenu = false;
    inline static string s_targetSceneID;
    inline static float s_progress = 0.0f;

    enum class Phase { Idle, Prepare, Loading, Finalize };
    inline static Phase s_phase = Phase::Idle;

    static void Init();
    static void Cleanup();

    // 发起场景切换：只记录请求、立即返回，真正加载由Tick在主循环逐帧推进。
    static void RequestSwitch(const string& sceneID, bool fromMainMenu);
    // 主循环每帧调用，推进加载状态机（必须在主线程）
    static void Tick();
    // 强制终止（窗口关闭等）
    static void Abort();

    static bool IsLoading() { return s_isLoading; }
    static float GetProgress() { return s_progress; }

    // 场景内切换时的全屏深色加载画面（居中文字 + 进度条）
    static void RenderFullscreen();
    // 主菜单加载时在底部叠加的进度条（不拦截输入）
    static void RenderMainMenuBar();

    // 兼容旧调用
    static void Render(bool async_mode);
};
} // namespace CubeDemo::UI
