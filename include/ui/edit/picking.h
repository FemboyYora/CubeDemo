// include/ui/edit/picking.h
// 编辑界面鼠标点选：射线与模型包围球相交，返回被点击的模型/预制体。
#pragma once
#include "resources/fwd.h"

namespace CubeDemo::UI {

struct PickResult {
    bool hit = false;
    Model* model = nullptr;       // 命中的模型（场景模型或预制体模型）
    int presetIndex = -1;         // >=0 表示命中预制体实例
    float distance = 0.0f;        // 命中距离（近者优先）
};

// 在屏幕坐标 (mx,my) 处拾取模型。viewportW/H 为窗口像素尺寸。
PickResult PickModelAtScreen(float mx, float my, int viewportW, int viewportH);

} // namespace CubeDemo::UI
