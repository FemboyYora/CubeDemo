// src/ui/edit/picking.cpp
#include "pch.h"
#include "ui/edit/picking.h"
#include "core/camera.h"
#include "resources/model.h"
#include "prefabs/preset_registry.h"
#include "graphics/bound_sphere.h"

namespace CubeDemo {
    extern std::vector<Model*> MODEL_POINTERS;
}

namespace CubeDemo::UI {

// 射线与球相交：返回最近的正向交点距离，未命中返回 -1
static float RaySphere(const vec3& origin, const vec3& dir,
                       const vec3& center, float radius) {
    const vec3 oc = origin - center;
    const float b = glm::dot(oc, dir);
    const float c = glm::dot(oc, oc) - radius * radius;
    const float disc = b * b - c;
    if (disc < 0.0f) return -1.0f;
    const float sq = glm::sqrt(disc);
    const float t0 = -b - sq, t1 = -b + sq;
    if (t0 > 0.0f) return t0;
    if (t1 > 0.0f) return t1;
    return -1.0f;
}

PickResult PickModelAtScreen(float mx, float my, int viewportW, int viewportH) {
    PickResult result;
    auto* cam = Camera::GetCamera();
    if (!cam || viewportW <= 0 || viewportH <= 0) return result;

    // 屏幕空间拾取：把球心投影到屏幕，按“鼠标到投影圆心的距离 / 屏幕半径”排序。
    // 排除地形类的超大包围球（草坪 rad~283），否则它会吞掉所有点击。
    const float aspect = float(viewportW) / float(viewportH);
    const glm::mat4 viewProj = cam->GetProjectionMat(aspect) * cam->GetViewMat();
    const float focalY = float(viewportH) * 0.5f / glm::tan(glm::radians(cam->attribute.zoom) * 0.5f);

    float bestScore = FLT_MAX;
    for (auto* m : MODEL_POINTERS) {
        if (!m || !m->IsReady()) continue;
        const auto& bs = m->bounds;
        if (bs.Rad <= 0.0f || bs.Rad > 50.0f) continue; // 跳过地形等巨型包围球
        const vec3 center = vec3(m->GetModelMatrix() * vec4(bs.Center, 1.0f));
        const vec3 scl = m->GetScale();
        const float maxScale = std::max({std::fabs(scl.x), std::fabs(scl.y), std::fabs(scl.z)});
        const float radius = bs.Rad * maxScale;

        const vec4 clip = viewProj * vec4(center, 1.0f);
        if (clip.w <= 0.0f) continue;
        const float sx = (clip.x / clip.w * 0.5f + 0.5f) * viewportW;
        const float sy = (1.0f - (clip.y / clip.w * 0.5f + 0.5f)) * viewportH;
        const float dist = glm::distance(cam->Position, center);
        const float screenR = std::max(radius / dist * focalY, 10.0f); // 至少10px便于点中
        const float d = glm::distance(vec2(mx, my), vec2(sx, sy));
        if (d > screenR) continue;
        const float score = d / screenR;
        if (score < bestScore) {
            bestScore = score;
            result.hit = true;
            result.distance = d;
            result.model = m;
            result.presetIndex = -1;
        }
    }

    // 如果该模型属于某个预制体实例，改为跳预制体详情
    if (result.hit && result.model) {
        const auto& instances = Prefabs::GetInstances();
        for (int i = 0; i < (int)instances.size(); ++i) {
            const auto& inst = instances[i];
            if (inst.handle.object == result.model &&
                (inst.handle.type == Prefabs::PresetType::Primitive ||
                 inst.handle.type == Prefabs::PresetType::CustomModel)) {
                result.presetIndex = i;
                break;
            }
        }
    }
    return result;
}

} // namespace CubeDemo::UI
