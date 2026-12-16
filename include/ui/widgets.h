// include/ui/widgets.h
#pragma once

namespace CubeDemo::UI {

// 支持文字自动换行的按钮：当文字超出按钮宽度时折行到下一行。
// 保留ImGui按钮的交互（hover/active/点击）与当前PushStyleColor的配色。
// 返回是否被点击。
bool WrappedButton(const char* label, const ImVec2& size);

} // namespace CubeDemo::UI
