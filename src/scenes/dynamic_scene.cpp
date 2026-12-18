// src/scenes/dynamic_scene.cpp
#include "pch.h"
#include "scenes/dynamic_scene.h"
#include "resources/model.h"
#include "managers/model.h"
#include "loaders/texture.h"

namespace CubeDemo {
    extern Managers::ModelMng* MODEL_MNG;
    extern std::vector<Model*> MODEL_POINTERS;
}

namespace CubeDemo::Scenes {

DynamicScene::DynamicScene(const SceneInfo& info) 
    : m_info(info), SceneBase(info), m_LightCount(0) {
}
void DynamicScene::Init() {
    // 初始化场景中的模型
    for (auto* model : MODEL_POINTERS) {
        model->Init();
    }
    // 初始化光源
    for (auto* light : m_dirLights) {
        light->Init();
    }
    for (auto* light : m_pointLights) {
        light->Init();
    }
    for (auto* light : m_spotLights) {
        light->Init();
    }
    for (auto* light : m_skyLights) {
        light->Init();
    }
    for (auto* light : m_areaLights) {
        light->Init();
    }
    for (auto* beam : m_volumBeams) {
        beam->Init();
    }
}

void DynamicScene::Render(GLFWwindow* window, Camera* camera) {

    // 视口设置
    glViewport(0, 0, WINDOW::GetWidth(), WINDOW::GetHeight());
    
    // 清除缓冲区
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    // 体积光沿用第一个聚光（体积光本身只取一个作为来源）
    SL* spotLight = m_spotLights.empty() ? nullptr : m_spotLights[0];

    // 渲染所有模型（传入全部光源，支持多光源）
    if (!MODEL_POINTERS.empty()) {
        for (auto* model : MODEL_POINTERS) {
            // 先激活着色器并设置uniform，再绘制网格。
            // Mesh::Draw中的glUniform1i只作用于当前激活的program，
            // 先绘制后设置会让纹理单元绑定到错误的着色器上。
            model->UseShaders(
                camera,
                m_dirLights, m_spotLights, m_pointLights, m_skyLights, m_areaLights
            );
            model->DrawCall(camera);
        }
    }

    if(spotLight == nullptr || m_volumBeams.empty()) return;
    // 渲染体积光
    for (auto* beam : m_volumBeams) {
        if(beam == nullptr || beam->VolumShader == nullptr) continue;
        beam->Render(camera, spotLight);
    }
}

void DynamicScene::Cleanup() {
    // 光追静态快照独立于GL资源，先释放；旧场景对象会继续驻留在SceneMng中
    m_rtScene.Clear();

    // 清理模型 - 确保正确释放模型资源
    MODEL_MNG->RmvAllModels();

    // 清理光源
    for (auto* light : m_dirLights) {
        if (light) {
            delete light;
        }
    }
    m_dirLights.clear();
    
    for (auto* light : m_pointLights) {
        if (light) {
            delete light;
        }
    }
    m_pointLights.clear();
    
    for (auto* light : m_spotLights) {
        if (light) {
            delete light;
        }
    }
    m_spotLights.clear();
    
    for (auto* light : m_skyLights) {
        if (light) {
            delete light;
        }
    }
    m_skyLights.clear();

    // 清理面光
    for (auto* light : m_areaLights) {
        if (light) delete light;
    }
    m_areaLights.clear();

    // 清理体积光
    for (auto* beam : m_volumBeams) {
        if (beam) {
            delete beam;
        }
    }
    m_volumBeams.clear();

    m_LightCount = 0; 
    // 额外清理：确保纹理缓存也被清理
    TL::ClearCache();
}

// 模型全部收集完成后，烘焙静态场景的世界空间三角形与材质索引
void DynamicScene::BuildRayTracingGeometry() {
    m_rtScene.Build(MODEL_POINTERS);
}

// 添加模型
void DynamicScene::AddModel(::CubeDemo::Model* model) { MODEL_POINTERS.push_back(model); }
// 添加方向光
void DynamicScene::AddDirLight(Prefabs::DirLight* light) { m_dirLights.push_back(light); m_LightCount++; }
// 添加点光源
void DynamicScene::AddPointLight(Prefabs::PointLight* light) { m_pointLights.push_back(light); m_LightCount++; }
// 添加聚光灯
void DynamicScene::AddSpotLight(Prefabs::SpotLight* light) { m_spotLights.push_back(light); m_LightCount++; }
// 添加天空光
void DynamicScene::AddSkyLight(Prefabs::SkyLight* light) { m_skyLights.push_back(light); m_LightCount++; }
// 添加面光
void DynamicScene::AddAreaLight(Prefabs::AreaLight* light) { m_areaLights.push_back(light); m_LightCount++; }
// 按指针移除任意类型光源（预制体删除用）
void DynamicScene::RemoveLight(void* light) {
    auto eraseFrom = [light](auto& vec) {
        auto it = std::find(vec.begin(), vec.end(), light);
        if (it != vec.end()) { vec.erase(it); return true; }
        return false;
    };
    if (eraseFrom(m_dirLights)) { m_LightCount--; return; }
    if (eraseFrom(m_pointLights)) { m_LightCount--; return; }
    if (eraseFrom(m_spotLights)) { m_LightCount--; return; }
    if (eraseFrom(m_skyLights)) { m_LightCount--; return; }
    if (eraseFrom(m_areaLights)) { m_LightCount--; return; }
}
// 添加体积光
void DynamicScene::AddVolumBeam(Prefabs::VolumBeam* beam) { m_volumBeams.push_back(beam); m_LightCount++; }

} // namespace CubeDemo::Scenes
