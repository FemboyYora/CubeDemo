// src/core/inputs.cpp
#include "pch.h"
#include "core/settings.h"

namespace CubeDemo {

// 面板切换按键映射表（初始占位，启动时由RebuildKeyMappings按绑定填充）
std::unordered_map<int, std::function<void()>> INPUTS::s_PanelkeyMap;

// 相机操控按键映射表（初始占位，启动时由RebuildKeyMappings按绑定填充）
std::unordered_map<int, std::function<void(Camera* camera, float velocity)>> INPUTS::s_CamerakeyMap;

// 按键状态跟踪
std::unordered_map<int, bool> INPUTS::s_KeyState;

// 根据当前Settings中的按键绑定重建映射表
void INPUTS::RebuildKeyMappings() {
    auto& keys = Settings::Data().keys;

    s_CamerakeyMap.clear();
    s_CamerakeyMap[keys[static_cast<int>(BindAction::MoveForward)]]  = [](Camera* c, float v) { c->Position += c->direction.front  * v; };
    s_CamerakeyMap[keys[static_cast<int>(BindAction::MoveBackward)]] = [](Camera* c, float v) { c->Position -= c->direction.front  * v; };
    s_CamerakeyMap[keys[static_cast<int>(BindAction::MoveLeft)]]     = [](Camera* c, float v) { c->Position -= c->direction.right  * v; };
    s_CamerakeyMap[keys[static_cast<int>(BindAction::MoveRight)]]    = [](Camera* c, float v) { c->Position += c->direction.right  * v; };
    s_CamerakeyMap[keys[static_cast<int>(BindAction::Jump)]]         = [](Camera* c, float v) { c->Position.y += v; };
    s_CamerakeyMap[keys[static_cast<int>(BindAction::Descend)]]      = [](Camera* c, float v) { c->Position.y -= v; };

    s_PanelkeyMap.clear();
    s_PanelkeyMap[keys[static_cast<int>(BindAction::EditPanel)]]   = []() { s_isEditMode = !s_isEditMode; };
    s_PanelkeyMap[keys[static_cast<int>(BindAction::PresetPanel)]] = []() { s_isPresetVsble = !s_isPresetVsble; };
    s_PanelkeyMap[keys[static_cast<int>(BindAction::DebugPanel)]]  = []() { s_isDebugVsble = !s_isDebugVsble; };
    s_KeyState.clear();
}

bool INPUTS::isOpeningPanel() {
    return s_isEditMode || s_isScenePaused || s_isPresetVsble;
}

void INPUTS::UpdateCursorMode(GLFWwindow* window) {

    bool showCursor = isOpeningPanel() || m_AltPressed;

    glfwSetInputMode(window, GLFW_CURSOR, showCursor ? GLFW_CURSOR_NORMAL : GLFW_CURSOR_DISABLED);
    // 下次隐藏光标时需要重置首次移动标志
    if (showCursor) m_Mouse.firstMove = true;
}

void INPUTS::SetPaused(GLFWwindow* window, bool paused) {
    s_isScenePaused = paused;
    UpdateCursorMode(window);
}

void INPUTS::ProcPanelKeys(GLFWwindow* window) {
    // 设置界面等 UI 模态打开时，屏蔽全局快捷键（含 ESC 暂停切换），交由模态自身处理
    if (s_UiModalOpen) return;

    // 处理面板切换按键（暂停界面下不响应 E/C/F3，只保留 ESC 恢复）
    if (!s_isScenePaused) {
        for (auto& pair : s_PanelkeyMap) {
            int key = pair.first;
            int state = glfwGetKey(window, key);
            
            // 边缘检测：按键刚按下时触发
            if (state != GLFW_PRESS) {
                s_KeyState[key] = false;
                continue;
            }

            // 若之前已按下则
            if (s_KeyState[key]) continue;

            pair.second(); // 执行按键操作
            if (key != GLFW_KEY_F3) UpdateCursorMode(window);
            s_KeyState[key] = true;
        }
    }

    // 单独处理ESC键
    static bool escPressed = false;
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) != GLFW_PRESS) {
        escPressed = false;
        return;
    }

    if (!escPressed) {
        SetPaused(window, !s_isScenePaused);
        escPressed = true;
    }
}

void INPUTS::ProcCameraKeys(GLFWwindow* window, Camera* camera, float deltaTime) {
    if (isOpeningPanel()) return; // 面板打开时不处理相机控制
    
    float velocity = 2 * camera->attribute.movementSpeed * deltaTime;
    
    // 处理所有按下的相机控制键
    for (auto& pair : s_CamerakeyMap) {
        if (glfwGetKey(window, pair.first) == GLFW_PRESS) {
            pair.second(camera, velocity);
        }
    }

    // Alt键切换鼠标显示
    bool altNow = (glfwGetKey(window, GLFW_KEY_LEFT_ALT) == GLFW_PRESS);
    
    if (altNow != m_AltPressed) {
        m_AltPressed = altNow;
        UpdateCursorMode(window);
    }
}

// 回调函数
void INPUTS::MouseCallback(double xpos, double ypos) {
    // 获取当前相机
    Camera* camera = Camera::GetCamera();
    // 如果正在打开面板或者Alt键被按下，则返回
    if (isOpeningPanel() || m_AltPressed) return;
    
    // 如果是第一次移动鼠标，则记录当前位置
    if (m_Mouse.firstMove) {
        m_Mouse.lastX = xpos;
        m_Mouse.lastY = ypos;
        m_Mouse.firstMove = false;
    }

    // 计算鼠标移动的偏移量
    float xoffset = static_cast<float>(xpos - m_Mouse.lastX);
    float yoffset = static_cast<float>(m_Mouse.lastY - ypos); // 默认Y轴反向
    // 反转鼠标Y轴（设置项）
    if (Settings::Data().invertMouseY) yoffset = -yoffset;
    // 更新鼠标当前位置
    m_Mouse.lastX = xpos;
    m_Mouse.lastY = ypos;

    // 如果相机存在，则处理鼠标移动
    if (camera != nullptr) {
        camera->ProcMouseMovement(xoffset, yoffset, true);
    }
}

void INPUTS::ScrollCallback(double yoffset) {
    Camera* camera = Camera::GetCamera();
    if (camera == nullptr || isOpeningPanel()) return;

    camera->ProcMouseScroll(static_cast<float>(yoffset));
}
} // namespace CubeDemo
