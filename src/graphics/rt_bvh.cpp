// src/graphics/rt_bvh.cpp
// TinyBVH的单翻译单元实现入口。
// 后续BVH构建代码也集中放在本文件，避免TINYBVH_IMPLEMENTATION被重复定义。
#include "graphics/rt_scene.h"

#define TINYBVH_IMPLEMENTATION
#include "tinybvh/tiny_bvh.h"

static_assert(sizeof(CubeDemo::RT::RTVec4) == sizeof(tinybvh::bvhvec4),
              "RTVec4 必须与 tinybvh::bvhvec4 保持相同大小");
static_assert(alignof(CubeDemo::RT::RTVec4) == alignof(tinybvh::bvhvec4),
              "RTVec4 必须与 tinybvh::bvhvec4 保持相同对齐");
