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
    int theme;                  // 界面主题：0=深色(默认) 1=浅色 2=浅色(Skyhelp风格)
    std::string language;       // 界面语言代码（如 zh_cn / en_us）
    int keys[static_cast<int>(BindAction::Count)]; // 各动作当前按键keycode
};

// 设置的唯一数据源。UI读写Data()，通过Apply* 推送到各子系统。
class Settings {
public:
    static AppSettings& Data();

    // 配置持久化：从 settings.json 载入 / 保存当前设置。
    // Load 返回是否成功读到配置（失败时保留默认值，不报错中断启动）。
    static bool Load();
    static bool Save();

    // 恢复默认 / 应用
    static void Reset();
    static void ResetAndApply(Camera* camera = nullptr);
    static void ApplyVideo();
    static void ApplyControl(Camera* camera = nullptr);
    static void ApplyLoading();
    static void ApplyAll(Camera* camera = nullptr);

    // 显示辅助
    static std::string KeyName(int key);
    // 某个动作的出厂默认按键（用于单项重置）
    static int DefaultKey(BindAction action);
    static const char* ActionName(BindAction action);
    static const char* ResolutionLabel(int index);
    static int ResolutionWidth(int index);
    static int ResolutionHeight(int index);
};

} // namespace CubeDemo
