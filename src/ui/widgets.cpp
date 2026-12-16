// src/ui/widgets.cpp
#include "pch.h"
#include "ui/widgets.h"

namespace CubeDemo::UI {

bool WrappedButton(const char* label, const ImVec2& size_arg) {
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    if (window->SkipItems) return false;

    ImGuiContext& g = *GImGui;
    const ImGuiStyle& style = g.Style;
    const ImGuiID id = window->GetID(label);
    const ImVec2 pos = window->DC.CursorPos;
    const ImVec2 size = size_arg;
    ImRect bb(pos, ImVec2(pos.x + size.x, pos.y + size.y));

    ImGui::ItemSize(bb, style.FramePadding.y);
    if (!ImGui::ItemAdd(bb, id)) return false;

    // 交互状态（InvisibleButton语义：点击/hover/held）
    bool hovered = false, held = false;
    bool pressed = ImGui::ButtonBehavior(bb, id, &hovered, &held, ImGuiButtonFlags_None);

    // 根据状态选择按钮颜色（自动使用当前PushStyleColor的颜色）
    ImU32 col = ImGui::GetColorU32(
        (held && hovered) ? ImGuiCol_ButtonActive :
        hovered ? ImGuiCol_ButtonHovered : ImGuiCol_Button
    );

    // 键盘导航高亮
    ImGui::RenderNavHighlight(bb, id);
    // 背景（圆角矩形）
    ImGui::RenderFrame(bb.Min, bb.Max, col, true, style.FrameRounding);

    // 文字区域：按钮内缩FramePadding
    const ImVec2 textMin = ImVec2(bb.Min.x + style.FramePadding.x, bb.Min.y + style.FramePadding.y);
    const ImVec2 textMax = ImVec2(bb.Max.x - style.FramePadding.x, bb.Max.y - style.FramePadding.y);
    const float wrapWidth = textMax.x - textMin.x;
    if (wrapWidth <= 0.0f) return pressed;

    // 计算换行后的文字总高度，用于垂直居中
    const float lineHeight = ImGui::GetTextLineHeight();
    // 用WrapText计算行数（临时计算，不绘制）
    const char* textBegin = label;
    const char* textEnd = nullptr; // 以 '\0' 结尾
    float totalHeight = ImGui::CalcTextSize(textBegin, textEnd, true, wrapWidth).y;
    float textY = textMin.y + (textMax.y - textMin.y - totalHeight) * 0.5f;
    if (textY < textMin.y) textY = textMin.y;

    // 水平居中：wrap模式下第一行不一定占满宽度，这里按整体左对齐绘制后由wrap控制；
    // 为让短文字居中，先测量首行宽度；长文字换行时按左对齐更易读。
    float firstLineWidth = ImGui::CalcTextSize(textBegin, textEnd, false, 0.0f).x;
    float textX = textMin.x;
    if (firstLineWidth > 0.0f && firstLineWidth <= wrapWidth) {
        // 单行：水平居中
        textX = textMin.x + (wrapWidth - firstLineWidth) * 0.5f;
    }

    // 绘制自动换行文字。限制裁剪区域为按钮本身，避免换行后的文字
    // 溢出到按钮外部（例如窄面板中的长标签会叠到下一行按钮上）。
    // 注意：bb.Min/bb.Max已经是屏幕绝对坐标（来自window->DC.CursorPos），
    // 不能再叠加window->Pos，否则裁剪区偏移到窗口之外，文字会被全部裁掉。
    ImGui::PushClipRect(bb.Min, bb.Max, true);
    ImGui::RenderTextWrapped(ImVec2(textX, textY), label, nullptr, wrapWidth);
    ImGui::PopClipRect();

    return pressed;
}

} // namespace CubeDemo::UI
