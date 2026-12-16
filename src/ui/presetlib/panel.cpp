// src/ui/presetlib/panel.cpp
#include "pch.h"
#include "ui/presetlib/_all.h"

namespace CubeDemo::UI {

// 预设库面板初始化（单例模式）
void PresetlibPanel::Init() {
    m_inited = true; // 标记面板已初始化
}

// 预设库主渲染函数（核心UI逻辑）
void PresetlibPanel::Render(Camera* camera) {
    // 窗口初始化设置（仅首次显示时生效）
    ImGui::SetNextWindowSize(US::S(1580.0f, 1020.0f), ImGuiCond_FirstUseEver);

    // 样式预设（响应式缩放）
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, US::S(15.0f, 15.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, US::S(15.0f, 12.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, US::S(12.0f, 8.0f));
    
    // 开始窗口（带菜单栏和固定大小）
    if (!ImGui::Begin(L("preset.title").c_str(), nullptr, 
        ImGuiWindowFlags_MenuBar |
        ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoSavedSettings
    )) {
        ImGui::End();
        ImGui::PopStyleVar(3); // 恢复之前保存的样式
        return;
    }
    
    // 绘制顶部菜单栏
    DrawMenuBar();
    
    // 布局系统：分割为2列.
    // 第1列: 左侧面板区域——预设列表(占35%宽度);
    // 第2列: 右侧面板区域——预设参数面板(宽度自适应);
    ImGui::Columns(2, "PresetColumns", true);
    ImGui::SetColumnWidth(0, ImGui::GetWindowWidth() * 0.35f);
    
    // 预设列表样式（深色背景 #1e1e1e）
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.118f, 0.118f, 0.118f, 1.0f));

    // 预设列表
    PresetlistArea::Render();

    ImGui::PopStyleColor();
    ImGui::NextColumn(); // 切换到右侧列
    
    // 预设参数面板样式（稍亮背景 #252525）
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.145f, 0.145f, 0.145f, 1.0f));

    // 预设参数面板
    ParalistArea::Render();
    ImGui::PopStyleColor();
    
    // 恢复单列布局
    ImGui::Columns(1);
    ImGui::End();
    ImGui::PopStyleVar(3); // 恢复之前保存的样式
}
 
// 顶部菜单栏绘制（文件/编辑/视图菜单）
void PresetlibPanel::DrawMenuBar() {
    if (!ImGui::BeginMenuBar()) return;
    
    // 文件菜单（带快捷键提示）
    if (ImGui::BeginMenu(L("preset.menu.file").c_str())) {
        if (ImGui::MenuItem(L("preset.menu.save").c_str(), "Ctrl+S")) {}      // 保存功能占位
        if (ImGui::MenuItem(L("preset.menu.load").c_str(), "Ctrl+O")) {}      // 加载功能占位
        ImGui::EndMenu();
    }
    
    // 编辑菜单
    if (ImGui::BeginMenu(L("preset.menu.edit").c_str())) {
        if (ImGui::MenuItem(L("preset.menu.new").c_str(), "Ctrl+N")) {}      // 新建功能占位
        if (ImGui::MenuItem(L("preset.menu.duplicate").c_str(), "Ctrl+C")) {}      // 复制功能占位
        if (ImGui::MenuItem(L("preset.menu.delete").c_str(), "Del")) {}         // 删除功能占位
        ImGui::EndMenu();
    }
    
    // 视图菜单（切换显示模式）
    if (ImGui::BeginMenu(L("preset.menu.view").c_str())) {
        ImGui::MenuItem(L("preset.menu.big_icon").c_str(), nullptr, L("preset.menu.big_icon").c_str());   // 视图模式切换占位
        ImGui::MenuItem(L("preset.menu.show_desc").c_str(), nullptr, L("preset.menu.show_desc").c_str());   // 描述显示切换占位
        ImGui::EndMenu();
    }
    ImGui::EndMenuBar();
}
} // namespace CubeDemo::UI
