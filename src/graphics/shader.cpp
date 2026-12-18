// src/graphics/shader.cpp
#include "pch.h"
#include <filesystem>
#include <set>
#include <cctype>

// 别名
using ifs = std::ifstream;
namespace fs = std::filesystem;

namespace CubeDemo {

namespace {
    // GLSL标准没有 #include，这里在CPU侧做一个轻量预处理器。
    // 支持：#include "相对路径.glsl"（相对当前文件目录，可递归）、#pragma once（去重）。
    // 注意：#version 必须是着色器第一条有效指令，故被include的库文件不要写 #version。
    string LoadWithIncludes(const fs::path& filePath,
                            std::set<string>& included,
                            std::set<string>& stack) {
        const string normalized = filePath.lexically_normal().generic_string();

        // #pragma once：同一编译单元内只展开一次
        if (included.count(normalized)) return "\n";

        // 防循环 include
        if (stack.count(normalized)) {
            std::cerr << "[ERROR_SHADER] 循环 include: " << normalized << std::endl;
            return "\n";
        }

        ifs file(filePath);
        if (!file.is_open()) {
            std::cerr << "[ERROR_SHADER] include 文件读取失败: " << normalized << std::endl;
            return "\n";
        }

        bool hasPragmaOnce = false;
        string line;
        string result;
        const fs::path baseDir = filePath.parent_path();
        stack.insert(normalized);

        while (std::getline(file, line)) {
            // 识别 #pragma once
            string t = line;
            size_t a = t.find_first_not_of(" \t");
            if (a != string::npos) {
                t.erase(0, a);
                size_t b = t.find_last_not_of(" \t\r");
                if (b != string::npos) t.erase(b + 1);
                if (t == "#pragma once") { hasPragmaOnce = true; continue; }
            }

            // 识别 #include "xxx"
            const string inc = "#include";
            a = t.find_first_not_of(" \t");
            if (a == 0 && t.compare(0, inc.size(), inc) == 0 &&
                t.size() > inc.size() && std::isspace(static_cast<unsigned char>(t[inc.size()]))) {
                size_t q1 = t.find('"');
                size_t q2 = (q1 == string::npos) ? string::npos : t.find('"', q1 + 1);
                if (q1 != string::npos && q2 != string::npos) {
                    string rel = t.substr(q1 + 1, q2 - q1 - 1);
                    // 参数化 include 不支持：给出明确报错，避免静默出错
                    if (rel.find('$') != string::npos || rel.find("${") != string::npos) {
                        std::cerr << "[ERROR_SHADER] 不支持参数化 include: " << rel << std::endl;
                        result += "\n";
                        continue;
                    }
                    fs::path incPath = baseDir / rel;
                    result += LoadWithIncludes(incPath, included, stack);
                    result += "\n";
                    continue;
                }
            }
            result += line;
            result += "\n";
        }

        stack.erase(normalized);
        if (hasPragmaOnce) included.insert(normalized);
        return result;
    }
}

string Shader::Load(const string& path) {
    std::set<string> included;
    std::set<string> stack;
    return LoadWithIncludes(fs::path(path), included, stack);
}

//创建着色器program
Shader::Shader(
    const string& vertex_path, const string& fragment_path,
    const string& geometry_path, const string& compute_path
) {

    if(vertex_path.empty() && fragment_path.empty() && geometry_path.empty() && compute_path.empty()) {
        std::cerr << "[ERROR_SHADER] 着色器路径为空" << std::endl;
        return;
    }
    std::vector<unsigned int> shaders;
    m_ID = glCreateProgram();   // 创建着色器程序

    /* ------------加载着色器------------ */

    if(!vertex_path.empty()) shaders.push_back(InitVertexShader(vertex_path));
    if(!fragment_path.empty()) shaders.push_back(InitFragmentShader(fragment_path));
    if(!geometry_path.empty()) shaders.push_back(InitGeometryShader(geometry_path));
    if(!compute_path.empty()) shaders.push_back(InitComputeShader(compute_path));

    // 链接着色器程序
    glLinkProgram(m_ID);
    for(const auto& shader : shaders) glDeleteShader(shader);
}

// 创建专属着色器
Shader::Shader(const string& path, GLenum type) {

    if(path.empty()) {
        std::cerr << "[ERROR_SHADER] 着色器路径为空" << std::endl;
        return;
    }

    m_ID = glCreateProgram();   // 创建着色器程序

    unsigned int shader =
        type == GL_VERTEX_SHADER   ? InitVertexShader(path)   :
        type == GL_GEOMETRY_SHADER ? InitGeometryShader(path) :
        type == GL_FRAGMENT_SHADER ? InitFragmentShader(path) :
        type == GL_COMPUTE_SHADER  ? InitComputeShader(path)  :
        0;

    if(shader == 0) return;  // 编译失败处理
    
    // 链接着色器程序
    glLinkProgram(m_ID);
    glDeleteShader(shader);
}

unsigned int Shader::CompileShader(GLenum type, const string& source) {
    unsigned int shader = glCreateShader(type);
    const char* src = source.c_str();
    glShaderSource(shader, 1, &src, nullptr);
    glCompileShader(shader);
    
    // 错误检查
    GLint success; char infoLog[512];

    string err_type_str =
        type == GL_VERTEX_SHADER   ? "VERTEX"   :
        type == GL_GEOMETRY_SHADER ? "GEOMETRY" :
        type == GL_FRAGMENT_SHADER ? "FRAGMENT" :
        type == GL_COMPUTE_SHADER  ? "COMPUTE"  :
        "UNKNOWN";

    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(shader, 512, NULL, infoLog);
        std::cerr << "着色器编译错误 (" << err_type_str << "):\n" << infoLog << std::endl;
        return 0; // 返回0表示编译失败
    }
    return shader;
}

// 初始化顶点着色器程序
int Shader::InitVertexShader(const string& path) {
    if(path.empty()) return -1;
    
    string vert_code = Load(path);
    if(vert_code.empty()) {
        std::cerr << "[ERROR_SHADER] 顶点着色器内容为空: " << path << std::endl;
        return -1;
    }
    unsigned int vert_shader = CompileShader(GL_VERTEX_SHADER, vert_code);  // 正确指定类型
    if(vert_shader == 0) return -1;  // 编译失败处理
    
    glAttachShader(m_ID, vert_shader);
    return vert_shader;
}
// 初始化片段着色器程序
int Shader::InitFragmentShader(const string& path) {
    if(path.empty()) return -1;
    
    string frag_code = Load(path);
    if(frag_code.empty()) {
        std::cerr << "[ERROR_SHADER] 片段着色器内容为空: " << path << std::endl;
        return -1;
    }
    unsigned int frag_shader = CompileShader(GL_FRAGMENT_SHADER, frag_code);  // 正确指定类型
    if(frag_shader == 0) return -1;  // 编译失败处理
    
    glAttachShader(m_ID, frag_shader);
    return frag_shader;
}
// 初始化几何着色器程序
int Shader::InitGeometryShader(const string& path) {
    if(path.empty()) return -1;
    
    string geom_code = Load(path);
    if(geom_code.empty()) {
        std::cerr << "[ERROR_SHADER] 几何着色器内容为空: " << path << std::endl;
        return -1;
    }

    unsigned int geom_shader = CompileShader(GL_GEOMETRY_SHADER, geom_code);  // 正确指定类型
    if(geom_shader == 0) return -1;  // 编译失败处理
    
    glAttachShader(m_ID, geom_shader);
    return geom_shader;
}
// 初始化计算着色器程序
int Shader::InitComputeShader(const string& path) {
    if(path.empty()) return -1;
    
    string comp_code = Load(path);
    if(comp_code.empty()) {
        std::cerr << "[ERROR_SHADER] 计算着色器内容为空: " << path << std::endl;
        return -1;
    }
    unsigned int comp_shader = CompileShader(GL_COMPUTE_SHADER, comp_code);  // 正确指定类型
    if(comp_shader == 0) return -1;  // 编译失败处理
    
    glAttachShader(m_ID, comp_shader);
    return comp_shader;
}

Shader::~Shader() { glDeleteProgram(m_ID); }

void Shader::Use() const { glUseProgram(m_ID); }

void Shader::ApplyCamera(const Camera* camera, float aspect) const {
    mat4 projection = glm::perspective(
        glm::radians(camera->attribute.zoom),
        aspect,    // 使用宽高比而不是固定分辨率
        camera->frustumPlane.near_plane,
        camera->frustumPlane.far_plane
    );
    SetMat4("projection", projection);
    SetMat4("view", camera->GetViewMat());
}

// 乱七八糟的Setters
void Shader::SetViewPos(const vec3& pos) { SetVec3("viewPos", pos); }
void Shader::SetLightSpaceMat(const mat4& matrix) { SetMat4("lightSpaceMatrix", matrix); }

void Shader::SetMat4(const string& name, const mat4& mat) const {
    glUniformMatrix4fv( glGetUniformLocation(m_ID, name.c_str()), 1, GL_FALSE, &mat[0][0] );
}
void Shader::SetVec2(const string& name, const vec2& value) {
    glUniform2fv( glGetUniformLocation(m_ID, name.c_str()), 1, &value[0] );
}
void Shader::SetVec3(const string& name, const vec3& value) {
    glUniform3fv( glGetUniformLocation(m_ID, name.c_str()), 1, &value[0] );
}
void Shader::SetVec4(const string& name, const vec4& value) {
    glUniform4fv( glGetUniformLocation(m_ID, name.c_str()), 1, &value[0] );
}
void Shader::SetFloat(const string& name, float value) {
    glUniform1f(glGetUniformLocation(m_ID, name.c_str()), value);
}
void Shader::SetInt(const string& name, int value) const {
    glUniform1i(glGetUniformLocation(m_ID, name.c_str()), value);
}
void Shader::SetBool(const string& name, bool value) {
    glUniform1i(glGetUniformLocation(m_ID, name.c_str()), static_cast<int>(value));
}
}   // namespace CubeDemo
