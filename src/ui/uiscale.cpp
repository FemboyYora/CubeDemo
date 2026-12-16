// src/ui/uiscale.cpp
#include "pch.h"
#include "ui/uiscale.h"
#include "core/settings.h"

namespace CubeDemo::UI {

float UIScale::s_Scale = 1.0f;
ImGuiStyle UIScale::s_BaseStyle;
bool UIScale::s_BaseCaptured = false;

float UIScale::Scale() {
    return s_Scale;
}

float UIScale::S(float px) {
    return px * s_Scale;
}

ImVec2 UIScale::S(float x, float y) {
    return ImVec2(x * s_Scale, y * s_Scale);
}

ImVec2 UIScale::S(const ImVec2& v) {
    return ImVec2(v.x * s_Scale, v.y * s_Scale);
}

void UIScale::CaptureBaseStyle() {
    s_BaseStyle = ImGui::GetStyle();
    s_BaseCaptured = true;
}

void UIScale::BeginFrame() {
    // 根据当前窗口尺寸计算等比缩放（取宽高较小比例，保证完整可见）
    float w = static_cast<float>(WINDOW::GetWidth());
    float h = static_cast<float>(WINDOW::GetHeight());
    if (w > 0.0f && h > 0.0f) {
        float sx = w / BASE_WIDTH;
        float sy = h / BASE_HEIGHT;
        s_Scale = std::min(sx, sy);
        if (s_Scale <= 0.0f) s_Scale = 1.0f;
    }

    ImGuiIO& io = ImGui::GetIO();

    // 字体缩放 = 响应式缩放 × HUD档位（档位2为1.0）
    int hudSize = Settings::Data().hudSize;
    io.FontGlobalScale = s_Scale * (hudSize / 2.5f);

    // 全局样式缩放：先还原到基准样式，再整体缩放，避免逐帧累积
    if (!s_BaseCaptured) {
        CaptureBaseStyle();
    }
    ImGui::GetStyle() = s_BaseStyle;
    ImGui::GetStyle().ScaleAllSizes(s_Scale);
}

} // namespace CubeDemo::UI
