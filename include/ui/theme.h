// include/ui/theme.h
#pragma once
#include "managers/ui.h"

namespace CubeDemo::UI {

// 主题调色板：把散落在各 UI 文件里的硬编码颜色集中管理。
// 每个语义色根据当前主题（UIMng::IsLightTheme()）返回深色或浅色版本。
// 用法：Theme::Text() / Theme::CardBg() 等，返回 ImVec4；需要 ImU32 时用 ImColor(Theme::X())。
namespace Theme {

inline bool Light() { return UIMng::IsLightTheme(); }

// -------- 文字 --------
inline ImVec4 Text()        { return Light() ? ImVec4(0.10f, 0.11f, 0.14f, 1.00f) : ImVec4(0.95f, 0.96f, 0.98f, 1.00f); }
inline ImVec4 TextMuted()   { return Light() ? ImVec4(0.40f, 0.43f, 0.49f, 1.00f) : ImVec4(0.70f, 0.70f, 0.72f, 1.00f); }
inline ImVec4 TextFaint()   { return Light() ? ImVec4(0.46f, 0.49f, 0.55f, 0.90f) : ImVec4(0.60f, 0.60f, 0.60f, 0.80f); }
inline ImVec4 TextOnCard()  { return Light() ? ImVec4(1.00f, 1.00f, 1.00f, 1.00f) : ImVec4(1.00f, 1.00f, 1.00f, 1.00f); }
inline ImVec4 TextGold()    { return Light() ? ImVec4(0.72f, 0.48f, 0.05f, 1.00f) : ImVec4(0.90f, 0.70f, 0.30f, 1.00f); }
inline ImVec4 AccentText()  { return ImVec4(0.26f, 0.59f, 0.98f, 1.00f); }

// -------- 强调色 --------
inline ImVec4 Accent()       { return ImVec4(0.26f, 0.59f, 0.98f, 1.00f); }
inline ImVec4 AccentHover()  { return ImVec4(0.36f, 0.69f, 1.00f, 1.00f); }
inline ImVec4 AccentActive() { return ImVec4(0.16f, 0.49f, 0.88f, 1.00f); }

// -------- 面板 / 子窗口背景 --------
inline ImVec4 PanelBg()      { return Light() ? ImVec4(0.87f, 0.88f, 0.91f, 1.0f) : ImVec4(0.118f, 0.118f, 0.118f, 1.0f); } // 预设列表栏
inline ImVec4 PanelBgAlt()   { return Light() ? ImVec4(0.90f, 0.91f, 0.94f, 1.0f) : ImVec4(0.145f, 0.145f, 0.145f, 1.0f); } // 参数栏
inline ImVec4 WindowBg()     { return Light() ? ImVec4(0.92f, 0.93f, 0.95f, 0.95f) : ImVec4(0.09f, 0.09f, 0.10f, 0.95f); }
inline ImVec4 ChildBg()      { return Light() ? ImVec4(0.87f, 0.88f, 0.91f, 0.95f) : ImVec4(0.11f, 0.11f, 0.12f, 0.95f); }
inline ImVec4 PopupBg()      { return Light() ? ImVec4(0.96f, 0.97f, 0.99f, 1.00f) : ImVec4(0.11f, 0.11f, 0.12f, 1.00f); }

// -------- 输入框 / 搜索框 --------
inline ImVec4 FrameBg()        { return Light() ? ImVec4(1.00f, 1.00f, 1.00f, 0.90f) : ImVec4(0.15f, 0.15f, 0.16f, 1.00f); }
inline ImVec4 FrameBgHovered() { return Light() ? ImVec4(0.90f, 0.93f, 0.98f, 1.00f) : ImVec4(0.22f, 0.22f, 0.23f, 1.00f); }
inline ImVec4 FrameBgActive()  { return Light() ? ImVec4(0.82f, 0.88f, 0.97f, 1.00f) : ImVec4(0.26f, 0.26f, 0.28f, 1.00f); }
inline ImVec4 SearchBg()       { return Light() ? ImVec4(1.00f, 1.00f, 1.00f, 0.95f) : ImVec4(0.15f, 0.15f, 0.15f, 1.00f); }

// -------- 按钮 --------
inline ImVec4 Button()        { return Light() ? ImVec4(0.74f, 0.78f, 0.85f, 1.00f) : ImVec4(0.20f, 0.20f, 0.22f, 1.00f); }
inline ImVec4 ButtonHovered() { return Light() ? ImVec4(0.63f, 0.69f, 0.80f, 1.00f) : ImVec4(0.26f, 0.26f, 0.28f, 1.00f); }
inline ImVec4 ButtonActive()  { return Light() ? ImVec4(0.54f, 0.61f, 0.74f, 1.00f) : ImVec4(0.30f, 0.30f, 0.32f, 1.00f); }
inline ImVec4 ButtonPrimary()        { return ImVec4(0.15f, 0.35f, 0.75f, 0.92f); }
inline ImVec4 ButtonPrimaryHovered() { return ImVec4(0.20f, 0.45f, 0.85f, 0.95f); }
inline ImVec4 ButtonPrimaryActive()  { return ImVec4(0.10f, 0.28f, 0.65f, 1.00f); }
inline ImVec4 ButtonDanger()        { return Light() ? ImVec4(0.78f, 0.22f, 0.22f, 0.92f) : ImVec4(0.45f, 0.05f, 0.05f, 0.90f); }
inline ImVec4 ButtonDangerHovered() { return Light() ? ImVec4(0.86f, 0.30f, 0.30f, 0.95f) : ImVec4(0.55f, 0.10f, 0.10f, 0.90f); }
inline ImVec4 ButtonDangerActive()  { return Light() ? ImVec4(0.68f, 0.16f, 0.16f, 1.00f) : ImVec4(0.35f, 0.03f, 0.03f, 1.00f); }

// -------- 卡片 --------
inline ImU32 CardBg()        { return Light() ? ImColor(0.80f, 0.83f, 0.89f, 1.0f) : ImColor(0.176f, 0.176f, 0.176f, 1.0f); }
inline ImU32 CardHover()     { return Light() ? ImColor(255, 255, 255, 40) : ImColor(255, 255, 255, 20); }
inline ImU32 CardSelectedFill()   { return ImColor(0.26f, 0.59f, 0.98f, 0.30f); }
inline ImU32 CardSelectedBorder() { return ImColor(0.26f, 0.59f, 0.98f, 1.00f); }
inline ImU32 CardIcon()      { return Light() ? ImColor(0.55f, 0.58f, 0.64f, 1.0f) : ImColor(0.80f, 0.80f, 0.80f, 1.0f); }
inline ImU32 CardLabelBg()   { return Light() ? ImColor(0.10f, 0.11f, 0.14f, 0.85f) : ImColor(0.12f, 0.12f, 0.14f, 0.90f); }
inline ImVec4 CardLabelText(){ return ImVec4(1.00f, 1.00f, 1.00f, 1.00f); }
inline ImU32 CardNameText(bool selected) {
    if (selected) return ImColor(1.00f, 1.00f, 1.00f, 1.0f);
    return Light() ? ImColor(0.12f, 0.14f, 0.18f, 1.0f) : ImColor(1.00f, 1.00f, 1.00f, 1.0f);
}
inline ImU32 PreviewBg()     { return Light() ? ImColor(0.78f, 0.81f, 0.86f, 1.0f) : ImColor(0.10f, 0.10f, 0.12f, 1.0f); }
inline ImU32 PreviewFrame()  { return Light() ? ImColor(0.72f, 0.75f, 0.80f, 1.0f) : ImColor(0.12f, 0.12f, 0.14f, 1.0f); }

// -------- 分隔线 / 边框 --------
inline ImVec4 Separator()    { return Light() ? ImVec4(0.55f, 0.58f, 0.65f, 0.55f) : ImVec4(0.43f, 0.43f, 0.50f, 0.50f); }

} // namespace Theme
} // namespace CubeDemo::UI
