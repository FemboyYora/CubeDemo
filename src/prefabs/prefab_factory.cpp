// src/prefabs/prefab_factory.cpp
#include "pch.h"
#include "prefabs/prefab_factory.h"
#include "managers/model_getter.h"
#include "managers/scene.h"
#include "scenes/dynamic_scene.h"
#include "resources/texture.h"
#include "resources/material.h"
#include "threads/task_queue.h"
#include "utils/defines.h"

namespace CubeDemo {
    extern Managers::SceneMng* SCENE_MNG;
}

namespace CubeDemo::Prefabs {

TexturePtr CreateSolidTexture(const vec3& color, float alpha) {
    auto tex = TexturePtr(new Texture());
    tex->Type = "texture_diffuse1";
    tex->Path = "procedural_solid";
    tex->MarkValid(true);
    tex->State.store(Texture::LoadState::Ready);

    auto upload = [tex, color, alpha]() {
        unsigned char px[4] = {
            static_cast<unsigned char>(glm::clamp(color.r, 0.0f, 1.0f) * 255.0f),
            static_cast<unsigned char>(glm::clamp(color.g, 0.0f, 1.0f) * 255.0f),
            static_cast<unsigned char>(glm::clamp(color.b, 0.0f, 1.0f) * 255.0f),
            static_cast<unsigned char>(glm::clamp(alpha,  0.0f, 1.0f) * 255.0f)
        };
        GLuint id = tex->ID.load();
        if (id == 0) { glGenTextures(1, &id); tex->ID.store(id); }
        glBindTexture(GL_TEXTURE_2D, id);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, px);
        glBindTexture(GL_TEXTURE_2D, 0);
    };
    if (TaskQueue::IsMainThread()) upload();
    else TaskQueue::AddTasks(upload, true);
    return tex;
}

void UpdateSolidTexture(const TexturePtr& tex, const vec3& color, float alpha) {
    if (!tex) return;
    auto update = [tex, color, alpha]() {
        unsigned char px[4] = {
            static_cast<unsigned char>(glm::clamp(color.r, 0.0f, 1.0f) * 255.0f),
            static_cast<unsigned char>(glm::clamp(color.g, 0.0f, 1.0f) * 255.0f),
            static_cast<unsigned char>(glm::clamp(color.b, 0.0f, 1.0f) * 255.0f),
            static_cast<unsigned char>(glm::clamp(alpha,  0.0f, 1.0f) * 255.0f)
        };
        GLuint id = tex->ID.load();
        if (id == 0) { glGenTextures(1, &id); tex->ID.store(id); }
        glBindTexture(GL_TEXTURE_2D, id);
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, px);
        glBindTexture(GL_TEXTURE_2D, 0);
    };
    if (TaskQueue::IsMainThread()) update();
    else TaskQueue::AddTasks(update, true);
}

::CubeDemo::Model* SpawnPrimitive(
    PrimitiveKind kind, const vec3& position,
    const vec3& rotationDeg, const vec3& scale,
    const vec3& color, float alpha, const vec3& emission,
    TexturePtr* outSolidTex, ::CubeDemo::Model* shaderSource) {

    auto prim = MakePrimitive(kind, emission);

    auto* model = new ::CubeDemo::Model("");
    auto getter = model; // Model 继承 ModelGetter，可直接用其公开 setter

    // 纯色纹理 + 材质
    TexturePtr tex = CreateSolidTexture(color, alpha);
    if (outSolidTex) *outSolidTex = tex;
    auto material = MaterialPtr(new Material());
    material->diffuse = color;
    material->specular = vec3(0.5f);
    material->emission = emission;
    material->shininess = 32.0f;
    material->opacity = alpha;

    TexPtrArray textures;
    textures.push_back(tex);
    Mesh mesh(prim.vertices, prim.indices, textures, material);
    getter->GetMeshes().push_back(std::move(mesh));

    // 变换（旋转由角度转弧度）
    const vec3 rotRad = glm::radians(rotationDeg);
    getter->SetTransform(position, rotRad, scale);

    // 属性
    getter->SetID("prim_" + std::to_string(reinterpret_cast<uintptr_t>(model)));
    getter->SetName("primitive");
    getter->SetType("model.primitive");
    // 继承当前场景模型的着色器（白天 generic / 夜晚 night），保证光照风格一致。
    // GetVshPath 返回的是完整路径，用 Raw 版本直接赋值避免重复加前缀。
    if (shaderSource != nullptr &&
        !shaderSource->GetVshPath().empty() && !shaderSource->GetFshPath().empty()) {
        getter->SetShaderPathsRaw(shaderSource->GetVshPath(), shaderSource->GetFshPath());
    } else {
        // SetShaderPaths 内部会加 VSH_PATH/FSH_PATH 前缀，这里传相对路径
        getter->SetShaderPaths("model/generic.glsl", "model/generic.glsl");
    }
    getter->CreateShader();

    // 包围球 + 就绪标记
    model->bounds.Calc(getter->GetMeshes());
    getter->SetMeshMarker().store(true);
    getter->SetLoadingMarker().store(false);

    // 加入当前场景
    if (SCENE_MNG && SCENE_MNG->GetCurrentScene()) {
        auto* dyn = dynamic_cast<Scenes::DynamicScene*>(SCENE_MNG->GetCurrentScene());
        if (dyn) dyn->AddModel(model);
    }
    return model;
}

} // namespace CubeDemo::Prefabs
