// src/loaders/model_initer.cpp
#include "pch.h"
#include "loaders/MIL_inc.h"
#include "scenes/dynamic_scene.h"

namespace CubeDemo {
extern bool DEBUG_SYNC_MODE;

// 别名
using UMC = Utils::JsonConfig;

// 外部变量声明
extern bool DEBUG_SYNC_MODE; extern unsigned int DEBUG_INFO_LV;
extern std::vector<::CubeDemo::Model*> MODEL_POINTERS;
extern SceneMng* SCENE_MNG;

// 并行加载起始时间（供各模型完成耗时统计）
static timepoint_steady s_ParallelStart;

// LoadGuard析构：集中释放loader与未转移的model（此处Model为完整类型）
Loaders::ModelIniter::LoadGuard::~LoadGuard() {
    delete loader;
    loader = nullptr;
    if (model && !modelTransferred.load()) {
        delete model;
        model = nullptr;
    }
}

// 一次性阻塞加载：内部复用分步接口，供 -testload等无UI阶段使用
void MIL::LoadPrefabModel(const string& objPath, const Utils::ModelConfig& config) {
    LoadSingleModel(objPath, config);
}

void MIL::InitModels() {
    BeginLoad();
    while (!TickLoad()) {}
    EndLoad();
}

// 准备阶段：收集任务、预注册进度、创建着色器（GL，主线程）、投递IO解码。立即返回。
bool MIL::BeginLoad() {
    if (s_LoadBegun) return true;

    // 检查场景管理器是否初始化
    if (!SCENE_MNG || !SCENE_MNG->GetCurrentScene()) {
        throw std::runtime_error("场景管理器未初始化");
    }
    auto* scene = dynamic_cast<Scenes::DynamicScene*>(SCENE_MNG->GetCurrentScene());
    if (!scene) {
        throw std::runtime_error("当前场景不是动态场景类型");
    }

    s_LoadStart = steady_clock::now();
    s_ParallelStart = s_LoadStart;
    s_CompletedTasks = 0;

    // 每轮加载重新开始：清除上一轮可能残留的取消标志
    s_CancelFlag.store(false);

    // 重置进度跟踪器
    ProgressTracker::Get().Reset();
    s_Tasks.clear();

    const auto& info = scene->GetSceneInfo();
    for (const auto& prefab : info.prefabs) {
        if (prefab.type != "model") continue;

        string fullPath = info.resourcePath + "/" + prefab.path;
        auto modelConfigs = Utils::JsonConfig::LoadModelConfig(fullPath);

        for (const auto& config : modelConfigs) {
            // 模型文件从场景自带的models目录加载（由models.json所在目录推导）
            const string full_path = config.baseDir + config.path;
            ModelLoadTask task;
            task.path = full_path;
            task.config = config;
            task.guard = std::make_shared<LoadGuard>();
            s_Tasks.push_back(std::move(task));

            // 预注册资源（保证进度总数在加载开始前确定）
            ProgressTracker::Get().AddResource(ProgressTracker::MODEL_FILE, full_path);
            ProgressTracker::Get().AddResource(ProgressTracker::MODEL_GEOMETRY, full_path);
        }
    }

    if (DEBUG_INFO_LV > 1) std::cout << "[INITER] 待加载模型数: " << s_Tasks.size()
        << " 模式: " << (DEBUG_SYNC_MODE ? "串行(1 IO线程)" : "并行") << std::endl;

    for (auto& task : s_Tasks) PrepareTask(task);
    for (auto& task : s_Tasks) StartLoad(task);

    s_LoadBegun = true;
    return !s_Tasks.empty();
}

// 逐帧推进：消费主线程GL任务队列，统计完成数。返回是否全部完成。
bool MIL::TickLoad() {
    if (!s_LoadBegun) return true;

    int processed = 0;
    TaskQueue::ProcTasks(processed); // 消费IO线程投递的GL创建/上传任务

    size_t completed = 0;
    for (const auto& task : s_Tasks) {
        if (task.guard && task.guard->done.load()) ++completed;
    }
    s_CompletedTasks = completed;

    CheckForTimeout(s_LoadStart);

    if (glfwWindowShouldClose(WINDOW::GetWindow())) {
        // 用户关闭窗口：置取消标志让IO任务收尾，避免退出时join卡死
        s_CancelFlag.store(true);
        glfwTerminate();
        exit(EXIT_SUCCESS);
    }
    if (processed == 0) std::this_thread::sleep_for(millisec(1));
    return completed >= s_Tasks.size();
}

// 收尾阶段：收集模型、加载光源、刷新面板（主线程）
void MIL::EndLoad() {
    if (!s_LoadBegun) return;

    const auto modelsDone = steady_clock::now();
    CollectResults(s_Tasks);
    std::cout << "[PERF]   模型阶段: " << std::chrono::duration_cast<millisec>(modelsDone - s_LoadStart).count() << " ms" << std::endl;

    auto* scene = dynamic_cast<Scenes::DynamicScene*>(
        SCENE_MNG ? SCENE_MNG->GetCurrentScene() : nullptr);

    // 所有模型就绪后，以最终模型矩阵烘焙静态光追几何与材质索引
    if (scene) scene->BuildRayTracingGeometry();
    const auto rtDone = steady_clock::now();
    std::cout << "[PERF]   光追几何阶段: " << std::chrono::duration_cast<millisec>(rtDone - modelsDone).count() << " ms" << std::endl;

    if (scene) {
        const auto& info = scene->GetSceneInfo();
        for (const auto& prefab : info.prefabs) {
            if (prefab.type != "light") continue;

            string fullPath = info.resourcePath + "/" + prefab.path;
            auto lightResult = LightMng::LoadLightConfigs(fullPath);

            for (auto* light : lightResult.dirLights) scene->AddDirLight(light);
            for (auto* light : lightResult.pointLights) scene->AddPointLight(light);
            for (auto* light : lightResult.spotLights) scene->AddSpotLight(light);
            for (auto* light : lightResult.skyLights) scene->AddSkyLight(light);
            for (auto* beam : lightResult.volumBeams) scene->AddVolumBeam(beam);
        }
    }
    const auto lightsDone = steady_clock::now();
    std::cout << "[PERF]   光源阶段: " << std::chrono::duration_cast<millisec>(lightsDone - rtDone).count() << " ms" << std::endl;

    UIMng::PanelUpdate();
    const auto panelDone = steady_clock::now();
    std::cout << "[PERF]   面板阶段: " << std::chrono::duration_cast<millisec>(panelDone - lightsDone).count() << " ms" << std::endl;

    glfwSetInputMode(WINDOW::GetWindow(), GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    s_isInitPhase = false;
    const auto loadMs = std::chrono::duration_cast<millisec>(steady_clock::now() - s_LoadStart).count();
    std::cout << "[PERF] 场景资源加载总耗时: " << loadMs << " ms" << std::endl;
    if (DEBUG_INFO_LV > 1) std::cout << "---[INITER] 模型加载已完成" << std::endl;

    s_Tasks.clear();
    s_CompletedTasks = 0;
    s_LoadBegun = false;
}

void MIL::AbortLoad() {
    // 1) 置取消标志：让仍在Assimp/LOD循环里的IO任务尽快收尾。
    s_CancelFlag.store(true);

    s_Tasks.clear();
    s_CompletedTasks = 0;
    s_LoadBegun = false;
    s_isInitPhase = false;
}

float MIL::GetLoadProgress() {
    if (!s_LoadBegun) return 0.0f;

    const float tracker = ProgressTracker::Get().GetOverallProgress() * 0.95f;
    const float byModels = s_Tasks.empty()
        ? 0.0f
        : static_cast<float>(s_CompletedTasks) / static_cast<float>(s_Tasks.size()) * 0.95f;
    return std::clamp(std::max(tracker, byModels), 0.0f, 0.95f);
}

// 准备阶段（主线程）：创建Model、应用属性、创建着色器（含GL操作）
void MIL::PrepareTask(ModelLoadTask& task) {
    task.guard->model = new ::CubeDemo::Model(task.path);
    task.guard->model->InitModelAttri(task.config);
    task.guard->model->CreateShader();
}

// 启动加载：通过LoadAsync把Assimp解析投递到IO线程池，立即返回不阻塞
void MIL::StartLoad(ModelLoadTask& task) {
    const GuardPtr guard = task.guard; // 拷贝共享所有权，供在途回调持有
    guard->loader = new ML(task.path, guard->model);
    guard->loader->SetCancelFlag(&s_CancelFlag);
    guard->model->SetLoadingMarker() = true;

    const string path = task.path;
    guard->loader->LoadAsync([guard, path]() {
        const auto ms = std::chrono::duration_cast<millisec>(
            steady_clock::now() - s_ParallelStart).count();
        if (DEBUG_INFO_LV > 0) std::cout << "[PERF]   模型完成: " << path
            << " (" << ms << " ms)" << std::endl;
        guard->done.store(true);
    });
}

// 统一等待所有模型完成，主线程持续消费GL任务队列
void MIL::WaitForAll(std::vector<ModelLoadTask>& tasks, const timepoint_steady& start_time) {
    const size_t total = tasks.size();
    size_t completed = 0;

    while (completed < total) {
        int processed = 0;
        TaskQueue::ProcTasks(processed); // 消费所有模型投递的主线程GL任务

        // 统计已完成数量
        completed = 0;
        for (const auto& task : tasks) {
            if (task.guard && task.guard->done.load()) ++completed;
        }

        CheckForTimeout(start_time);

        if (glfwWindowShouldClose(WINDOW::GetWindow())) {
            s_CancelFlag.store(true);
            glfwTerminate();
            exit(EXIT_SUCCESS);
        }
        if (processed == 0) std::this_thread::sleep_for(millisec(1));
    }
}

// 按配置顺序收集到全局模型列表（保证UI顺序稳定）
void MIL::CollectResults(std::vector<ModelLoadTask>& tasks) {
    for (auto& task : tasks) {
        const GuardPtr& guard = task.guard;
        if (!guard) continue;
        // 成功：仅在未被取消且确实完成时才接收模型
        if (guard->done.load() && guard->model && !guard->failed.load()
            && !s_CancelFlag.load()) {
            MODEL_POINTERS.push_back(guard->model);
            guard->modelTransferred.store(true);
            ValidateModelData(guard->model);
            if (DEBUG_INFO_LV > 0) std::cout << "\n[INITER] 成功加载模型: " << task.path << std::endl;
        } else {
            if (DEBUG_INFO_LV > 0) std::cerr << "[INITER_ERROR] 模型加载失败或取消: " << task.path << std::endl;
        }
    }
}

void MIL::LoadSingleModel(const string& model_path, const Utils::ModelConfig& config) {

    try {
        // 创建模型实例
        ::CubeDemo::Model* model = new ::CubeDemo::Model(model_path);

        // 设置加载装填
        std::atomic<bool> model_loaded{false};

        // 创建模型加载器实例，并绑定当前函数创建的model指针
        ML model_loader(model_path, model);

        // 应用参数到模型数据上
        model->InitModelAttri(config);

        // 创建模型着色器
        model->CreateShader();

        LoadModelData(model_loaded, &model_loader, !DEBUG_SYNC_MODE);
        WaitForModelLoad(model_loaded);
        
        // 储存创建好的model指针
        MODEL_POINTERS.push_back(model);
        ValidateModelData(model);
        
        if(DEBUG_INFO_LV > 0) std::cout << "\n[INITER] 成功加载模型: " << model_path << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "[INITER_ERROR] 模型加载失败: " << model_path << " - " << e.what() << std::endl;
        
        throw; // 向上传递异常以终止初始化
    }
}

// 加载模型数据的核心逻辑
void MIL::LoadModelData(std::atomic<bool>& model_loaded, ML* model_loader, bool async_mode) {
    if (async_mode) model_loader->LoadAsync([&]{ model_loaded.store(true); });
    else model_loader->LoadSync([&]{ model_loaded.store(true); });
}

// 监控加载状态的等待循环
void MIL::WaitForModelLoad(std::atomic<bool>& model_loaded) {
    auto start_time = steady_clock::now();
    auto& tracker = Loaders::ProgressTracker::Get();
    
    while (!model_loaded.load()) {
        int processed = 0;
        TaskQueue::ProcTasks(processed);

        CheckForTimeout(start_time);

        // 检查窗口关闭
        if (glfwWindowShouldClose(WINDOW::GetWindow())) {
            glfwTerminate();
            exit(EXIT_SUCCESS);
        }
        // 无任务时让出CPU
        if (processed == 0) std::this_thread::sleep_for(millisec(10));
    }
}

// 超时检测
void MIL::CheckForTimeout(const timepoint_steady& start_time) {

    constexpr auto timeout = seconds(120);
    if (steady_clock::now() > start_time + timeout) {
        // 置取消标志，让在途IO任务尽早收尾；随后抛异常由UI走AbortLoad清理。
        s_CancelFlag.store(true);
        throw std::runtime_error("[INITER_ERROR] 模型加载超时");
    }
}

// 模型数据验证
void MIL::ValidateModelData(::CubeDemo::Model* model) {
    if (model->bounds.Rad < 0.01f) {
        std::cerr << "[INITER_ERROR] 模型包围球异常，可能未正确加载顶点数据" << std::endl;
        // 这里可以添加更多验证逻辑，比如检查顶点数量等
    }
}
} // namespace CubeDemo
