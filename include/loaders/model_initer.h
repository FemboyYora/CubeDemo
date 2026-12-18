// include/loaders/model_initer.h
#pragma once
#include "utils/json_config.h"

namespace CubeDemo {
class Model;
}

namespace CubeDemo::Loaders {
class Model;
using ML = ::CubeDemo::Loaders::Model;

class ModelIniter {
public:
    inline static bool s_isInitPhase = false;

    // 一次性阻塞加载（保留给 -testload / 无UI的启动阶段使用）
    static void InitModels();

    /* ---------- 可分帧推进的加载接口（加载条用，全部在主线程调用） ---------- */
    static bool BeginLoad();
    static bool TickLoad();
    static void EndLoad();
    static void AbortLoad();
    static float GetLoadProgress();
    // 置位全局取消标志（退出/强制中止在途IO任务时调用）
    static void CancelAll() { s_CancelFlag.store(true); }
    // 按需加载单个预制体模型（放置自定义模型预制体时调用）
    static void LoadPrefabModel(const string& objPath, const Utils::ModelConfig& config);

private:
    // 加载任务共享守卫：由主线程s_Tasks与在途回调/IO任务共同持有。
    // 这样即使超时后s_Tasks.clear()，仍在飞行的回调也持有shared_ptr，
    // 对象不会被提前销毁 —— 消除悬空指针；最后一个持有者统一释放资源 —— 消除泄漏。
    struct LoadGuard {
        ::CubeDemo::Model* model = nullptr;   // 成功时转移给全局MODEL_POINTERS
        ML* loader = nullptr;                 // 始终由guard析构释放
        std::atomic<bool> done{false};
        std::atomic<bool> failed{false};
        std::atomic<bool> modelTransferred{false}; // 成功转移后置位，避免重复delete

        ~LoadGuard(); // 定义于model_initer.cpp（Model在此处为完整类型，delete才能调用析构）
    };
    using GuardPtr = std::shared_ptr<LoadGuard>;

    // 单个模型的加载任务（存放在s_Tasks中，可安全移动）
    struct ModelLoadTask {
        string path;
        Utils::ModelConfig config;
        GuardPtr guard;
    };

    // 全局协作式取消标志：超时/中止/退出时置位，在途IO任务尽早收尾。
    // 静态存储期，生命周期长于所有loader的裸指针绑定。
    inline static std::atomic<bool> s_CancelFlag{false};

    static void PrepareTask(ModelLoadTask& task);
    static void StartLoad(ModelLoadTask& task);
    static void WaitForAll(std::vector<ModelLoadTask>& tasks, const timepoint_steady& start_time);
    static void CollectResults(std::vector<ModelLoadTask>& tasks);
    static void CheckForTimeout(const timepoint_steady& start_time);
    static void ValidateModelData(::CubeDemo::Model* model);
    static void LoadSingleModel(const string& model_path, const Utils::ModelConfig& config);
    // 旧的单模型加载接口（保留兼容）
    static void LoadModelData(std::atomic<bool>& model_loaded, ML* model_loader, bool async_mode);
    static void WaitForModelLoad(std::atomic<bool>& model_loaded);

    inline static std::vector<ModelLoadTask> s_Tasks;
    inline static size_t s_CompletedTasks = 0;
    inline static timepoint_steady s_LoadStart{};
    inline static bool s_LoadBegun = false;
};
}   // namespace CubeDemo

using MIL = CubeDemo::Loaders::ModelIniter;
