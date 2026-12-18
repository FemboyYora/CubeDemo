// src/ui/edit/scene.cpp
#include "pch.h"
#include "ui/widgets.h"
#include "ui/screens/loading.h"
#include "ui/edit/scene.h"
#include "utils/font_defines.h"
#include "loaders/model_initer.h"
#include "prefabs/preset_registry.h"
#include "ui/panels/unsaved_dialog.h"
#include <filesystem>

// 外部变量声明
namespace CubeDemo { extern SceneMng* SCENE_MNG; }

namespace CubeDemo::UI {

namespace fs = std::filesystem;
// Toast 状态（保存/重置成功提示）
static float s_ToastTimer = 0.0f;
static string s_ToastMsg;

void ScenePanel::DrawToast() {
    if (s_ToastTimer <= 0.0f) return;
    const float alpha = std::min(1.0f, s_ToastTimer / 0.5f); // 末尾淡出
    ImGui::SetNextWindowPos(ImVec2(ImGui::GetMainViewport()->GetCenter().x,
                                   ImGui::GetMainViewport()->GetCenter().y - US::S(180.0f)),
                            ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, US::S(20.0f, 12.0f));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.10f, 0.30f, 0.16f, 0.92f * alpha));
    ImGui::Begin("##SceneToast", nullptr,
        ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings);
    ImGui::TextColored(ImVec4(0.55f, 1.0f, 0.65f, alpha), "%s", s_ToastMsg.c_str());
    ImGui::End();
    ImGui::PopStyleColor();
    ImGui::PopStyleVar();
}

static void ShowToast(const string& msg) { s_ToastMsg = msg; s_ToastTimer = 2.5f; }

void ScenePanel::SaveCurrentScene() {
    auto* scene = SCENE_MNG->GetCurrentScene();
    if (!scene) return;
    const string& dir = scene->GetSceneInfo().resourcePath;
    if (Prefabs::SaveSceneState(dir)) {
        std::cout << "保存场景完成: " << scene->GetID() << std::endl;
        ShowToast(L("edit.save_success"));
    }
}

// 每次求值语言键，避免运行时切换语言后标题仍是首次缓存值
static string ResetPopupTitle() { return L("edit.reset_confirm_title"); }

void ScenePanel::ClearCurrentScene() {
    // 只弹确认框，不在这里直接修改场景
    ImGui::OpenPopup(ResetPopupTitle().c_str());
}

// 执行真正重置：删除存档后重新加载当前场景（回到初始状态）
static void DoResetScene() {
    auto* scene = SCENE_MNG ? SCENE_MNG->GetCurrentScene() : nullptr;
    if (!scene) return;
    // 场景管理器以“目录名”为 key，而不是 scene_info.json 里的 id
    const string id = fs::path(scene->GetSceneInfo().resourcePath).filename().string();
    const fs::path dir = scene->GetSceneInfo().resourcePath;
    // 删除 data 下与旧位置的存档
    std::error_code ec;
    fs::remove(dir / "data" / "editor_state.json", ec);
    fs::remove(dir / "editor_state.json", ec);
    // 标记已保存（避免退出弹窗拦截），然后重载场景
    Prefabs::MarkSceneDirty(false);
    LoadingScreen::RequestSwitch(id, false);
    ShowToast(L("edit.reset_success"));
}

void ScenePanel::Render() {
    ImGui::BeginChild(L("edit.tab.scene").c_str(), ImVec2(0, 0), true);
    
    // 场景预览区域
    ScenePreview();
    
    // 场景操作按钮
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    
    // 两个按钮平分一行（原来误写成 /0.4 相当于乘 2.5，导致按钮超宽、清除场景看不见）
    const float buttonWidth = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) / 2.0f;
    
    // 保存场景按钮
    if (WrappedButton((string(ICON_FA_SAVE " ") + L("edit.save_scene")).c_str(), ImVec2(buttonWidth, US::S(50.0f)))) {
        SaveCurrentScene();
    }
    
    // 重置场景按钮（红色警告色）
    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.72f, 0.18f, 0.18f, 0.95f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.85f, 0.23f, 0.23f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.60f, 0.12f, 0.12f, 1.0f));
    if (WrappedButton((string(ICON_FA_TRASH " ") + L("edit.reset_scene")).c_str(), ImVec2(buttonWidth, US::S(50.0f)))) {
        ClearCurrentScene();
    }
    ImGui::PopStyleColor(3);

    // 重置确认弹窗
    ImGui::SetNextWindowSize(ImVec2(US::S(420.0f), 0.0f), ImGuiCond_Always); // 固定宽度、高度自适应
    if (ImGui::BeginPopupModal(ResetPopupTitle().c_str(), nullptr,
            ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings)) {
        ImGui::TextWrapped("%s", L("edit.reset_confirm").c_str());
        ImGui::Spacing();
        const float w = ImGui::GetContentRegionAvail().x;
        if (WrappedButton(L("edit.cancel").c_str(), ImVec2(w, US::S(45.0f)))) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::Spacing();
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.72f, 0.18f, 0.18f, 0.95f));
        if (WrappedButton((string(ICON_FA_TRASH " ") + L("edit.reset_scene")).c_str(), ImVec2(w, US::S(45.0f)))) {
            ImGui::CloseCurrentPopup();
            DoResetScene();
        }
        ImGui::PopStyleColor();
        ImGui::EndPopup();
    }

    // Toast 计时
    if (s_ToastTimer > 0.0f) s_ToastTimer -= ImGui::GetIO().DeltaTime;
    
    // 场景切换
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    
    ImGui::Text(L("edit.switch_scene").c_str());
    
    // 获取所有可用场景
    const auto& allScenes = SCENE_MNG->GetAllScenes();
    auto* currentScene = SCENE_MNG->GetCurrentScene();
    string currentSceneID = currentScene ? currentScene->GetID() : "";
    
    // 为每个场景创建切换按钮
    for (const auto& [sceneID, scene] : allScenes) {
        bool isCurrent = (sceneID == currentSceneID);
        
        if (isCurrent) {
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.26f, 0.59f, 0.98f, 0.8f));
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
        }
        
        // 使用场景名称作为按钮标签
         if (ImGui::Button(scene->GetName().c_str(), ImVec2(0, US::S(50.0f)))) {
            // 非主菜单发起：主循环会显示全屏深色加载画面
            UnsavedDialog::RequestSwitch(sceneID);
        }
        
        if (isCurrent) ImGui::PopStyleColor(2);
        
        // 添加工具提示显示场景ID
        if (ImGui::IsItemHovered()) {
            ImGui::BeginTooltip();
            ImGui::Text("ID: %s", sceneID.c_str());
            ImGui::EndTooltip();
        }
        
        // 在同一行显示，但每行最多显示2个按钮
        if (&scene != &allScenes.begin()->second) {
            ImGui::SameLine();
        }
    }
    
    ImGui::EndChild();
}

void ScenePanel::ScenePreview() {
    // 场景预览标题
    ImGui::Text(L("edit.scene_preview").c_str());
    ImGui::Spacing();
    
    // 预览区域
    const float previewHeight = ImGui::GetContentRegionAvail().y * 0.4f;
    ImVec2 previewSize(ImGui::GetContentRegionAvail().x, previewHeight);
    
    // 创建预览区域
    ImGui::BeginChild("ScenePreview", previewSize, true, ImGuiWindowFlags_NoScrollbar);
    
    // 这里应该是实际的场景预览渲染，暂时用占位符代替
    ImVec2 p_min = ImGui::GetWindowPos();
    ImVec2 p_max = ImVec2(p_min.x + previewSize.x, p_min.y + previewSize.y);
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    draw_list->AddRectFilled(p_min, p_max, IM_COL32(30, 30, 35, 255));
    
    // 网格线
    const float gridSize = US::S(20.0f);
    for (float x = p_min.x; x <= p_max.x; x += gridSize) {
        draw_list->AddLine(ImVec2(x, p_min.y), ImVec2(x, p_max.y), IM_COL32(50, 50, 55, 255));
    }
    for (float y = p_min.y; y <= p_max.y; y += gridSize) {
        draw_list->AddLine(ImVec2(p_min.x, y), ImVec2(p_max.x, y), IM_COL32(50, 50, 55, 255));
    }
    
    // 场景名称居中显示
    const char* sceneName = SCENE_MNG->GetCurrentScene()->GetName().c_str();
    ImVec2 textSize = ImGui::CalcTextSize(sceneName);
    ImVec2 textPos = ImVec2((p_min.x + p_max.x - textSize.x) * 0.5f, (p_min.y + p_max.y - textSize.y) * 0.5f);
    draw_list->AddText(textPos, IM_COL32(200, 200, 200, 255), sceneName);
    
    ImGui::EndChild();
}
}   // namespace UI
