// include/threads/task_queue.h
#pragma once
#include <condition_variable>

// 乱七八糟的别名
using Task = std::function<void()>;
using TID = std::thread::id;

namespace CubeDemo {
class TaskQueue {
public:
    // 记录运行状态（全局生命周期，主线程队列与IO队列共用同一标志）
    static std::atomic<bool> s_Running;

    // 静态方法：主线程任务队列
    static void ProcTasks(int& processed);       // 每帧有界消费，非阻塞
    static void AddTasks(Task task, bool is_high_priority = false);
    static bool IsMainThread();
    static size_t MainQueueSize();
    static void ShutdownMainQueue();

    // 实例方法
    void Push(Task task, bool isUrgent);
    Task Pop();                                  // 非阻塞取任务，队列空返回nullptr
    Task WaitPop();                              // 阻塞等待任务（供工作线程使用）
    bool Empty() const;
    float GetQueuePressure() const;
    void Shutdown();                             // 唤醒所有等待线程并停止
    size_t GetQueueSize() const;

    // 同步调用：主线程直接执行；工作线程投递到主线程队列并返回未来结果。
    // 注意：工作线程调用时会阻塞等待主线程消费，因此禁止在持有锁或主线程繁忙等待时使用。
    template<typename Func>
    static auto PushTaskSync(Func&& func);

    // 主线程ID
    inline static TID s_MainThreadId;

private:
    std::deque<Task> queue_;
    mutable std::mutex mutex_;
    std::condition_variable condition_;
    steady_clock::time_point lastEnqueueTime_;
};

}   // namespace CubeDemo

// 模板具体实现
#include "threads/task_queue.inl"
