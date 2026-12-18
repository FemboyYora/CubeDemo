// src/managers/ui.cpp
#include "pch.h"
#include "managers/ui_inc.h"
#include "ui/uiscale.h"
#include "ui/settings/window.h"
#include "core/settings.h"
#include "ui/panels/unsaved_dialog.h"
#include "ui/edit/scene.h"
#include "ui/edit/picking.h"

namespace CubeDemo {

int UIMng::s_Theme = 0; // 默认深色

// 初始化UI管理器
void UIMng::Init() {

    /* --------基础工具初始化-------- */
    // 初始化ImGui库
    InitImGui();

    // 配置ImGui的样式（读取持久化主题，默认深色）
    s_Theme = Settings::Data().theme;
    ConfigureImGuiStyle(s_Theme);

    // 加载自定义字体
    FL::LoadFonts();

    /* --------面板初始化-------- */
    using namespace UI;
    // 主菜单初始化
    MainMenuPanel::Init();
}

void UIMng::PanelUpdate() {
    using namespace UI;

    // 编辑模式面板初始化
    EditPanel::Init();
    // 预设库面板初始化
    PresetlibPanel::Init();
}

// 渲染循环，用于在每一帧中更新和渲染UI
void UIMng::RenderLoop(GLFWwindow* window, Camera* camera) {

    using namespace UI;

    // 保存/重置成功提示（Toast，始终绘制）
    ScenePanel::DrawToast();

    // 未保存改动提示（Modal，优先级最高）
    UnsavedDialog::Render();

    // 设置界面是独立 Modal，主菜单与场景中都可打开，故先于主菜单阶段的提前返回渲染
    SettingsWindow::Render();

    if(MainMenuPanel::s_isMainMenuPhase) return;

    if (INPUTS::s_isScenePaused) PausePanel::Render(window);

    if (INPUTS::s_isDebugVsble) {
        ControlPanel::Render(camera); // 控制面板
        DebugPanel::Render(camera);   // 调试面板
    }

    // 编辑模式面板
    if (INPUTS::s_isEditMode) {
        EditPanel::Render(camera);
    }  else if(CMTP::s_FBO_Inited) CMTP::Cleanup();

    // 预设库面板
    if (INPUTS::s_isPresetVsble) PresetlibPanel::Render(camera);
}

// 初始化ImGui库
void UIMng::InitImGui() {
    IMGUI_CHECKVERSION(); // 检查ImGui版本
    ImGui::CreateContext(); // 创建ImGui上下文
    ImGuiIO& io = ImGui::GetIO(); (void)io;

    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    // 初始化ImGui的GLFW后端
    ImGui_ImplGlfw_InitForOpenGL(WINDOW::GetWindow(), true);
    // 初始化ImGui的OpenGL3后端，指定着色器版本
    ImGui_ImplOpenGL3_Init("#version 460"); 
}

// 配置ImGui的样式（theme: 0=深色, 其余=浅色系）
void UIMng::ConfigureImGuiStyle(int theme) {
    const bool light = (theme != 0);

    ImGuiStyle& style = ImGui::GetStyle();
    ImVec4* colors = style.Colors;

    // 背景层级：深色沿用原值；浅色用柔和的浅灰白，保持四层明暗递进
    const ImVec4 bg1 = light ? ImVec4(0.92f, 0.93f, 0.95f, 1.0f) : ImVec4(0.196f, 0.196f, 0.196f, 1.0f);
    const ImVec4 bg2 = light ? ImVec4(0.87f, 0.88f, 0.91f, 1.0f) : ImVec4(0.118f, 0.118f, 0.118f, 1.0f);
    const ImVec4 bg3 = light ? ImVec4(0.96f, 0.97f, 0.99f, 1.0f) : ImVec4(0.176f, 0.176f, 0.176f, 1.0f);
    const ImVec4 bg4 = light ? ImVec4(0.83f, 0.85f, 0.89f, 1.0f) : ImVec4(0.145f, 0.145f, 0.145f, 1.0f);

    // 主色调两种主题一致，浅色下略微加深以保证对比度
    const ImVec4 primary = ImVec4(0.16f, 0.50f, 0.92f, 1.00f);
    const ImVec4 primaryHover = ImVec4(0.26f, 0.59f, 0.98f, 1.00f);

    // 圆角设置（两种主题一致）
    style.FrameRounding = 8.0f;
    style.GrabRounding = 8.0f;
    style.WindowRounding = 12.0f;
    style.PopupRounding = 8.0f;
    style.ChildRounding = 8.0f;
    style.ScrollbarRounding = 8.0f;
    style.TabRounding = 8.0f;

    // 间距和边距（两种主题一致）
    style.WindowPadding = ImVec2(15, 15);
    style.FramePadding = ImVec2(12, 8);
    style.ItemSpacing = ImVec2(15, 12);
    style.ItemInnerSpacing = ImVec2(10, 8);
    style.WindowBorderSize = 0.0f;
    style.FrameBorderSize = 0.0f;

    // 设置颜色
    colors[ImGuiCol_Text] = light ? ImVec4(0.10f, 0.11f, 0.14f, 1.00f) : ImVec4(0.95f, 0.95f, 0.95f, 1.00f);
    colors[ImGuiCol_TextDisabled] = light ? ImVec4(0.45f, 0.47f, 0.52f, 1.00f) : ImVec4(0.50f, 0.50f, 0.50f, 1.00f);
    colors[ImGuiCol_WindowBg] = bg1;
    colors[ImGuiCol_ChildBg] = bg2;
    colors[ImGuiCol_PopupBg] = light ? ImVec4(0.98f, 0.98f, 0.99f, 1.0f) : bg4;
    colors[ImGuiCol_Border] = light ? ImVec4(0.60f, 0.63f, 0.70f, 0.55f) : ImVec4(0.30f, 0.30f, 0.30f, 0.50f);
    colors[ImGuiCol_BorderShadow] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
    colors[ImGuiCol_FrameBg] = light ? ImVec4(1.00f, 1.00f, 1.00f, 0.85f) : bg3;
    colors[ImGuiCol_FrameBgHovered] = light ? ImVec4(0.90f, 0.93f, 0.98f, 1.00f) : ImVec4(0.25f, 0.25f, 0.25f, 0.40f);
    colors[ImGuiCol_FrameBgActive] = light ? ImVec4(0.82f, 0.88f, 0.97f, 1.00f) : ImVec4(0.30f, 0.30f, 0.30f, 0.45f);
    colors[ImGuiCol_TitleBg] = bg3;
    colors[ImGuiCol_TitleBgActive] = bg3;
    colors[ImGuiCol_TitleBgCollapsed] = bg3;
    colors[ImGuiCol_MenuBarBg] = bg3;
    colors[ImGuiCol_ScrollbarBg] = bg4;
    colors[ImGuiCol_ScrollbarGrab] = light ? ImVec4(0.60f, 0.63f, 0.70f, 0.70f) : ImVec4(0.40f, 0.40f, 0.40f, 0.54f);
    colors[ImGuiCol_ScrollbarGrabHovered] = light ? ImVec4(0.50f, 0.54f, 0.62f, 0.80f) : ImVec4(0.45f, 0.45f, 0.45f, 0.54f);
    colors[ImGuiCol_ScrollbarGrabActive] = primary;
    colors[ImGuiCol_CheckMark] = primary;
    colors[ImGuiCol_SliderGrab] = primary;
    colors[ImGuiCol_SliderGrabActive] = primaryHover;

    // 按钮颜色
    colors[ImGuiCol_Button] = light ? ImVec4(0.74f, 0.78f, 0.85f, 1.00f) : ImVec4(0.25f, 0.25f, 0.25f, 0.60f);
    colors[ImGuiCol_ButtonHovered] = light ? ImVec4(0.63f, 0.69f, 0.80f, 1.00f) : ImVec4(0.35f, 0.35f, 0.35f, 0.80f);
    colors[ImGuiCol_ButtonActive] = light ? ImVec4(0.54f, 0.61f, 0.74f, 1.00f) : ImVec4(0.20f, 0.20f, 0.20f, 1.00f);

    colors[ImGuiCol_Header] = light ? ImVec4(0.82f, 0.87f, 0.95f, 0.70f) : ImVec4(0.25f, 0.25f, 0.25f, 0.54f);
    colors[ImGuiCol_HeaderHovered] = light ? ImVec4(0.72f, 0.80f, 0.93f, 0.90f) : ImVec4(0.35f, 0.35f, 0.35f, 0.80f);
    colors[ImGuiCol_HeaderActive] = primary;

    colors[ImGuiCol_Separator] = light ? ImVec4(0.55f, 0.58f, 0.65f, 0.55f) : ImVec4(0.43f, 0.43f, 0.50f, 0.50f);
    colors[ImGuiCol_SeparatorHovered] = primary;
    colors[ImGuiCol_SeparatorActive] = primaryHover;

    colors[ImGuiCol_ResizeGrip] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
    colors[ImGuiCol_ResizeGripHovered] = light ? ImVec4(0.50f, 0.54f, 0.62f, 0.67f) : ImVec4(0.56f, 0.56f, 0.58f, 0.67f);
    colors[ImGuiCol_ResizeGripActive] = primary;

    colors[ImGuiCol_Tab] = light ? ImVec4(0.80f, 0.83f, 0.89f, 0.86f) : ImVec4(0.14f, 0.14f, 0.14f, 0.86f);
    colors[ImGuiCol_TabHovered] = light ? ImVec4(0.72f, 0.78f, 0.90f, 0.90f) : ImVec4(0.25f, 0.25f, 0.25f, 0.80f);
    colors[ImGuiCol_TabSelected] = light ? bg3 : bg3;
    colors[ImGuiCol_TabDimmed] = light ? ImVec4(0.84f, 0.86f, 0.90f, 0.97f) : ImVec4(0.14f, 0.14f, 0.14f, 0.97f);
    colors[ImGuiCol_TabDimmedSelected] = light ? ImVec4(0.78f, 0.82f, 0.89f, 0.60f) : ImVec4(0.20f, 0.20f, 0.20f, 0.60f);

    colors[ImGuiCol_DockingPreview] = primary;
    colors[ImGuiCol_DockingEmptyBg] = bg2;
}

// 切换主题：重新生成样式并更新响应式缩放的基准，避免下一帧被旧基准覆盖
void UIMng::SetTheme(int theme) {
    s_Theme = theme;
    // 先把整个样式重置为ImGui默认（未缩放），避免把上一帧 ScaleAllSizes 的结果
    // 当作新基准造成逐帧累积放大；随后套用主题配色并重新捕获干净基准。
    ImGui::StyleColorsDark();
    ConfigureImGuiStyle(theme);
    UI::UIScale::CaptureBaseStyle();
}

// 获取窗口中心位置
ImVec2 UIMng::GetWindowCenter(GLFWwindow* window) {
    WINDOW::UpdateWinSize(window); // 更新窗口尺寸

    return ImVec2(WINDOW::GetWidth()/2.0f, WINDOW::GetHeight()/2.0f); // 返回窗口中心位置
}

// 分辨率错误渲染
void UIMng::RenderResolutionError() {
    // 获取窗口尺寸
    int width = WINDOW::GetWidth();
    int height = WINDOW::GetHeight();
    
    // 设置全屏黑色背景
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    // 设置文本渲染 (这里使用ImGui作为示例)
    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(ImVec2(width, height));
    ImGui::Begin("Resolution Error", nullptr, 
        ImGuiWindowFlags_NoTitleBar | 
        ImGuiWindowFlags_NoResize | 
        ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_None
    );
    
    // 居中显示错误信息
    ImVec2 textSize = ImGui::CalcTextSize("该应用程序不兼容此分辨率");
    ImVec2 centerPos((width - textSize.x) * 0.5f, (height - textSize.y) * 0.5f);
    
    // 设置红色文本
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.2f, 0.2f, 1.0f));
    ImGui::SetCursorPos(centerPos);
    ImGui::Text("该应用程序不兼容此分辨率");
    
    // 显示推荐分辨率
    ImVec2 subTextSize = ImGui::CalcTextSize("请使用1280x720或更高分辨率");
    ImVec2 subCenterPos((width - subTextSize.x) * 0.5f, centerPos.y + 30);
    
    ImGui::SetCursorPos(subCenterPos);
    ImGui::Text("请使用1280x720或更高分辨率");
    ImGui::PopStyleColor();
    
    // 显示当前分辨率
    string resText = "当前分辨率: " + std::to_string(width) + "x" + std::to_string(height);
    ImVec2 resTextSize = ImGui::CalcTextSize(resText.c_str());
    ImVec2 resPos((width - resTextSize.x) * 0.5f, subCenterPos.y + 30);
    
    ImGui::SetCursorPos(resPos);
    ImGui::Text("%s", resText.c_str());
    
    ImGui::End();
}
}   // namespace CubeDemo