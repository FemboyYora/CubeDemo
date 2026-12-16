// include/loaders/model.h
#pragma once
#include "loaders/material.h"

using ModelLoadCallback = std::function<void()>;  // 模型加载回调

namespace CubeDemo {

// Loader:Model类
class Loaders::Model : public Loaders::Material {
private:
    ::CubeDemo::Model* m_owner;
    const string Rawpath;

    // 协作式取消标志：由ModelIniter持有，超时/退出时置位，让在途IO任务尽快收尾。
    // 裸指针，其生命周期由ModelIniter保证长于所有loader；nullptr表示不检查。
    std::atomic<bool>* m_CancelFlag = nullptr;

    bool IsCancelled() const {
        return m_CancelFlag && m_CancelFlag->load(std::memory_order_relaxed);
    }

    // 记录已打印的复用路径
    static std::unordered_set<string> m_PrintedPaths;
    static std::mutex m_PrintMutex;
    int CountNodes(aiNode* node);
    void ProcNode(aiNode* node, const aiScene* scene, int& processedNodes, int totalNodes);
    Mesh ProcMesh(aiMesh* mesh, const aiScene* scene);

public:
    Model(const string& path, ::CubeDemo::Model* model);
    // 绑定外部取消标志（必须在投递IO任务之前调用）
    void SetCancelFlag(std::atomic<bool>* flag) { m_CancelFlag = flag; }
    void LoadAsync(ModelLoadCallback cb); // 模型加载回调
    void LoadSync(ModelLoadCallback cb); // 同步加载模型
    void LoadModel(const string& path); // 加载模型（内部会检查取消标志）
};
}   // namespace CubeDemo
