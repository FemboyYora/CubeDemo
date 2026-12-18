// include/prefabs/preset_registry.h
// 预设库数据表：7 个预制体的元数据 + 可编辑参数，取代硬编码数组。
#pragma once
#include "prefabs/geometry.h"

namespace CubeDemo::Prefabs {

enum class PresetType { Primitive, DirLight, SpotLight, PointLight, AreaLight, CustomModel };

// 一个预制体的元数据（内置项显示名走语言文件，自定义模型名来自 json）
struct PresetEntry {
    string id;             // 稳定标识
    string nameKey;        // 语言键（如 "preset.preset_0"）或直接显示名
    int category;          // 1=几何体 2=光源 3=自定义模型
    PresetType type;
    PrimitiveKind primitive; // 仅 type==Primitive 有效
    // 自定义模型（type==CustomModel）资源路径，已含前缀的完整相对路径
    string modelPath, iconPath, description;
};

// 取预制体显示名（内置走语言系统，自定义直接用 json 的 name）
string PresetName(const PresetEntry& entry);

// 可编辑参数（模型变换 + 颜色材质 + 光源强度/尺寸）
struct PresetParams {
    vec3 position = vec3(0.0f);
    bool absolutePos = false;   // false=相对相机前方偏移（UI 显示 "-"），true=绝对世界坐标
    vec3 rotation = vec3(0.0f); // 角度
    // 光源朝向（0 表示未设置）。放置时记录实际方向，避免重建时受相机朝向影响
    vec3 lightDirection = vec3(0.0f);
    vec3 scale = vec3(1.0f);
    vec4 baseColor = vec4(1.0f);
    vec3 emission = vec3(0.0f);
    float emissionStrength = 0.0f;
    float intensity = 10.0f;    // 光源强度（UI 范围 10~100，内部按 /10 换算）
    vec2 lightSize = vec2(2.0f); // 面光半宽高
};

// 全部预制体（静态表，7 项）
const std::vector<PresetEntry>& AllPresets();

// 放置：根据预制体类型 + 参数，在当前场景相机前方创建实例
// 返回是否成功
bool PlacePreset(const PresetEntry& entry, const PresetParams& params, class Camera* camera);

// 最近放置的对象（供“应用设置”修改）。放置时自动记录。
// 一个 handle 对应一个已放置实例；类型与 PresetEntry.type 一致。
struct PlacedHandle {
    PresetType type = PresetType::Primitive;
    void* object = nullptr;
    TexturePtr solidTexture = nullptr; // 仅几何体：纯色纹理，用于改色
    vec3 basePos = vec3(0.0f);         // 放置基准点（相机前方），应用位置偏移时叠加
    explicit operator bool() const { return object != nullptr; }
};

// 取最近放置的对象（无则返回空 handle）
PlacedHandle LastPlaced();

// 把当前参数应用到指定已放置对象（变换/颜色/自发光/光源强度与尺寸）
bool ApplyParams(const PlacedHandle& handle, const PresetParams& params);

// 已放置的预制体实例（供编辑面板“预制体列表”展示与编辑）
struct PlacedInstance {
    string id;          // 稳定唯一 id，如 "point_light_2"
    string name;        // 显示名，自动编号："点光"、"点光2" ...
    string typeName;    // 类型可读名，如 "点光"
    PresetType type;
    int presetIndex = 0; // 对应 AllPresets() 的下标
    PlacedHandle handle;
    PresetParams params;
    PresetParams initialParams; // 放置时的初值（供编辑页“撤销”重置）
};

// 所有已放置实例（放置时自动追加，按类型自动编号）
// 返回可写引用：编辑面板二级页面需要就地修改实例参数
std::vector<PlacedInstance>& GetInstances();
// 更新指定实例的参数（同时作用到场景对象）
bool UpdateInstance(size_t index, const PresetParams& params);
// 清空实例记录（场景切换时调用）
void ClearInstances();
// 删除实例（同时从场景中移除对象）
bool DeleteInstance(size_t index);
// 克隆实例（复制参数新建一个，名称自动编号）
bool CloneInstance(size_t index);
// 传送实例到相机前方
bool TeleportInstanceToCamera(size_t index, Camera* camera);
// 传送相机到实例位置
bool TeleportCameraToInstance(size_t index, Camera* camera);

// 场景编辑状态持久化：保存当前所有模型变换 + 预制体实例到 <sceneDir>/editor_state.json
bool SaveSceneState(const string& sceneDir);
// 载入场景编辑状态（场景基础资源加载后调用）
bool LoadSceneState(const string& sceneDir);
// 场景是否有未保存的改动
bool IsSceneDirty();
void MarkSceneDirty(bool dirty = true);
// 读取场景 data/camera.json 并重置相机到初始视角
bool ResetCameraForScene(const string& sceneDir, Camera* camera);

} // namespace CubeDemo::Prefabs
