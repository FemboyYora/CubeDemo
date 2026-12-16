#src/CMakeLists.txt

# 收集所有源文件
file(GLOB_RECURSE SOURCES 
    "*.cpp" 
    "*.c"
)

# 创建可执行文件(如果要隐藏命令行窗口就在${PROJECT_NAME}和${SOURCES}之间添加WIN32即可)
add_executable(${PROJECT_NAME} WIN32 ${SOURCES})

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
