// src/core/settings.cpp
#include "pch.h"
#include "core/settings.h"

namespace CubeDemo {

namespace {
// 分辨率选项（与UI下拉顺序一致）
const int RESOLUTIONS[][2] = {
    {1280, 720}, {1920, 1080}, {2560, 1440}, {3840, 2160}
};
const int RESOLUTION_COUNT = static_cast<int>(sizeof(RESOLUTIONS) / sizeof(RESOLUTIONS[0]));

constexpr int ACTION_COUNT = static_cast<int>(BindAction::Count);
} // anonymous namespace

AppSettings& Settings::Data() {
    static AppSettings data = [] {
        AppSettings d;
        d.resolution = 1;         // 1920x1080
        d.fullscreen = false;
        d.vsync = true;
        d.hudSize = 2;
        d.asyncLoading = true;     // 默认异步加载
        d.mouseSensitivity = 0.1f; // 与Camera构造默认值一致
        d.invertMouseY = false;
        // 默认按键（与项目原始绑定一致）
        d.keys[static_cast<int>(BindAction::MoveForward)]  = GLFW_KEY_W;
        d.keys[static_cast<int>(BindAction::MoveBackward)] = GLFW_KEY_S;
        d.keys[static_cast<int>(BindAction::MoveLeft)]     = GLFW_KEY_A;
        d.keys[static_cast<int>(BindAction::MoveRight)]    = GLFW_KEY_D;
        d.keys[static_cast<int>(BindAction::Jump)]         = GLFW_KEY_SPACE;
        d.keys[static_cast<int>(BindAction::Descend)]      = GLFW_KEY_LEFT_SHIFT;
        d.keys[static_cast<int>(BindAction::EditPanel)]    = GLFW_KEY_E;
        d.keys[static_cast<int>(BindAction::PresetPanel)]  = GLFW_KEY_C;
        d.keys[static_cast<int>(BindAction::DebugPanel)]   = GLFW_KEY_F3;
        return d;
    }();
    return data;
}

void Settings::Reset() {
    Data() = [] {
        AppSettings d;
        d.resolution = 1;
        d.fullscreen = false;
        d.vsync = true;
        d.hudSize = 2;
        d.asyncLoading = true;
        d.mouseSensitivity = 0.1f;
        d.invertMouseY = false;
        d.keys[static_cast<int>(BindAction::MoveForward)]  = GLFW_KEY_W;
        d.keys[static_cast<int>(BindAction::MoveBackward)] = GLFW_KEY_S;
        d.keys[static_cast<int>(BindAction::MoveLeft)]     = GLFW_KEY_A;
        d.keys[static_cast<int>(BindAction::MoveRight)]    = GLFW_KEY_D;
        d.keys[static_cast<int>(BindAction::Jump)]         = GLFW_KEY_SPACE;
        d.keys[static_cast<int>(BindAction::Descend)]      = GLFW_KEY_LEFT_SHIFT;
        d.keys[static_cast<int>(BindAction::EditPanel)]    = GLFW_KEY_E;
        d.keys[static_cast<int>(BindAction::PresetPanel)]  = GLFW_KEY_C;
        d.keys[static_cast<int>(BindAction::DebugPanel)]   = GLFW_KEY_F3;
        return d;
    }();
}

void Settings::ApplyVideo() {
    auto& cfg = Data();
    WINDOW::ApplyVideoSettings(
        ResolutionWidth(cfg.resolution),
        ResolutionHeight(cfg.resolution),
        cfg.fullscreen,
        cfg.vsync,
        cfg.hudSize
    );
}

void Settings::ApplyLoading() {
    // 加载模式在下次加载场景时生效。DEBUG_SYNC_MODE由全局变量的地址直接更新，
    // 避免引入额外的extern声明头文件。
    extern bool DEBUG_SYNC_MODE;
    DEBUG_SYNC_MODE = !Data().asyncLoading;
}

void Settings::ApplyControl(Camera* camera) {
    if (!camera) camera = Camera::GetCamera();
    if (camera) camera->attribute.mouseSensvty = Data().mouseSensitivity;
}

void Settings::ApplyAll(Camera* camera) {
    ApplyVideo();
    ApplyControl(camera);
    ApplyLoading();
}

void Settings::ResetAndApply(Camera* camera) {
    Reset();
    ApplyAll(camera);
}

std::string Settings::KeyName(int key) {
    // 显式处理常见特殊键，避免依赖glfwGetKeyName（部分平台上功能键返回空）
    switch (key) {
        case GLFW_KEY_SPACE:          return "Space";
        case GLFW_KEY_ENTER:          return "Enter";
        case GLFW_KEY_TAB:            return "Tab";
        case GLFW_KEY_ESCAPE:         return "Esc";
        case GLFW_KEY_BACKSPACE:      return "Backspace";
        case GLFW_KEY_INSERT:         return "Ins";
        case GLFW_KEY_DELETE:         return "Del";
        case GLFW_KEY_HOME:           return "Home";
        case GLFW_KEY_END:            return "End";
        case GLFW_KEY_PAGE_UP:        return "PgUp";
        case GLFW_KEY_PAGE_DOWN:      return "PgDn";
        case GLFW_KEY_UP:             return "Up";
        case GLFW_KEY_DOWN:           return "Down";
        case GLFW_KEY_LEFT:           return "Left";
        case GLFW_KEY_RIGHT:          return "Right";
        case GLFW_KEY_LEFT_SHIFT:     return "L-Shift";
        case GLFW_KEY_RIGHT_SHIFT:    return "R-Shift";
        case GLFW_KEY_LEFT_CONTROL:   return "L-Ctrl";
        case GLFW_KEY_RIGHT_CONTROL:  return "R-Ctrl";
        case GLFW_KEY_LEFT_ALT:       return "L-Alt";
        case GLFW_KEY_RIGHT_ALT:      return "R-Alt";
        case GLFW_KEY_LEFT_SUPER:     return "L-Win";
        case GLFW_KEY_RIGHT_SUPER:    return "R-Win";
        case GLFW_KEY_CAPS_LOCK:      return "Caps";
        case GLFW_KEY_NUM_LOCK:       return "NumLock";
        case GLFW_KEY_SCROLL_LOCK:    return "ScrLk";
        case GLFW_KEY_PRINT_SCREEN:   return "PrtSc";
        case GLFW_KEY_PAUSE:          return "Pause";
        case GLFW_KEY_MENU:           return "Menu";
        case GLFW_KEY_SEMICOLON:      return ";";
        case GLFW_KEY_EQUAL:          return "=";
        case GLFW_KEY_COMMA:          return ",";
        case GLFW_KEY_MINUS:          return "-";
        case GLFW_KEY_PERIOD:         return ".";
        case GLFW_KEY_SLASH:          return "/";
        case GLFW_KEY_BACKSLASH:      return "\\";
        case GLFW_KEY_LEFT_BRACKET:   return "[";
        case GLFW_KEY_RIGHT_BRACKET:  return "]";
        case GLFW_KEY_GRAVE_ACCENT:   return "`";
        case GLFW_KEY_KP_ADD:         return "Num+";
        case GLFW_KEY_KP_SUBTRACT:    return "Num-";
        case GLFW_KEY_KP_MULTIPLY:    return "Num*";
        case GLFW_KEY_KP_DIVIDE:      return "Num/";
        case GLFW_KEY_KP_DECIMAL:     return "Num.";
        case GLFW_KEY_KP_ENTER:       return "NumEnter";
        default: break;
    }

    // 功能键F1~F25
    if (key >= GLFW_KEY_F1 && key <= GLFW_KEY_F25) {
        return "F" + std::to_string(key - GLFW_KEY_F1 + 1);
    }
    // 主键盘数字0~9
    if (key >= GLFW_KEY_0 && key <= GLFW_KEY_9) {
        return std::to_string(key - GLFW_KEY_0);
    }
    // 小键盘数字
    if (key >= GLFW_KEY_KP_0 && key <= GLFW_KEY_KP_9) {
        return "Num" + std::to_string(key - GLFW_KEY_KP_0);
    }
    // 字母A~Z
    if (key >= GLFW_KEY_A && key <= GLFW_KEY_Z) {
        return std::string(1, static_cast<char>('A' + (key - GLFW_KEY_A)));
    }

    const char* name = glfwGetKeyName(key, 0);
    return name ? std::string(name) : ("Key#" + std::to_string(key));
}

const char* Settings::ActionName(BindAction action) {
    int i = static_cast<int>(action);
    // 走语言系统，切换语言时按键操作名即时刷新
    return (i >= 0 && i < ACTION_COUNT)
        ? Lang::Get("settings.control.action_" + std::to_string(i)).c_str()
        : Lang::Get("settings.control.unknown").c_str();
}

const char* Settings::ResolutionLabel(int index) {
    static char labels[RESOLUTION_COUNT][16];
    static bool inited = false;
    if (!inited) {
        for (int i = 0; i < RESOLUTION_COUNT; ++i) {
            std::snprintf(labels[i], sizeof(labels[i]), "%dx%d", RESOLUTIONS[i][0], RESOLUTIONS[i][1]);
        }
        inited = true;
    }
    if (index < 0 || index >= RESOLUTION_COUNT) return "未知";
    return labels[index];
}

int Settings::ResolutionWidth(int index) {
    if (index < 0 || index >= RESOLUTION_COUNT) index = 1;
    return RESOLUTIONS[index][0];
}

int Settings::ResolutionHeight(int index) {
    if (index < 0 || index >= RESOLUTION_COUNT) index = 1;
    return RESOLUTIONS[index][1];
}

} // namespace CubeDemo
