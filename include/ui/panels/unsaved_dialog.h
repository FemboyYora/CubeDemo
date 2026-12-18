// include/ui/panels/unsaved_dialog.h
// 未保存改动提示弹窗：退出场景/退出桌面时询问是否保存。
#pragma once
#include <string>

namespace CubeDemo::UI {

namespace UnsavedDialog {
enum class Action { None, Quit, SwitchScene, BackToMenu };

// 请求退出（若场景 dirty 则弹窗，否则直接退出）
void RequestQuit();
// 请求切换场景（若场景 dirty 则弹窗，否则直接切换）
void RequestSwitch(const std::string& sceneID, bool fromMainMenu = false);
// 请求返回主菜单（若有未保存改动则弹窗）
void RequestBackToMenu();
// 主循环检测窗口关闭请求时调用：dirty 时取消关闭并弹窗
void OnWindowCloseRequest();
// 每帧渲染弹窗（在主循环 UI 阶段调用）
void Render();
// 弹窗是否打开
bool IsOpen();
} // namespace UnsavedDialog

} // namespace CubeDemo::UI
