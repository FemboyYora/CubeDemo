// src/ui/panels/unsaved_dialog.cpp
#include "pch.h"
#include "ui/panels/unsaved_dialog.h"
#include "ui/screens/loading.h"
#include "ui/main_menu/panel.h"
#include "prefabs/preset_registry.h"
#include "managers/scene.h"
#include "core/window.h"
#include "core/inputs.h"
#include "ui/widgets.h"

namespace CubeDemo {
    extern Managers::SceneMng* SCENE_MNG;
}

namespace CubeDemo::UI {

namespace UnsavedDialog {
static Action s_Action = Action::None;
static std::string s_SceneID;
static bool s_FromMainMenu = false;
static bool s_Pending = false;   // 有请求，等待在ImGui帧内打开popup
static bool s_Opened = false;    // popup已打开（避免重复OpenPopup）

bool IsOpen() { return s_Pending || s_Opened; }

// 弹窗标题（同时作为ImGui popup ID），走语言键
// 每次求值语言键，避免运行时切换语言后标题仍是首次缓存值
static string Title() { return L("dialog.unsaved_title"); }

static void Open(Action action, const std::string& sceneID) {
    s_Action = action;
    s_SceneID = sceneID;
    s_Pending = true;
    s_Opened = false;
    // 不在这里调用ImGui::OpenPopup：调用点可能不在ImGui帧内
    // （例如主循环的窗口关闭检测），会导致popup关联错误窗口、永远打不开并卡住输入。
    // 统一在Render()的帧内打开。
}

static void Close() {
    s_Action = Action::None;
    s_SceneID.clear();
    s_Pending = false;
    s_Opened = false;
}

// discardChanges=true表示用户选“否”（放弃更改），清除dirty避免退出/切换被再次拦截
static void ExecuteAction(bool discardChanges = false) {
    const Action action = s_Action;
    const string sceneID = s_SceneID;
    const bool fromMenu = s_FromMainMenu;
    Close(); // 先清状态，避免后续操作被残留modal阻塞
    if (discardChanges) Prefabs::MarkSceneDirty(false);
    switch (action) {
        case Action::Quit:
            glfwSetWindowShouldClose(WINDOW::GetWindow(), true);
            break;
        case Action::SwitchScene:
            if (!sceneID.empty()) LoadingScreen::RequestSwitch(sceneID, fromMenu);
            break;
        case Action::BackToMenu:
            INPUTS::s_isScenePaused = false;
            INPUTS::s_isEditMode = false;
            INPUTS::s_isPresetVsble = false;
            MainMenuPanel::s_isMainMenuPhase = true;
            glfwSetInputMode(WINDOW::GetWindow(), GLFW_CURSOR, GLFW_CURSOR_NORMAL);
            break;
        default: break;
    }
}

void RequestQuit() {
    if (Prefabs::IsSceneDirty()) Open(Action::Quit, "");
    else glfwSetWindowShouldClose(WINDOW::GetWindow(), true);
}

void RequestSwitch(const std::string& sceneID, bool fromMainMenu) {
    s_FromMainMenu = fromMainMenu;
    if (Prefabs::IsSceneDirty()) Open(Action::SwitchScene, sceneID);
    else LoadingScreen::RequestSwitch(sceneID, fromMainMenu);
}

void RequestBackToMenu() {
    if (Prefabs::IsSceneDirty()) Open(Action::BackToMenu, "");
    else {
        INPUTS::s_isScenePaused = false;
        INPUTS::s_isEditMode = false;
        INPUTS::s_isPresetVsble = false;
        MainMenuPanel::s_isMainMenuPhase = true;
        glfwSetInputMode(WINDOW::GetWindow(), GLFW_CURSOR, GLFW_CURSOR_NORMAL);
    }
}

void OnWindowCloseRequest() {
    if (!Prefabs::IsSceneDirty() || s_Pending) return;
    glfwSetWindowShouldClose(WINDOW::GetWindow(), false);
    Open(Action::Quit, "");
}

void Render() {
    // 在ImGui帧内打开popup（关键：避免帧外OpenPopup导致modal卡死）
    if (s_Pending && !s_Opened) {
        ImGui::OpenPopup(Title().c_str());
        s_Opened = true;
    }
    if (!s_Opened) return;

    ImGui::SetNextWindowSize(ImVec2(US::S(520.0f), US::S(240.0f)), ImGuiCond_Always);
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    // p_open传NULL：关闭状态完全由我们自己管理
    if (!ImGui::BeginPopupModal(Title().c_str(), NULL,
            ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove)) {
        return;
    }

    ImGui::Text("%s", L("dialog.unsaved_msg").c_str());
    ImGui::Spacing();
    ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f),
                       "%s", L("dialog.unsaved_warn").c_str());
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    const float btnW = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x * 2) / 3.0f;
    const ImVec2 btnSize(btnW, US::S(50.0f));

    if (WrappedButton(L("dialog.yes").c_str(), btnSize)) {
        auto* scene = SCENE_MNG ? SCENE_MNG->GetCurrentScene() : nullptr;
        if (scene) Prefabs::SaveSceneState(scene->GetSceneInfo().resourcePath);
        ImGui::CloseCurrentPopup();
        ExecuteAction();
    }
    ImGui::SameLine();
    if (WrappedButton(L("dialog.no").c_str(), btnSize)) {
        ImGui::CloseCurrentPopup();
        ExecuteAction(true); // 用户明确放弃更改，清除dirty
    }
    ImGui::SameLine();
    if (WrappedButton(L("dialog.cancel").c_str(), btnSize)) {
        ImGui::CloseCurrentPopup();
        Close();
    }

    ImGui::EndPopup();
}

} // namespace UnsavedDialog
} // namespace CubeDemo::UI
