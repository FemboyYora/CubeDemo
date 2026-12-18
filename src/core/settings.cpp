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

namespace {
// 默认按键表（与 BindAction 枚举顺序一致），供初始化与单项重置共用
const int DEFAULT_KEYS[ACTION_COUNT] = {
    GLFW_KEY_W, GLFW_KEY_S, GLFW_KEY_A, GLFW_KEY_D,
    GLFW_KEY_SPACE, GLFW_KEY_LEFT_SHIFT, GLFW_KEY_E, GLFW_KEY_C, GLFW_KEY_F3
};

// 构造一份默认设置（Data 初始化与 Reset 共用，避免两处漂移）
AppSettings MakeDefaultSettings() {
    AppSettings d{};
    d.resolution = 1;         // 1920x1080
    d.fullscreen = false;
    d.vsync = true;
    d.hudSize = 2;
    d.asyncLoading = true;     // 默认异步加载
    d.mouseSensitivity = 0.1f; // 与Camera构造默认值一致
    d.invertMouseY = false;
    d.theme = 0;               // 默认深色
    d.language = "zh_cn";      // 默认简体中文
    for (int i = 0; i < ACTION_COUNT; ++i) d.keys[i] = DEFAULT_KEYS[i];
    return d;
}

// 配置文件路径（工作目录为 bin/，与 PREFAB_PATH 等资源路径一致）
const char* SETTINGS_PATH = "../resources/config/settings.json";
} // anonymous namespace

AppSettings& Settings::Data() {
    static AppSettings data = MakeDefaultSettings();
    return data;
}

void Settings::Reset() {
    Data() = MakeDefaultSettings();
}

int Settings::DefaultKey(BindAction action) {
    int i = static_cast<int>(action);
    return (i >= 0 && i < ACTION_COUNT) ? DEFAULT_KEYS[i] : GLFW_KEY_UNKNOWN;
}

bool Settings::Load() {
    std::ifstream in(SETTINGS_PATH);
    if (!in.is_open()) return false; // 无配置文件：静默使用默认值

    try {
        json j;
        in >> j;
        AppSettings& d = Data();
        // 逐字段读取，缺字段时用当前（默认）值兜底，兼容旧版本配置
        if (j.contains("resolution"))     d.resolution     = j["resolution"].get<int>();
        if (j.contains("fullscreen"))     d.fullscreen     = j["fullscreen"].get<bool>();
        if (j.contains("vsync"))          d.vsync          = j["vsync"].get<bool>();
        if (j.contains("hudSize"))        d.hudSize        = j["hudSize"].get<int>();
        if (j.contains("asyncLoading"))   d.asyncLoading   = j["asyncLoading"].get<bool>();
        if (j.contains("mouseSensitivity")) d.mouseSensitivity = j["mouseSensitivity"].get<float>();
        if (j.contains("invertMouseY"))   d.invertMouseY   = j["invertMouseY"].get<bool>();
        if (j.contains("theme"))          d.theme          = j["theme"].get<int>();
        if (j.contains("language"))       d.language       = j["language"].get<string>();

        // 范围收敛，防止损坏配置导致异常行为
        d.resolution = std::clamp(d.resolution, 0, RESOLUTION_COUNT - 1);
        d.hudSize = std::clamp(d.hudSize, 1, 4);
        d.theme = std::clamp(d.theme, 0, 2);

        if (j.contains("keys") && j["keys"].is_array()) {
            const auto& ka = j["keys"];
            for (int i = 0; i < ACTION_COUNT && i < static_cast<int>(ka.size()); ++i) {
                d.keys[i] = ka[i].get<int>();
            }
        }
        std::cout << "[Settings] 已载入配置: " << SETTINGS_PATH << std::endl;
        return true;
    } catch (const std::exception& e) {
        std::cerr << "[Settings] 配置读取失败，使用默认值: " << e.what() << std::endl;
        Data() = MakeDefaultSettings();
        return false;
    }
}

bool Settings::Save() {
    const AppSettings& d = Data();
    json j;
    j["resolution"]       = d.resolution;
    j["fullscreen"]       = d.fullscreen;
    j["vsync"]            = d.vsync;
    j["hudSize"]          = d.hudSize;
    j["asyncLoading"]     = d.asyncLoading;
    j["mouseSensitivity"] = d.mouseSensitivity;
    j["invertMouseY"]     = d.invertMouseY;
    j["theme"]            = d.theme;
    j["language"]         = d.language;
    json keys = json::array();
    for (int i = 0; i < ACTION_COUNT; ++i) keys.push_back(d.keys[i]);
    j["keys"] = keys;

    try {
        // 确保目录存在（resources/config 可能尚未创建）
        std::error_code ec;
        fs::create_directories(fs::path(SETTINGS_PATH).parent_path(), ec);
        std::ofstream out(SETTINGS_PATH);
        if (!out.is_open()) {
            std::cerr << "[Settings] 配置保存失败: 无法写入 " << SETTINGS_PATH << std::endl;
            return false;
        }
        out << j.dump(2) << std::endl;
        std::cout << "[Settings] 已保存配置: " << SETTINGS_PATH << std::endl;
        return true;
    } catch (const std::exception& e) {
        std::cerr << "[Settings] 配置保存失败: " << e.what() << std::endl;
        return false;
    }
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
