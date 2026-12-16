// include/loaders/resource.h
#pragma once
#include "loaders/fwd.h"
#include "threads/task_queue.h"

namespace CubeDemo {

class Loaders::Resource {
public:
    static void Init(int ioThreads = 2);
    static void Shutdown();
    static void RunningLoop(Diagnostic& diag, const TID& tid);
    // 当前线程是否属于IO线程池（用于避免单线程模式下的任务自等待）
    static bool IsIOThread();
    static size_t IOThreadCount() { return s_IOThreads.size(); }

    // CPU任务
    template<typename F>
    static auto EnqueueIOJob(F&& f) -> std::future<decltype(f())>;

    // GPU任务专用（需在主线程执行）
    template<typename F>
    static auto EnqueueGPUJob(F&& f) -> std::future<decltype(f())>;
    
private:
    static std::atomic<bool> s_Running;
    static std::atomic<int> s_ActiveTasks;   // 当前正在执行的IO任务数（供退出时有限等待）
    static std::vector<std::thread> s_IOThreads;
    static TaskQueue s_IOQueue;  // 用于IO密集型任务
    static TaskQueue s_GPUQueue; // 用于GPU资源创建
};
}
// 模板实现
#include "loaders/resource.inl"
