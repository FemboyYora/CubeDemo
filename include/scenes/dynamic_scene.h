// include/scenes/dynamic_scene.h
#pragma once
#include "scenes/base.h"
#include "graphics/rt_scene.h"

namespace CubeDemo::Scenes {

class DynamicScene : public SceneBase {
public:
    // 构造函数，接受一个SceneInfo参数
    DynamicScene(const SceneInfo& info);
    
     // 实现纯虚函数
    // 初始化场景
    void Init() override;
    // 渲染场景
    void Render(GLFWwindow* window, Camera* camera) override;
    // 清理场景
    void Cleanup() override;
    
    // 获取场景信息
    const SceneInfo& GetSceneInfo() const { return m_info; }
    // 静态场景世界空间光追几何与材质索引快照
    void BuildRayTracingGeometry();
    const RT::StaticScene& GetRayTracingScene() const { return m_rtScene; }
    const unsigned int GetLightCount() const { return m_LightCount; }
    // 获取方向光
    const std::vector<Prefabs::DirLight*>& GetDirLights() const { return m_dirLights; }
    // 获取点光源
    const std::vector<Prefabs::PointLight*>& GetPointLights() const { return m_pointLights; }
    // 获取聚光灯
    const std::vector<Prefabs::SpotLight*>& GetSpotLights() const { return m_spotLights; }
    // 获取天空光
    const std::vector<Prefabs::SkyLight*>& GetSkyLights() const { return m_skyLights; }
    // 获取面光
    const std::vector<Prefabs::AreaLight*>& GetAreaLights() const { return m_areaLights; }
    // 获取体积光
    const std::vector<Prefabs::VolumBeam*>& GetVolumBeams() const { return m_volumBeams; }

    // 添加模型
    void AddModel(::CubeDemo::Model* model);
    // 添加方向光
    void AddDirLight(Prefabs::DirLight* light);
    // 添加点光源
    void AddPointLight(Prefabs::PointLight* light);
    // 添加聚光灯
    void AddSpotLight(Prefabs::SpotLight* light);
    // 添加天空光
    void AddSkyLight(Prefabs::SkyLight* light);
    // 添加面光
    void AddAreaLight(Prefabs::AreaLight* light);
    // 按指针移除任意类型光源（预制体删除用）
    void RemoveLight(void* light);
    // 添加体积光
    void AddVolumBeam(Prefabs::VolumBeam* beam);
private:
    // 场景信息
    SceneInfo m_info;
    std::vector<Prefabs::DirLight*> m_dirLights;
    std::vector<Prefabs::PointLight*> m_pointLights;
    std::vector<Prefabs::SpotLight*> m_spotLights;
    std::vector<Prefabs::SkyLight*> m_skyLights;
    std::vector<Prefabs::AreaLight*> m_areaLights;
    std::vector<Prefabs::VolumBeam*> m_volumBeams;
    unsigned int m_LightCount;
    RT::StaticScene m_rtScene;
};

} // namespace CubeDemo::Scenes
