// include/ui/uiscale.h
#pragma once

namespace CubeDemo::UI {

// 全局UI响应式缩放中枢。
// 以1920x1080为设计基准，按当前窗口尺寸等比缩放。
// 用法：
//   - 每帧BeginFrame调用UIScale::BeginFrame() 同步字体与ImGui全局样式；
//   - 界面中写死的像素值用UIScale::S(px) 包裹。
class UIScale {
public:
    // 设计基准分辨率
    static constexpr float BASE_WIDTH = 1920.0f;
    static constexpr float BASE_HEIGHT = 1080.0f;

    // 当前缩放系数（随窗口尺寸变化）
    static float Scale();

    // 像素值换算：设计像素 -> 当前像素
    static float S(float px);
    static ImVec2 S(float x, float y);
    static ImVec2 S(const ImVec2& v);

    // 每帧调用（ImGui::NewFrame之前）：同步字体缩放与全局样式
    static void BeginFrame();

    // 重新捕获ImGui基准样式（配置样式后调用一次）
    static void CaptureBaseStyle();

private:
    static float s_Scale;
    static ImGuiStyle s_BaseStyle;
    static bool s_BaseCaptured;
};

} // namespace CubeDemo::UI

// 简写别名，方便在各UI文件中使用
namespace CubeDemo::UI { using US = UIScale; }
