// src/prefabs/preset_registry.cpp
#include "pch.h"
#include "prefabs/preset_registry.h"
#include "prefabs/prefab_factory.h"
#include "managers/scene.h"
#include "managers/model_getter.h"
#include "scenes/dynamic_scene.h"
#include "resources/mesh.h"
#include "resources/material.h"
#include "resources/lang.h"
#include "loaders/model_initer.h"

namespace CubeDemo {
    extern Managers::SceneMng* SCENE_MNG;
    extern std::vector<Model*> MODEL_POINTERS;
}

namespace CubeDemo::Prefabs {

namespace fs = std::filesystem;

string PresetName(const PresetEntry& entry) {
    // 内置项用语言键（以 "preset." 开头），自定义模型直接用 json 的 name
    if (entry.nameKey.rfind("preset.", 0) == 0) return L(entry.nameKey.c_str());
    return entry.nameKey;
}

// 扫描 resources/prefabs 下的自定义模型预制体（只读 json 元数据，不加载模型资源）
static void ScanCustomPresets(std::vector<PresetEntry>& presets) {
    const fs::path root(PREFAB_PATH);
    std::error_code ec;
    if (!fs::exists(root, ec) || !fs::is_directory(root, ec)) return;

    for (const auto& dir : fs::directory_iterator(root, ec)) {
        if (ec) break;
        if (!dir.is_directory(ec)) continue;

        const fs::path dirPath = dir.path();
        const string dirName = dirPath.filename().string();

        // 找配置文件：优先 <目录名>.json，否则取目录内第一个 json
        fs::path configPath;
        const fs::path preferred = dirPath / (dirName + ".json");
        if (fs::exists(preferred, ec)) configPath = preferred;
        else {
            for (const auto& f : fs::directory_iterator(dirPath, ec)) {
                if (f.is_regular_file(ec) && f.path().extension() == ".json") {
                    configPath = f.path();
                    break;
                }
            }
        }
        if (configPath.empty()) continue;

        // 解析 json
        std::ifstream ifs(configPath);
        if (!ifs.is_open()) continue;
        nlohmann::json j;
        try { ifs >> j; } catch (...) { continue; }

        const string id = j.value("id", dirName);
        const string type = j.value("type", string("prefab.model.") + dirName);
        const string name = j.value("name", id);
        const string relPath = j.value("path", id + ".obj");
        const string iconRel = j.value("icon_path", string("icon.png"));
        const string desc = j.value("description", "");

        // 必须有 obj 文件才作为有效预制体
        if (!fs::exists(dirPath / relPath, ec)) continue;

        PresetEntry e;
        e.id = id;
        e.nameKey = name;
        e.category = 3; // 自定义模型
        e.type = PresetType::CustomModel;
        e.modelPath = (dirPath / relPath).generic_string();
        e.iconPath = fs::exists(dirPath / iconRel, ec) ? (dirPath / iconRel).generic_string() : string();
        e.description = desc;
        presets.push_back(std::move(e));
    }
}

const std::vector<PresetEntry>& AllPresets() {
    static const std::vector<PresetEntry> presets = []{
        std::vector<PresetEntry> v = {
            {"cube",        "preset.preset_0", 1, PresetType::Primitive, PrimitiveKind::Cube},
            {"sphere",      "preset.preset_1", 1, PresetType::Primitive, PrimitiveKind::Sphere},
            {"tetrahedron", "preset.preset_2", 1, PresetType::Primitive, PrimitiveKind::Tetrahedron},
            {"dir_light",   "preset.preset_3", 2, PresetType::DirLight,   PrimitiveKind::Cube},
            {"spot_light",  "preset.preset_4", 2, PresetType::SpotLight,  PrimitiveKind::Cube},
            {"point_light", "preset.preset_5", 2, PresetType::PointLight, PrimitiveKind::Cube},
            {"area_light",  "preset.preset_6", 2, PresetType::AreaLight,  PrimitiveKind::Cube},
        };
        ScanCustomPresets(v); // 追加 prefabs 目录里的自定义模型（仅元数据，懒加载）
        return v;
    }();
    return presets;
}

// 场景是否有未保存的改动
static bool s_Dirty = false;
bool IsSceneDirty() { return s_Dirty; }
void MarkSceneDirty(bool dirty) { s_Dirty = dirty; }

// 最近放置的对象（供“应用设置”修改）
static PlacedHandle s_LastPlaced;
// 所有已放置的实例（供编辑面板预制体列表）
static std::vector<PlacedInstance> s_Instances;

PlacedHandle LastPlaced() { return s_LastPlaced; }
std::vector<PlacedInstance>& GetInstances() { return s_Instances; }
void ClearInstances() { s_Instances.clear(); s_LastPlaced = PlacedHandle{}; }

bool UpdateInstance(size_t index, const PresetParams& params) {
    if (index >= s_Instances.size()) return false;
    if (!ApplyParams(s_Instances[index].handle, params)) return false;
    s_Instances[index].params = params;
    s_Dirty = true;
    return true;
}

// 相机前方固定距离取放置点
static vec3 PlacePoint(Camera* camera, const vec3& paramPos) {
    if (!camera) return paramPos;
    return camera->Position + camera->direction.front * 4.0f + paramPos;
}

// 由欧拉角(度)计算朝向：默认朝 -Z，旋转 Y(水平) 与 X(俯仰)
static vec3 RotationToDirection(const vec3& rotationDeg) {
    vec3 r = glm::radians(rotationDeg);
    vec3 dir = vec3(0.0f, 0.0f, -1.0f);
    dir = glm::rotateX(dir, r.x);
    dir = glm::rotateY(dir, r.y);
    dir = glm::rotateZ(dir, r.z);
    return glm::normalize(dir);
}

// 光源朝向：旋转角为 0 时用相机前方，否则用旋转角计算
static vec3 LightDirection(const vec3& rotationDeg, Camera* camera) {
    if (rotationDeg.x == 0.0f && rotationDeg.y == 0.0f && rotationDeg.z == 0.0f)
        return camera ? camera->direction.front : vec3(0.0f, -1.0f, 0.0f);
    return RotationToDirection(rotationDeg);
}

bool PlacePreset(const PresetEntry& entry, const PresetParams& p, Camera* camera) {
    auto* scene = SCENE_MNG ? SCENE_MNG->GetCurrentScene() : nullptr;
    auto* dyn = dynamic_cast<Scenes::DynamicScene*>(scene);
    if (!dyn) {
        std::cerr << "[Preset] 当前没有可编辑的场景" << std::endl;
        return false;
    }
    const vec3 basePos = camera ? (camera->Position + camera->direction.front * 4.0f) : vec3(0.0f);
    // 绝对坐标模式直接用 position，否则按相机前方偏移
    const vec3 pos = p.absolutePos ? p.position : (basePos + p.position);
    const float intenScale = p.intensity / 10.0f; // UI 10~100 -> 1.0~10.0
    // 光源朝向：优先用保存的实际方向；未设置时才按旋转/相机计算
    const vec3 finalDir = (p.lightDirection.x == 0.0f && p.lightDirection.y == 0.0f && p.lightDirection.z == 0.0f)
                        ? LightDirection(p.rotation, camera) : glm::normalize(p.lightDirection);

    switch (entry.type) {
        case PresetType::Primitive: {
            const vec3 emission = vec3(p.emission) * p.emissionStrength;
            TexturePtr tex = nullptr;
            // 继承场景中第一个模型的着色器，使预制体光照与场景一致
            ::CubeDemo::Model* shaderSource = MODEL_POINTERS.empty() ? nullptr : MODEL_POINTERS[0];
            auto* model = SpawnPrimitive(entry.primitive, pos, p.rotation, p.scale,
                                         vec3(p.baseColor), p.baseColor.a, emission, &tex,
                                         shaderSource);
            if (!model) return false;
            std::cout << "[Preset] 放置 " << entry.id
                      << " 颜色(" << p.baseColor.r << "," << p.baseColor.g << "," << p.baseColor.b
                      << "," << p.baseColor.a << ")"
                      << " 自发光(" << emission.r << "," << emission.g << "," << emission.b << ")"
                      << " 位置(" << pos.x << "," << pos.y << "," << pos.z << ")" << std::endl;
            s_LastPlaced = PlacedHandle{entry.type, model, tex, basePos};
            break;
        }
        case PresetType::DirLight: {
            auto* light = new DL();
            light->name = "方向光";
            light->position = pos;
            light->direction = finalDir;
            light->color = vec3(p.baseColor);
            light->ambient = vec3(0.1f) * intenScale;
            light->diffuse = vec3(p.baseColor) * intenScale;
            light->specular = vec3(0.3f);
            light->intensity = intenScale;
            light->sourceRadius = 0.5f;
            light->sourceSoftness = 0.2f;
            light->atmosphereThickness = 0.5f;
            light->skyColor = vec3(0.4f, 0.6f, 0.8f);
            light->Init();
            dyn->AddDirLight(light);
            s_LastPlaced = PlacedHandle{entry.type, light, nullptr, basePos};
            break;
        }
        case PresetType::SpotLight: {
            auto* light = new SL();
            light->name = "聚光";
            light->position = pos;
            light->direction = finalDir;
            light->color = vec3(p.baseColor);
            light->ambient = vec3(0.05f) * intenScale;
            light->diffuse = vec3(p.baseColor) * intenScale;
            light->specular = vec3(0.3f);
            light->intensity = intenScale;
            light->constant = 1.0f;
            light->linear = 0.09f;
            light->quadratic = 0.032f;
            light->cutOff = 15.0f;
            light->outerCutOff = 25.0f;
            light->Init();
            dyn->AddSpotLight(light);
            s_LastPlaced = PlacedHandle{entry.type, light, nullptr, basePos};
            break;
        }
        case PresetType::PointLight: {
            auto* light = new PL();
            light->name = "点光";
            light->position = pos;
            light->direction = finalDir;
            light->color = vec3(p.baseColor);
            light->ambient = vec3(0.05f) * intenScale;
            light->diffuse = vec3(p.baseColor) * intenScale;
            light->specular = vec3(0.3f);
            light->intensity = intenScale;
            light->constant = 1.0f;
            light->linear = 0.09f;
            light->quadratic = 0.032f;
            light->Init();
            dyn->AddPointLight(light);
            s_LastPlaced = PlacedHandle{entry.type, light, nullptr, basePos};
            break;
        }
        case PresetType::AreaLight: {
            auto* light = new AL();
            light->name = "面光";
            light->position = pos;
            light->direction = finalDir;
            light->right = camera ? camera->direction.right : vec3(1.0f, 0.0f, 0.0f);
            light->up = camera ? camera->direction.up : vec3(0.0f, 1.0f, 0.0f);
            light->halfSize = p.lightSize;
            light->color = vec3(p.baseColor);
            light->intensity = intenScale;
            light->Init();
            dyn->AddAreaLight(light);
            s_LastPlaced = PlacedHandle{entry.type, light, nullptr, basePos};
            break;
        }
        case PresetType::CustomModel: {
            // 按需加载自定义模型预制体（元数据已在启动时扫描，资源此时才加载）
            Utils::ModelConfig cfg;
            cfg.id = entry.id + "_" + std::to_string(reinterpret_cast<uintptr_t>(&entry));
            cfg.name = PresetName(entry);
            cfg.type = entry.id; // 用于实例类型标识
            cfg.path = entry.modelPath;
            cfg.icon_path = entry.iconPath;
            cfg.description = entry.description;
            cfg.position = pos;
            cfg.rotation = glm::degrees(p.rotation);
            cfg.scale = p.scale;
            // 继承场景着色器
            if (!MODEL_POINTERS.empty() && MODEL_POINTERS[0]) {
                cfg.vsh_path = MODEL_POINTERS[0]->GetVshPath();
                cfg.fsh_path = MODEL_POINTERS[0]->GetFshPath();
            }
            const size_t before = MODEL_POINTERS.size();
            Loaders::ModelIniter::LoadPrefabModel(entry.modelPath, cfg);
            if (MODEL_POINTERS.size() <= before) return false;
            auto* model = MODEL_POINTERS.back();
            s_LastPlaced = PlacedHandle{entry.type, model, nullptr, basePos};
            break;
        }
    }
    if (!s_LastPlaced) return false;

    // 追加实例记录（按类型自动编号）
    static int s_InstanceCounter = 0;
    // 类型名用引擎风格标识（与模型的 model.character 一致），显示名另存中文
    string typeId;
    if (entry.type == PresetType::Primitive) {
        typeId = "prefab.geometry." + entry.id;
    } else if (entry.type == PresetType::CustomModel) {
        typeId = "prefab.model." + entry.id;
    } else {
        const char* sub = entry.type == PresetType::DirLight ? "dir" :
                          entry.type == PresetType::SpotLight ? "spot" :
                          entry.type == PresetType::PointLight ? "point" : "area";
        typeId = string("prefab.light.") + sub;
    }
    const string typeName = typeId;
    // 统计同类型已有数量以生成 "点光"、"点光2" ...（显示名用中文）
    int sameTypeCount = 0;
    for (const auto& inst : s_Instances) if (inst.type == entry.type) ++sameTypeCount;
    const string displayName = PresetName(entry);
    string name = displayName + (sameTypeCount == 0 ? "" : std::to_string(sameTypeCount + 1));
    PlacedInstance inst;
    inst.id = entry.id + "_" + std::to_string(++s_InstanceCounter);
    inst.name = name;
    inst.typeName = typeName;
    inst.type = entry.type;
    inst.presetIndex = static_cast<int>(&entry - AllPresets().data());
    inst.handle = s_LastPlaced;
    // 编辑面板显示/编辑的是真实世界坐标，不能用相对相机的偏移量
    PresetParams stored = p;
    stored.position = pos;
    stored.absolutePos = true;
    if (entry.type != PresetType::Primitive && entry.type != PresetType::CustomModel) stored.lightDirection = finalDir;
    inst.params = stored;
    inst.initialParams = stored;
    s_Instances.push_back(std::move(inst));
    s_Dirty = true;
    return true;
}

bool ApplyParams(const PlacedHandle& handle, const PresetParams& p) {
    if (!handle) return false;
    const vec3 emission = vec3(p.emission) * p.emissionStrength;
    const float intenScale = p.intensity / 10.0f;
    const vec3 newPos = p.absolutePos ? p.position : (handle.basePos + p.position);
    const bool hasDir = !(p.lightDirection.x == 0.0f && p.lightDirection.y == 0.0f && p.lightDirection.z == 0.0f);
    const vec3 applyDir = hasDir ? glm::normalize(p.lightDirection) : LightDirection(p.rotation, nullptr);

    switch (handle.type) {
        case PresetType::Primitive:
        case PresetType::CustomModel: {
            auto* model = static_cast<::CubeDemo::Model*>(handle.object);
            // 位置 = 放置基准点 + 当前参数偏移（不随相机移动而跳变）
            model->SetTransform(newPos, glm::radians(p.rotation), p.scale);
            // 颜色：更新纯色纹理
            if (handle.solidTexture) {
                UpdateSolidTexture(handle.solidTexture, vec3(p.baseColor), p.baseColor.a);
            }
            // 自发光：更新所有顶点的 emitColor
            for (auto& mesh : model->GetMeshes()) {
                mesh.UpdateEmitColor(emission);
                if (auto mat = mesh.GetMaterial()) mat->emission = emission;
            }
            return true;
        }
        case PresetType::DirLight: {
            auto* light = static_cast<DL*>(handle.object);
            light->position = newPos;
            light->direction = applyDir;
            light->color = vec3(p.baseColor);
            light->ambient = vec3(0.1f) * intenScale;
            light->diffuse = vec3(p.baseColor) * intenScale;
            light->intensity = intenScale;
            return true;
        }
        case PresetType::SpotLight: {
            auto* light = static_cast<SL*>(handle.object);
            light->position = newPos;
            light->direction = applyDir;
            light->color = vec3(p.baseColor);
            light->ambient = vec3(0.05f) * intenScale;
            light->diffuse = vec3(p.baseColor) * intenScale;
            light->intensity = intenScale;
            return true;
        }
        case PresetType::PointLight: {
            auto* light = static_cast<PL*>(handle.object);
            light->position = newPos;
            light->direction = applyDir;
            light->color = vec3(p.baseColor);
            light->ambient = vec3(0.05f) * intenScale;
            light->diffuse = vec3(p.baseColor) * intenScale;
            light->intensity = intenScale;
            return true;
        }
        case PresetType::AreaLight: {
            auto* light = static_cast<AL*>(handle.object);
            light->position = newPos;
            light->direction = applyDir;
            light->color = vec3(p.baseColor);
            light->intensity = intenScale;
            light->halfSize = p.lightSize;
            return true;
        }
    }
    return false;
}

bool DeleteInstance(size_t index) {
    if (index >= s_Instances.size()) return false;
    auto& inst = s_Instances[index];
    if (inst.handle.type == PresetType::Primitive || inst.handle.type == PresetType::CustomModel) {
        if (inst.handle.object) static_cast<::CubeDemo::Model*>(inst.handle.object)->Delete();
    } else {
        auto* dyn = dynamic_cast<Scenes::DynamicScene*>(
            SCENE_MNG ? SCENE_MNG->GetCurrentScene() : nullptr);
        if (dyn && inst.handle.object) dyn->RemoveLight(inst.handle.object);
    }
    if (index == 0 || s_LastPlaced.object == inst.handle.object) s_LastPlaced = PlacedHandle{};
    s_Instances.erase(s_Instances.begin() + index);
    s_Dirty = true;
    return true;
}

bool CloneInstance(size_t index) {
    if (index >= s_Instances.size()) return false;
    const auto& inst = s_Instances[index];
    if (inst.presetIndex < 0 || inst.presetIndex >= (int)AllPresets().size()) return false;
    // 复制参数新建（PlacePreset 会自动编号、继承场景着色器）
    PresetParams p = inst.params;
    p.absolutePos = true; // 克隆保持原坐标
    return PlacePreset(AllPresets()[inst.presetIndex], p, Camera::GetCamera());
}

bool TeleportInstanceToCamera(size_t index, Camera* camera) {
    if (index >= s_Instances.size() || !camera) return false;
    auto& inst = s_Instances[index];
    PresetParams p = inst.params;
    p.absolutePos = true;
    p.position = camera->Position + camera->direction.front * 4.0f;
    return UpdateInstance(index, p);
}

bool TeleportCameraToInstance(size_t index, Camera* camera) {
    if (index >= s_Instances.size() || !camera) return false;
    auto& inst = s_Instances[index];
    if (!inst.handle.object) return false;
    vec3 pos;
    if (inst.handle.type == PresetType::Primitive || inst.handle.type == PresetType::CustomModel) {
        pos = static_cast<::CubeDemo::Model*>(inst.handle.object)->GetPosition();
    } else {
        // 光源按类型取位置
        switch (inst.handle.type) {
            case PresetType::DirLight:   pos = static_cast<DL*>(inst.handle.object)->position; break;
            case PresetType::SpotLight:  pos = static_cast<SL*>(inst.handle.object)->position; break;
            case PresetType::PointLight: pos = static_cast<PL*>(inst.handle.object)->position; break;
            case PresetType::AreaLight:  pos = static_cast<AL*>(inst.handle.object)->position; break;
            default: return false;
        }
    }
    camera->TeleportTo(pos, 4.5f);
    return true;
}

// 序列化 PresetParams
static json ParamsToJson(const PresetParams& p) {
    return json{
        {"position", {p.position.x, p.position.y, p.position.z}},
        {"absolutePos", p.absolutePos},
        {"rotation", {p.rotation.x, p.rotation.y, p.rotation.z}},
        {"lightDirection", {p.lightDirection.x, p.lightDirection.y, p.lightDirection.z}},
        {"scale", {p.scale.x, p.scale.y, p.scale.z}},
        {"baseColor", {p.baseColor.x, p.baseColor.y, p.baseColor.z, p.baseColor.w}},
        {"emission", {p.emission.x, p.emission.y, p.emission.z}},
        {"emissionStrength", p.emissionStrength},
        {"intensity", p.intensity},
        {"lightSize", {p.lightSize.x, p.lightSize.y}},
    };
}
static PresetParams ParamsFromJson(const json& j) {
    PresetParams p;
    auto getV3 = [&j](const char* key, vec3 def) -> vec3 {
        if (!j.contains(key) || !j[key].is_array() || j[key].size() < 3) return def;
        return vec3(j[key][0].get<float>(), j[key][1].get<float>(), j[key][2].get<float>());
    };
    p.position = getV3("position", p.position);
    p.rotation = getV3("rotation", p.rotation);
    p.lightDirection = getV3("lightDirection", p.lightDirection);
    p.scale = getV3("scale", p.scale);
    p.emission = getV3("emission", p.emission);
    if (j.contains("absolutePos")) p.absolutePos = j["absolutePos"].get<bool>();
    if (j.contains("baseColor") && j["baseColor"].is_array() && j["baseColor"].size() >= 4) {
        p.baseColor = vec4(j["baseColor"][0].get<float>(), j["baseColor"][1].get<float>(),
                           j["baseColor"][2].get<float>(), j["baseColor"][3].get<float>());
    }
    if (j.contains("emissionStrength")) p.emissionStrength = j["emissionStrength"].get<float>();
    if (j.contains("intensity")) p.intensity = j["intensity"].get<float>();
    if (j.contains("lightSize") && j["lightSize"].is_array() && j["lightSize"].size() >= 2) {
        p.lightSize = vec2(j["lightSize"][0].get<float>(), j["lightSize"][1].get<float>());
    }
    return p;
}

bool SaveSceneState(const string& sceneDir) {
    if (sceneDir.empty()) return false;
    json out;
    out["models"] = json::array();
    for (auto* m : MODEL_POINTERS) {
        if (!m) continue;
        vec3 pos = m->GetPosition(), rot = m->GetRotation(), scl = m->GetScale();
        out["models"].push_back(json{
            {"id", m->GetID()},
            {"position", {pos.x, pos.y, pos.z}},
            {"rotation", {rot.x, rot.y, rot.z}},
            {"scale", {scl.x, scl.y, scl.z}},
        });
    }
    out["prefabs"] = json::array();
    for (const auto& inst : s_Instances) {
        out["prefabs"].push_back(json{
            {"id", inst.id}, {"name", inst.name}, {"type", inst.typeName},
            {"presetIndex", inst.presetIndex},
            {"params", ParamsToJson(inst.params)},
        });
    }
    // 相机属性（位置/朝向/移动速度/灵敏度/FOV）
    if (auto* cam = Camera::GetCamera()) {
        vec3 cp = cam->Position;
        out["camera"] = json{
            {"position", {cp.x, cp.y, cp.z}},
            {"rotation", {cam->rotation.yaw, cam->rotation.pitch}},
            {"movement_speed", cam->attribute.movementSpeed},
            {"mouse_senstivity", cam->attribute.mouseSensvty},
            {"fov", cam->attribute.zoom},
        };
    }
    const fs::path dataDir = fs::path(sceneDir) / "data";
    std::error_code ec;
    fs::create_directories(dataDir, ec); // 确保 data 目录存在
    const fs::path path = dataDir / "editor_state.json";
    std::ofstream ofs(path);
    if (!ofs.is_open()) {
        std::cerr << "[Preset] 保存失败: " << path << std::endl;
        return false;
    }
    ofs << out.dump(2);
    ofs.close();
    s_Dirty = false;
    std::cout << "[Preset] 场景状态已保存: " << path << " (" << s_Instances.size() << " 个预制体)" << std::endl;
    return true;
}

bool LoadSceneState(const string& sceneDir) {
    if (sceneDir.empty()) return false;
    fs::path path = fs::path(sceneDir) / "data" / "editor_state.json";
    // 兼容旧位置：若 data/ 下没有但根目录有，使用旧路径
    if (!fs::exists(path)) {
        const fs::path legacy = fs::path(sceneDir) / "editor_state.json";
        if (fs::exists(legacy)) path = legacy;
    }
    if (!fs::exists(path)) return false;
    std::ifstream ifs(path);
    if (!ifs.is_open()) return false;
    json j;
    try { ifs >> j; } catch (...) { return false; }

    // 恢复相机（存档优先于场景 data/camera.json 的默认视角）
    if (j.contains("camera") && j["camera"].is_object()) {
        const auto& cj = j["camera"];
        if (auto* cam = Camera::GetCamera()) {
            vec3 cp = cam->Position;
            if (cj.contains("position") && cj["position"].is_array() && cj["position"].size() >= 3)
                cp = vec3(cj["position"][0].get<float>(), cj["position"][1].get<float>(), cj["position"][2].get<float>());
            float yaw = cam->rotation.yaw, pitch = cam->rotation.pitch;
            if (cj.contains("rotation") && cj["rotation"].is_array() && cj["rotation"].size() >= 2) {
                yaw = cj["rotation"][0].get<float>();
                pitch = cj["rotation"][1].get<float>();
            }
            cam->ResetTo(cp, yaw, pitch);
            if (cj.contains("movement_speed")) cam->attribute.movementSpeed = cj["movement_speed"].get<float>();
            if (cj.contains("mouse_senstivity")) cam->attribute.mouseSensvty = cj["mouse_senstivity"].get<float>();
            if (cj.contains("fov")) cam->attribute.zoom = cj["fov"].get<float>();
        }
    }

    // 恢复模型变换（按 id 匹配）
    if (j.contains("models") && j["models"].is_array()) {
        for (const auto& mj : j["models"]) {
            const string id = mj.value("id", "");
            for (auto* m : MODEL_POINTERS) {
                if (!m || m->GetID() != id) continue;
                auto getV3 = [&mj](const char* key, vec3 def) -> vec3 {
                    if (!mj.contains(key) || !mj[key].is_array() || mj[key].size() < 3) return def;
                    return vec3(mj[key][0].get<float>(), mj[key][1].get<float>(), mj[key][2].get<float>());
                };
                m->SetTransform(getV3("position", m->GetPosition()),
                                getV3("rotation", m->GetRotation()),
                                getV3("scale", m->GetScale()));
                break;
            }
        }
    }

    // 重建预制体实例
    if (j.contains("prefabs") && j["prefabs"].is_array()) {
        const auto& presets = AllPresets();
        for (const auto& pj : j["prefabs"]) {
            const int idx = pj.value("presetIndex", -1);
            if (idx < 0 || idx >= (int)presets.size()) continue;
            PresetParams p = ParamsFromJson(pj.value("params", json::object()));
            if (!PlacePreset(presets[idx], p, Camera::GetCamera())) continue;
            // 恢复保存时的名字与 id
            if (!s_Instances.empty()) {
                auto& inst = s_Instances.back();
                inst.name = pj.value("name", inst.name);
                inst.id = pj.value("id", inst.id);
                // 旧存档可能没有 lightDirection：把重建后的实际方向回写，
                // 下次保存即带上固定方向，彻底摆脱对相机朝向的依赖
                if (inst.handle.object && PresetType::DirLight <= inst.handle.type &&
                    inst.handle.type <= PresetType::AreaLight) {
                    vec3 dir(0.0f);
                    // 各光源类型布局不同，按类型取
                    switch (inst.handle.type) {
                        case PresetType::DirLight:   dir = static_cast<DL*>(inst.handle.object)->direction; break;
                        case PresetType::SpotLight:  dir = static_cast<SL*>(inst.handle.object)->direction; break;
                        case PresetType::PointLight: dir = static_cast<PL*>(inst.handle.object)->direction; break;
                        case PresetType::AreaLight:  dir = static_cast<AL*>(inst.handle.object)->direction; break;
                        default: break;
                    }
                    inst.params.lightDirection = dir;
                }
            }
        }
    }
    s_Dirty = false;
    std::cout << "[Preset] 场景状态已恢复: " << path << std::endl;
    return true;
}

bool ResetCameraForScene(const string& sceneDir, Camera* camera) {
    if (sceneDir.empty() || !camera) return false;
    // 优先读 scene_info.json 的 scene_config.camera 路径，缺省 data/camera.json
    string rel = "data/camera.json";
    std::ifstream info(fs::path(sceneDir) / "scene_info.json");
    if (info.is_open()) {
        try {
            nlohmann::json ij; info >> ij;
            if (ij.contains("scene_config") && ij["scene_config"].contains("camera"))
                rel = ij["scene_config"]["camera"].get<string>();
        } catch (...) { /* 回退默认路径 */ }
    }
    const fs::path path = fs::path(sceneDir) / rel;
    std::ifstream ifs(path);
    if (!ifs.is_open()) return false;
    nlohmann::json j;
    try { ifs >> j; } catch (...) { return false; }

    vec3 pos = camera->Position;
    if (j.contains("position") && j["position"].is_array() && j["position"].size() >= 3) {
        pos = vec3(j["position"][0].get<float>(), j["position"][1].get<float>(), j["position"][2].get<float>());
    }
    float yaw = camera->rotation.yaw, pitch = camera->rotation.pitch;
    if (j.contains("rotation") && j["rotation"].is_array() && j["rotation"].size() >= 2) {
        yaw = j["rotation"][0].get<float>();
        pitch = j["rotation"][1].get<float>();
    }
    camera->ResetTo(pos, yaw, pitch);

    // 可选属性：移动速度/鼠标灵敏度/FOV
    if (j.contains("attributes")) {
        const auto& a = j["attributes"];
        if (a.contains("movement_speed")) camera->attribute.movementSpeed = a["movement_speed"].get<float>();
        if (a.contains("mouse_senstivity")) camera->attribute.mouseSensvty = a["mouse_senstivity"].get<float>();
        if (a.contains("fov")) camera->attribute.zoom = a["fov"].get<float>();
    }
    return true;
}

} // namespace CubeDemo::Prefabs
