// src/main/cleanup.cpp
#include "pch.h"
#include "main/cleanup.h"
#include "resources/model.h"
#include "loaders/resource.h"
#include "loaders/model_initer.h"
#include "managers/model.h"
#include "managers/light.h"

namespace CubeDemo {

// 别名与外部变量声明
using RL = Loaders::Resource;
extern std::vector<Model*> MODEL_POINTERS;

// 管理器
extern SceneMng* SCENE_MNG; extern LightMng* LIGHT_MNG;
extern ModelMng* MODEL_MNG;

// 清理函数
void Cleanup(GLFWwindow* window, Camera* camera) {
    
    SCENE_MNG->Cleanup();                 // 场景资源
    MIL::CancelAll();                     // 置取消标志：在途IO任务尽快收尾
    RL::Shutdown();                       // 源加载器（唤醒并回收所有IO线程）
    glFinish();                           // 确保所有GL资源释放完成（清理在主线程）
    Renderer::Cleanup();                  // 渲染器
    Camera::Delete(camera);               // 摄像机
    MODEL_MNG->RmvAllModels();            // 所有模型
    
    // 管理器
    delete SCENE_MNG; SCENE_MNG = nullptr;
    delete LIGHT_MNG; LIGHT_MNG = nullptr;
    delete MODEL_MNG; MODEL_MNG = nullptr;

    // ImGui
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    
    // GLFW
    glfwDestroyWindow(window);
    glfwTerminate();
    
    std::cout << "[CLEANNER] 程序正常退出" << std::endl;
}
}   // namespace CubeDemo
