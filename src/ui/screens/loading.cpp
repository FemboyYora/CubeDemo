// src/ui/screens/loading.cpp
#include "pch.h"
#include "ui/screens/loading.h"
#include "ui/main_menu/panel.h"
#include "managers/scene.h"
#include "loaders/model_initer.h"
#include "loaders/font.h"
#include "utils/font_defines.h"
#include "core/inputs.h"
#include "core/window.h"
#include "prefabs/preset_registry.h"

namespace CubeDemo { extern Managers::SceneMng* SCENE_MNG; }

namespace CubeDemo::UI {

void LoadingScreen::Init() {
    if (s_Inited) return;

    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = ImVec2(
        static_cast<float>(WINDOW::GetWidth()),
        static_cast<float>(WINDOW::GetHeight())
    );
    io.IniFilename = nullptr;
    s_Inited = true;
}

void LoadingScreen::Cleanup() {
    s_Inited = false;
    s_isLoading = false;
    s_phase = Phase::Idle;
}

// 只登记请求，不执行任何加载工作。真正的工作在Tick里逐帧推进，
// 这样当前帧的UI能正常结束，窗口不会进入“未响应”。
void LoadingScreen::RequestSwitch(const string& sceneID, bool fromMainMenu) {
    if (s_isLoading) return; // 加载中再次点击一律忽略
    s_targetSceneID = sceneID;
    s_fromMainMenu = fromMainMenu;
    s_progress = 0.0f;
    s_isLoading = true;
    s_phase = Phase::Prepare;
}

void LoadingScreen::Abort() {
    MIL::AbortLoad();
    s_isLoading = false;
    s_phase = Phase::Idle;
}

void LoadingScreen::Tick() {
    if (!s_isLoading) return;

    try {
        switch (s_phase) {
        case Phase::Prepare: {
            if (!SCENE_MNG->PrepareScene(s_targetSceneID)) {
                Abort();
                return;
            }
            MIL::BeginLoad();
            s_phase = Phase::Loading;
            break;
        }
        case Phase::Loading: {
            const bool done = MIL::TickLoad();
            // 进度条只允许前进；收尾阶段（光源/面板）占最后5%
            s_progress = std::max(s_progress, MIL::GetLoadProgress());
            if (done) {
                s_progress = std::max(s_progress, 0.95f);
                s_phase = Phase::Finalize;
            }
            break;
        }
        case Phase::Finalize: {
            MIL::EndLoad();
            // 恢复场景编辑状态（模型变换 + 预制体实例）
            if (auto* scene = SCENE_MNG->GetCurrentScene()) {
                Prefabs::ClearInstances();
                Prefabs::ResetCameraForScene(scene->GetSceneInfo().resourcePath, Camera::GetCamera());
                Prefabs::LoadSceneState(scene->GetSceneInfo().resourcePath);
            }
            s_progress = 1.0f;
            // 主菜单发起的加载，直到完成才切到场景；期间菜单全程可交互
            if (s_fromMainMenu) {
                MainMenuPanel::s_isMainMenuPhase = false;
            } else if (INPUTS::s_isEditMode) {
                // 场景内切换（如编辑面板的“切换场景”）成功后，自动关闭编辑面板并恢复鼠标锁定
                INPUTS::s_isEditMode = false;
                glfwSetInputMode(WINDOW::GetWindow(), GLFW_CURSOR, GLFW_CURSOR_DISABLED);
            }
            s_isLoading = false;
            s_phase = Phase::Idle;
            break;
        }
        case Phase::Idle:
            break;
        }
    } catch (const std::exception& e) {
        std::cerr << "[LoadingScreen] 场景加载失败: " << e.what() << std::endl;
        Abort();
    }
}

namespace {
constexpr ImGuiWindowFlags kOverlayFlags =
    ImGuiWindowFlags_NoTitleBar |
    ImGuiWindowFlags_NoResize |
    ImGuiWindowFlags_NoMove |
    ImGuiWindowFlags_NoScrollbar |
    ImGuiWindowFlags_NoScrollWithMouse |
    ImGuiWindowFlags_NoCollapse |
    ImGuiWindowFlags_NoBackground |
    ImGuiWindowFlags_NoSavedSettings |
    ImGuiWindowFlags_NoFocusOnAppearing |
    ImGuiWindowFlags_NoInputs |
    ImGuiWindowFlags_NoNav;

string PercentageOverlay(float progress) {
    return std::to_string(static_cast<int>(std::clamp(progress, 0.0f, 1.0f) * 100.0f)) + "%";
}
} // namespace

// 场景内切换：整屏纯深色 + 正中央“加载中”与进度条
void LoadingScreen::RenderFullscreen() {
    ImGuiIO& io = ImGui::GetIO();
    ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
    ImGui::SetNextWindowSize(io.DisplaySize);

    if (ImGui::Begin("##SceneLoadingScreen", nullptr, kOverlayFlags)) {
        // glClear已铺深色背景，这里再画一层保证是纯色（不受旧场景残留影响）
        ImGui::GetWindowDrawList()->AddRectFilled(
            ImVec2(0.0f, 0.0f), io.DisplaySize, ImColor(0.08f, 0.08f, 0.09f, 1.0f));

        const ImVec2 center = ImGui::GetMainViewport()->GetCenter();

        const string label = string(ICON_FA_COGS " ") + L("menu.loading")
            + " (" + PercentageOverlay(s_progress) + ")";
        const ImVec2 textSize = ImGui::CalcTextSize(label.c_str());
        const float barWidth = std::min(io.DisplaySize.x * 0.38f, US::S(520.0f));
        const float barHeight = US::S(16.0f);
        const float totalHeight = textSize.y + US::S(24.0f) + barHeight;

        ImGui::SetCursorPos(ImVec2(
            center.x - textSize.x * 0.5f,
            center.y - totalHeight * 0.5f));
        // 加载遮罩背景恒为深色，文字不能跟随主题色（浅色主题下ImGuiCol_Text是近黑色，会陷进深色背景看不见），这里固定用白色
        ImGui::TextColored(ImVec4(1.0f, 1.0f, 1.0f, 1.0f), "%s", label.c_str());

        ImGui::SetCursorPos(ImVec2(
            center.x - barWidth * 0.5f,
            center.y - totalHeight * 0.5f + textSize.y + US::S(24.0f)));

        ImGui::ProgressBar(std::clamp(s_progress, 0.0f, 1.0f),
            ImVec2(barWidth, barHeight), "");
    }
    ImGui::End();
}

// 主菜单加载：屏幕底部叠加一条进度条，不拦截鼠标（按钮/卡片依然可点）
void LoadingScreen::RenderMainMenuBar() {
    if (!s_isLoading || !s_fromMainMenu) return;

    ImGuiIO& io = ImGui::GetIO();
    const float barHeight = US::S(96.0f);
    ImGui::SetNextWindowPos(ImVec2(0.0f, io.DisplaySize.y - barHeight));
    ImGui::SetNextWindowSize(ImVec2(io.DisplaySize.x, barHeight));

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,
        ImVec2(US::S(48.0f), US::S(14.0f)));
    if (ImGui::Begin("##MainMenuLoadingBar", nullptr, kOverlayFlags)) {
        const ImVec2 p0 = ImGui::GetWindowPos();
        const ImVec2 p1 = ImVec2(p0.x + io.DisplaySize.x, p0.y + barHeight);
        ImDrawList* drawList = ImGui::GetWindowDrawList();
        drawList->AddRectFilled(p0, p1, ImColor(0.06f, 0.06f, 0.07f, 0.96f));
        drawList->AddLine(ImVec2(p0.x, p0.y), ImVec2(p1.x, p0.y),
            ImColor(0.26f, 0.59f, 0.98f, 0.85f), US::S(2.0f));

        const string label = string(ICON_FA_COGS " ") + L("menu.loading")
            + " (" + PercentageOverlay(s_progress) + ")";
        ImGui::TextColored(ImVec4(0.65f, 0.82f, 1.0f, 1.0f), "%s", label.c_str());
        ImGui::SameLine();
        ImGui::TextColored(ImVec4(0.60f, 0.60f, 0.64f, 1.0f),
            "%s", L("menu.loading_tip").c_str());

        ImGui::ProgressBar(std::clamp(s_progress, 0.0f, 1.0f),
            ImVec2(-1.0f, US::S(16.0f)), "");
    }
    ImGui::End();
    ImGui::PopStyleVar();
}

void LoadingScreen::Render(bool /*async_mode*/) {
    RenderFullscreen();
}
} // namespace CubeDemo::UI
