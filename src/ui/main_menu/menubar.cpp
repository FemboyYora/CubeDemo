// include/ui/main_menu/menubar.h
#include "pch.h"
#include "ui/panels/unsaved_dialog.h"
#include "ui/main_menu/menubar.h"
#include "ui/settings/window.h"
#include "utils/font_defines.h"

namespace CubeDemo::UI::MainMenu {

void Menubar::Render() {

    // 增加菜单栏高度
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, US::S(15.0f, 8.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, US::S(20.0f, 8.0f));
    
    if (ImGui::BeginMainMenuBar()) {
        // 菜单栏高度补偿
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + US::S(5.0f));
        
        if (ImGui::BeginMenu(L("menu.file").c_str())) {
            ImGui::MenuItem(L("menu.new_scene").c_str(), nullptr, nullptr, false);
            ImGui::MenuItem(L("menu.open_scene").c_str(), nullptr, nullptr, false);
            ImGui::Separator();
            ImGui::MenuItem(L("menu.new_save").c_str(), nullptr, nullptr, false);
            ImGui::MenuItem(L("menu.open_save").c_str(), nullptr, nullptr, false);
            ImGui::Separator();
            if (ImGui::MenuItem(L("menu.exit").c_str(), "Alt+F4")) {
                UnsavedDialog::RequestQuit();
            }
            ImGui::EndMenu();
        }
        // 右侧菜单
        ImGui::SetCursorPosX(ImGui::GetWindowWidth() - US::S(200.0f));
        if (ImGui::BeginMenu(L("menu.help").c_str())) {
            if (ImGui::MenuItem((string(ICON_FA_GEAR " ") + L("menu.settings")).c_str())) {
                SettingsWindow::Open();
            }
            ImGui::Separator();
            if (ImGui::MenuItem(L("menu.about").c_str())) {
                // 打开关于窗口
            }
            ImGui::EndMenu();
        }
        ImGui::EndMainMenuBar();
    }
    ImGui::PopStyleVar(2);
}
}   // namespace CubeDemo::UI::MainMenu
