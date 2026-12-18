// src/main/loop.cpp
#include "pch.h"
#include "main/loop.h"
#include "threads/task_queue.h"
#include "managers/ui.h"
#include "ui/screens/loading.h"
#include "ui/main_menu/panel.h"
#include "ui/settings/window.h"
#include "graphics/lod.h"
#include "prefabs/preset_registry.h"
#include "ui/panels/unsaved_dialog.h"

namespace CubeDemo {

// 外部变量声明
extern SceneMng* SCENE_MNG;
extern bool RAY_TRACING_ENABLED, RT_DEBUG;

/* ---------------- 程序主循环 -------------- */

void MainLoop(GLFWwindow* window, Camera* camera) {

    // 调试用：命令行 -testload时自动加载测试场景，绕过GUI交互
    extern bool DEBUG_TEST_LOAD;
    extern string DEBUG_TEST_SCENE;
    if (DEBUG_TEST_LOAD && SCENE_MNG) {
        SCENE_MNG->SwitchTo(DEBUG_TEST_SCENE);
        if (auto* sc = SCENE_MNG->GetCurrentScene()) {
            Prefabs::ClearInstances();
            Prefabs::ResetCameraForScene(sc->GetSceneInfo().resourcePath, Camera::GetCamera());
            Prefabs::LoadSceneState(sc->GetSceneInfo().resourcePath);
        }
        UI::MainMenuPanel::s_isMainMenuPhase = false;
        std::cout << "[TEST] 自动加载测试场景完成: " << DEBUG_TEST_SCENE << std::endl;
    }

    // 开始主循环
    extern unsigned int DEBUG_INFO_LV;
    unsigned int lodReportFrame = 0;
    while (true) {
        // 退出请求：若有未保存改动则撤销关闭并弹窗询问
        if (WINDOW::ShouldClose()) {
            UI::UnsavedDialog::OnWindowCloseRequest();
            if (WINDOW::ShouldClose()) break; // 无改动/已确认，正常退出
        }

        int processed = 0;

        /* 任务处理 */
        TaskQueue::ProcTasks(processed);

        /* 场景加载：逐帧推进状态机（主线程执行GL操作，UI保持响应） */
        UI::LoadingScreen::Tick();

        LODStats::Reset();

        /* 开始帧 */
        begin_frame(camera);

        /* 输入管理 */
        if(!UI::MainMenuPanel::s_isMainMenuPhase) handle_input(window, camera);

        /* 窗口输入设置 */
        handle_window_settings(window);

        // 更新窗口尺寸并检查分辨率
        WINDOW::UpdateWinSize(window);

        /* 渲染判断 */
        rendering_judgment(window, camera);

        /* 结束帧 */
        end_frame_handling(window);

        // 每120帧输出一次LOD分层统计（仅在 -debug2下）
        if (DEBUG_INFO_LV > 1 && ++lodReportFrame % 120 == 0)
            LODStats::Report(DEBUG_INFO_LV);
    }
}

// 渲染内容的判断
void rendering_judgment(GLFWwindow* window, Camera* camera) {

    // 是否处于分辨率不支持的状态
    if (!WINDOW::IsResolutionSupported()) {
        // 渲染分辨率错误的界面
        UIMng::RenderResolutionError();
        return;
    }
    // 场景内切换场景：全屏纯色加载画面（主菜单发起时保留菜单交互，只叠加底部进度条）
    if (UI::LoadingScreen::s_isLoading && !UI::LoadingScreen::s_fromMainMenu) {
        UI::LoadingScreen::RenderFullscreen();
        return;
    }

    // 是否处于主菜单阶段
    if (UI::MainMenuPanel::s_isMainMenuPhase) {
        // 主菜单阶段不经过 UIMng::RenderLoop，需单独渲染未保存提示弹窗
        UI::UnsavedDialog::Render();
        UI::MainMenuPanel::Render();
        UI::LoadingScreen::RenderMainMenuBar();
        // 设置界面是独立 Modal，主菜单阶段也需渲染（帮助菜单可打开它）
        UI::SettingsWindow::Render();
        return;
    }

    /* ------若以上情况都不是，那么正常渲染画面------ */

    /* 渲染UI面板 */
    UIMng::RenderLoop(window, camera);

    /* 模型状态更新 */
    if (!INPUTS::s_isScenePaused) update_models();

    /* 渲染场景 */
    render_scene(window, camera);
}

/* <------------ 渲  染  循  环 ------------> */
void render_scene(GLFWwindow* window, Camera* camera) {
    // GLSL渲染路径
    if(auto* scene = SCENE_MNG->GetCurrentScene()) scene->Render(window, camera);
}

// 模型变换(如旋转)
void update_models() {}

// 输入管理
void handle_input(GLFWwindow* window, Camera* camera) {
    INPUTS::ProcPanelKeys(window);
    INPUTS::ProcCameraKeys(window, camera, TIME::GetDeltaTime());
}
// 开始帧
void begin_frame(Camera* camera) {
    Renderer::BeginFrame();
    TIME::Update();
}

// 结束帧
void end_frame_handling(GLFWwindow* window) {
    Renderer::EndFrame(window);
    glfwPollEvents();
}

// 输入窗口设置
void handle_window_settings(GLFWwindow* window) {
    WINDOW::UpdateWinSize(window);       // 更新窗口尺寸
    WINDOW::FullscreenTrigger(window);   // 全屏
}
}   // Namespace CubeDemo
