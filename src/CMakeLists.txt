#src/CMakeLists.txt

# 收集所有源文件
file(GLOB_RECURSE SOURCES 
    "*.cpp" 
    "*.c"
)

# 子系统选择（由CMakePresets.json的debug/release preset注入CMAKE_BUILD_TYPE）：
#   Debug   —— 控制台子系统
#   Release —— GUI 子系统（WIN32）
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    set(EXE_SUBSYSTEM_FLAG "")
    message(STATUS "[Cubewright] Debug 构建：保留控制台窗口（可看日志）")
else()
    set(EXE_SUBSYSTEM_FLAG "WIN32")
    message(STATUS "[Cubewright] ${CMAKE_BUILD_TYPE} 构建：隐藏控制台窗口（WIN32 GUI 子系统）")
endif()

add_executable(${PROJECT_NAME} ${EXE_SUBSYSTEM_FLAG} ${SOURCES} "${APP_ICON_RC}")

# 光追模块单独开-O2：工程默认未设置CMAKE_BUILD_TYPE，避免世界空间三角形整理在-O0下出现主线程停顿。
# TinyBVH另外启用AVX2/FMA内核（当前Ryzen支持）。
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    set_source_files_properties(graphics/rt_scene.cpp PROPERTIES
        COMPILE_OPTIONS "-O2"
        SKIP_PRECOMPILE_HEADERS ON
    )
    set_source_files_properties(graphics/rt_bvh.cpp PROPERTIES
        COMPILE_OPTIONS "-O2;-mavx2;-mfma"
        SKIP_PRECOMPILE_HEADERS ON
    )
elseif(MSVC)
    set_source_files_properties(graphics/rt_scene.cpp PROPERTIES
        COMPILE_OPTIONS "/O2"
        SKIP_PRECOMPILE_HEADERS ON
    )
    set_source_files_properties(graphics/rt_bvh.cpp PROPERTIES
        COMPILE_OPTIONS "/O2;/arch:AVX2"
        SKIP_PRECOMPILE_HEADERS ON
    )
endif()

# 添加预编译头文件
target_precompile_headers(${PROJECT_NAME} PRIVATE
    ${CMAKE_SOURCE_DIR}/include/pch.h
)

# 抑制GCC警告
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU")
    target_compile_options(${PROJECT_NAME} PRIVATE -Wno-psabi)
endif()
