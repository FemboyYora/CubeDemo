// include/threads/task_queue.inl

#pragma once

namespace CubeDemo {

template<typename Func>
auto TaskQueue::PushTaskSync(Func&& func) {
    using R = std::invoke_result_t<Func>;

    // 主线程：直接执行（可安全进行OpenGL操作）
    if (IsMainThread()) {
        return func();
    }

    /*  工作线程：绝不投递后阻塞等待主线程队列，否则会与此刻可能正在
        join / 等待该工作线程的主线程形成互等死锁。
        这里改为在当前工作线程直接执行函数。
    
        重要：调用方必须保证传入的函数不依赖主线程GL上下文；
        需要GL的操作请改用TaskQueue::AddTasks() 投递到主线程队列。
    */
    return func();
}

}   // namespace CubeDemo
