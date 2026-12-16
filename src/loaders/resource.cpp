// src/loaders/resource.cpp
#include "pch.h"
#include "loaders/resource.h"

// 别名
using RL = CubeDemo::Loaders::Resource;
using DTS = CubeDemo::Diagnostic::ThreadState;

namespace CubeDemo {

extern unsigned int DEBUG_INFO_LV;

// 静态成员初始化
std::atomic<bool> RL::s_Running = false;
std::atomic<int> RL::s_ActiveTasks = 0;
std::vector<std::thread> RL::s_IOThreads;
TaskQueue RL::s_IOQueue;
TaskQueue RL::s_GPUQueue;

// 初始化
void RL::Init(int ioThreads) {
    s_Running = true;
    if(DEBUG_INFO_LV > 1) std::cout << "[THREAD] 正在启动" << ioThreads << "个IO线程...\n";
    for(int i=0; i<ioThreads; ++i) {

        s_IOThreads.emplace_back([]{
            // Diagnostic记录
            auto& diag = Diagnostic::Get();
            const auto tid = std::this_thread::get_id();
            diag.ReportThreadState(tid, DTS::Created);

            // 线程启动运行循环
            RunningLoop(diag, tid);
        });
    }
}
bool RL::IsIOThread() {
    const TID tid = std::this_thread::get_id();
    // s_IOThreads只在Init / Shutdown阶段变动，加载期间读取是安全的
    for (const auto& thread : s_IOThreads) {
        if (thread.get_id() == tid) return true;
    }
    return false;
}

// s_Running = true时循环执行
void RL::RunningLoop(Diagnostic& diag, const TID& tid) {
    while (s_Running) {
        // 阻塞等待任务（由条件变量唤醒，无任务时不占用CPU）
        diag.ReportThreadState(tid, DTS::Waiting);
        auto task = s_IOQueue.WaitPop();
        if (!task) {
            // s_Running变为false或队列被关闭
            if (!s_Running) break;
            continue;
        }

        // 处理任务
        diag.ReportThreadState(tid, DTS::Running);
        ++s_ActiveTasks;
        try {
            if (DEBUG_INFO_LV > 1) std::cout << "IO线程ID: " << tid << " 处理任务..." << std::endl;
            task();
        } catch (const std::exception& e) {
            if (DEBUG_INFO_LV > 0) std::cerr << "[THREAD] 任务处理失败: " << e.what() << std::endl;
        } catch (...) {
            if (DEBUG_INFO_LV > 0) std::cerr << "[THREAD] 任务处理未知异常" << std::endl;
        }
        --s_ActiveTasks;
    }
    diag.ReportThreadState(tid, DTS::Terminated);
    if (DEBUG_INFO_LV > 1) std::cout << "[THREAD] IO线程退出 ID:" << tid << std::endl;
}

void RL::Shutdown() {
    if (!s_Running.exchange(false)) return;

    // 通知全局运行标志，使所有WaitPop能及时退出
    TaskQueue::s_Running = false;

    // 唤醒并清空IO队列（丢弃的任务所关联的promise会收到broken_promise，等待方不会永久阻塞）
    s_IOQueue.Shutdown();
    s_GPUQueue.Shutdown();

    // 唤醒主线程队列中可能的等待者并清空
    TaskQueue::ShutdownMainQueue();

    // 给在途IO任务有限时间响应协作式取消标志（由ModelIniter/Cleanup置位）。
    // 若超时仍未收尾（例如卡在不可中断的Assimp ReadFile），则detach，
    // 避免join永久阻塞导致关闭程序未响应。进程即将退出，detach是安全兜底。
    constexpr auto kGrace = std::chrono::milliseconds(1500);
    const auto deadline = steady_clock::now() + kGrace;
    while (s_ActiveTasks.load() > 0 && steady_clock::now() < deadline) {
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }

    const bool tasksStillRunning = s_ActiveTasks.load() > 0;
    if (tasksStillRunning && DEBUG_INFO_LV > 0)
        std::cerr << "[THREAD] 警告: " << s_ActiveTasks.load()
                  << " 个 IO 任务未在宽限期内退出，将 detach 线程以避免卡死" << std::endl;

    for (auto& thread : s_IOThreads) {
        if (!thread.joinable()) continue;
        if (tasksStillRunning) thread.detach();
        else thread.join();
    }
    s_IOThreads.clear();

    if (DEBUG_INFO_LV > 1) std::cout << "[THREAD] IO 线程池已关闭" << std::endl;
}
}
