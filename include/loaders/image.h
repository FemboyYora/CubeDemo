// include/loaders/image.h
#pragma once
#include "loaders/texture.h"
#include "loaders/resource.h"

using IL = CubeDemo::Loaders::Image;

namespace CubeDemo {

// 图像数据结构体
class Loaders::Image {
public:
// 成员变量
    std::unique_ptr<unsigned char[]> data;
    int width = 0, height = 0, channels = 0;

    static ImagePtr Load(const string& path);
    // 以 RGBA 加载应用图标（供 GLFW 窗口图标使用，不走纹理/进度系统）
    static ImagePtr LoadWindowIcon(const string& path);
// 显式禁止拷贝
    Image() = default;
    Image(Image&&) noexcept = default;
    Image& operator=(Image&&) noexcept = default;
    Image(const Image&) = delete;
    Image& operator=(const Image&) = delete;
};
}
