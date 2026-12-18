// src/main/init.cpp
#include "pch.h"
#include "main/init_inc.h"
#include "main/global_variables.h"
#include "core/settings.h"

namespace CubeDemo {

// 自动加载测试场景标志与场景名（仅 -testload调试参数置位）
bool DEBUG_TEST_LOAD = false;
string DEBUG_TEST_SCENE = "Flat-Grassland";

// Init函数
GLFWwindow* Init(int argc, char* argv[]) {

    /* 解析参数 */
    if(argc != 0) parsing_arguments(argc, argv);

    init_program_core();    // 程序核心
    WINDOW::Init(1920, 1080, "Cubewright");
    Renderer::Init();       // 渲染器
    init_managers();        // 场景与预制体
    init_camera();          // 摄像机
    // 重建按键映射（不依赖ImGui，可提前）
    INPUTS::RebuildKeyMappings();
    // 载入持久化的设置（在参数解析之后，让-sync等命令行参数仍能覆盖）
    Settings::Load();
    // 按配置中保存的语言代码加载（支持重启后保持语言切换结果）
    Lang::Load(Settings::Data().language);

    SCENE_MNG->Init();      // 场景管理器
    UIMng::Init();          // GUI（此处创建ImGui上下文）
    // 应用主题：UIMng::Init() 已按 Data().theme 配置了初始样式，这里同步响应式基准
    UIMng::SetTheme(Settings::Data().theme);
    // 应用设置：必须在UIMng::Init() 之后，因为ApplyVideo会使用ImGui::GetIO()
    Settings::ApplyAll(Camera::GetCamera());

    /* ---------- 结束 ------------ */
    std::cout << "[INITER] 初始化阶段结束\n" << std::endl;

    // 返回窗口
    return WINDOW::GetWindow();
}

// 解析参数
void parsing_arguments(int argc, char* argv[]) {
    // 解析命令行参数
    for (int i = 1; i < argc; ++i) {
        string arg = argv[i];
        
        if(arg == "-sync") {
            // debug安全模式：关闭异步加载。设置项也同步置位，
            // 避免Init末尾的Settings::ApplyAll() 把模式又改回异步。
            DEBUG_SYNC_MODE = true;
            Settings::Data().asyncLoading = false;
        }
        if(arg == "-debug1") DEBUG_INFO_LV = 1; // 调试信息详细等级: 1
        if(arg == "-debug2") DEBUG_INFO_LV = 2; // 调试信息详细等级: 2
        if(arg == "-nolod") DEBUG_LOD_ENABLED = false; // 关闭LOD（性能对比用）
        if(arg == "-testload") { DEBUG_TEST_LOAD = true; DEBUG_TEST_SCENE = "Flat-Grassland"; }
        if(arg.rfind("-testload=", 0) == 0) { DEBUG_TEST_LOAD = true; DEBUG_TEST_SCENE = arg.substr(10); }
    }
}
// 程序核心初始化(如GLFW, GLAD, ThreadModules, etc.)
void init_program_core() {

    // 分配线程数量：默认异步模式用CPU核心数，同步安全模式只需1个
    unsigned int cores = std::thread::hardware_concurrency();
    if (cores == 0) cores = 2;
    const unsigned int MAX_THREADS = DEBUG_SYNC_MODE ? 1 : cores;
    CubeDemo::Loaders::Resource::Init(MAX_THREADS);

/* ---------- OpenGL检查 ------------ */
    if (!glfwInit()) {
        std::cerr << "[INITER_ERROR] GLFW初始化失败" << std::endl;
        exit(EXIT_FAILURE);
    }
    glfwSetErrorCallback([](int error, const char* what) {
        std::cerr << "[INITER_ERROR] GLFW错误 " << error << ": " << what << std::endl;
    });
}
// 初始化管理器
void init_managers() {
    // 创建场景和光源管理器
    SCENE_MNG = SceneMng::CreateInst();
    LIGHT_MNG = LightMng::CreateInst();
    MODEL_MNG = ModelMng::CreateInst();
}
// 初始化相机
void init_camera() {
    Camera* camera = new Camera(
        vec3(0.5f, 0.5f, 3.0f),
        vec3(0.0f, 1.0f, 0.0f),
        -90.0f, 0.0f
    );

    if (!camera) {
        glfwTerminate();
        glfwDestroyWindow(WINDOW::GetWindow());
        throw std::runtime_error("[INITER_ERROR] 窗口创建失败");
    }
    Camera::SaveCamera(camera);
}
}   // namespace CubeDemo
