// src/resources/texture.cpp
#include "pch.h"
#include "resources/texture.h"
#include "threads/task_queue.h"

namespace CubeDemo {

Texture::Texture()
    : ID(0),
      m_Valid(true),
      State(LoadState::Init),
      m_RetryCount(0) {}

Texture::~Texture() {
    // 在主线程释放OpenGL资源；工作线程析构时改为投递（非阻塞，避免死锁）
    GLuint id = ID.exchange(0);
    if (id == 0) return;

    auto deleteGL = [id]() { glDeleteTextures(1, &id); };
    if (TaskQueue::IsMainThread()) {
        deleteGL();
    } else {
        // 捕获id值而非this，避免悬空指针；删除延后到主线程帧执行
        TaskQueue::AddTasks(deleteGL, false);
    }
}

void Texture::Bind(unsigned int slot = 0) const {
    if(!TaskQueue::IsMainThread()) {
        throw std::runtime_error("纹理绑定必须在主线程!");
    }
    
    if(!m_Valid.load(std::memory_order_acquire)) {
        glBindTexture(GL_TEXTURE_2D, 0);
        return;
    }
    
    GLuint current_id = ID.load(); // 原子加载
    glActiveTexture(GL_TEXTURE0 + slot);
    glBindTexture(GL_TEXTURE_2D, current_id);
}

void Texture::MarkValid(bool valid) {
    m_Valid.store(valid, std::memory_order_release);
    // 状态同步
    if (!valid) State.store(LoadState::Failed);
}

}   // namespace CubeDemo