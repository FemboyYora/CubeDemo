// include/main/global_variables.h
#pragma once

// 注意: 该头文件必须要在init_inc.h下面包含

namespace CubeDemo {
// 全局变量 (生命周期是到程序结束)
ModelPtrArray MODEL_POINTERS;

// 管理器
SceneMng* SCENE_MNG; LightMng* LIGHT_MNG; ModelMng* MODEL_MNG;

// 同步模式（debug安全模式）：默认关闭，即默认使用异步加载
bool DEBUG_SYNC_MODE = false, RAY_TRACING_ENABLED = false, RT_DEBUG = false;
// LOD系统总开关（默认开启；-nolod关闭以便性能对比）
bool DEBUG_LOD_ENABLED = true;
unsigned int DEBUG_INFO_LV = 0;
const char* APPLICATION_VERSION = "1.1.0";
}
