// include/core/settings.h
#pragma once

namespace CubeDemo {

class Camera;

// 支持自定义换绑的动作
enum class BindAction : int {
    MoveForward = 0,
    MoveBackward,
    MoveLeft,
    MoveRight,
    Jump,
    Descend,
    EditPanel,
    PresetPanel,
    DebugPanel,
    Count
};

// 应用设置（内存态，程序生命周期内有效，双击“恢复默认”可还原）
struct AppSettings {
    int resolution;             // 分辨率选项索引
    bool fullscreen;            // 全屏模式
    bool vsync;                 // 垂直同步
    int hudSize;                // HUD缩放档位1~4
    bool asyncLoading;          // 异步加载资源（默认开启；关闭为同步安全模式）
    float mouseSensitivity;     // 鼠标灵敏度（相机实际使用值）
    bool invertMouseY;          // 反转鼠标Y轴
    int keys[static_cast<int>(BindAction::Count)]; // 各动作当前按键keycode
};

// 设置的唯一数据源。UI读写Data()，通过Apply* 推送到各子系统。
class Settings {
public:
    static AppSettings& Data();

    // 恢复默认 / 应用
    static void Reset();
    static void ResetAndApply(Camera* camera = nullptr);
    static void ApplyVideo();
    static void ApplyControl(Camera* camera = nullptr);
    static void ApplyLoading();
    static void ApplyAll(Camera* camera = nullptr);

    // 显示辅助
    static std::string KeyName(int key);
    static const char* ActionName(BindAction action);
    static const char* ResolutionLabel(int index);
    static int ResolutionWidth(int index);
    static int ResolutionHeight(int index);
};

} // namespace CubeDemo
