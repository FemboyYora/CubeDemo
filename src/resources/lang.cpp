// src/resources/lang.cpp
#include "pch.h"
#include "resources/lang.h"
#include <filesystem>

namespace CubeDemo {

string Lang::s_Current = "zh_cn";
std::unordered_map<string, string> Lang::s_Strings;

const std::vector<Lang::LanguageInfo>& Lang::Available() {
    // 扫描 resources/lang/*.lang，动态发现可用语言。
    // 有效语言 = 文件内含 language= 键（这是 Cubewright 语言文件的标记）。
    // 显示名取 language 的值，code 取文件名（不含扩展名）。结果缓存，避免每帧读磁盘。
    static const std::vector<LanguageInfo> languages = []() {
        std::vector<LanguageInfo> result;
        namespace fs = std::filesystem;
        std::error_code ec;
        if (!fs::exists(DIR, ec) || !fs::is_directory(DIR, ec)) {
            std::cerr << "[Lang] 语言目录不存在: " << DIR << std::endl;
            return result;
        }
        for (const auto& entry : fs::directory_iterator(DIR, ec)) {
            if (ec) break;
            if (!entry.is_regular_file(ec)) continue;
            if (entry.path().extension() != ".lang") continue;

            const string code = entry.path().stem().string();
            // 轻量解析：只找 language= 键，不影响当前已加载的语言
            std::ifstream file(entry.path(), std::ios::binary);
            if (!file.is_open()) continue;
            string line;
            int lineNo = 0;
            string displayName;
            while (std::getline(file, line)) {
                ++lineNo;
                if (lineNo == 1 && line.size() >= 3 &&
                    static_cast<unsigned char>(line[0]) == 0xEF &&
                    static_cast<unsigned char>(line[1]) == 0xBB &&
                    static_cast<unsigned char>(line[2]) == 0xBF) {
                    line.erase(0, 3); // BOM
                }
                if (!line.empty() && line.back() == '\r') line.pop_back();
                string trimmed = line;
                size_t first = trimmed.find_first_not_of(" \t");
                if (first == string::npos || trimmed[first] == '#') continue;
                trimmed.erase(0, first);
                if (trimmed.rfind("language", 0) != 0) continue;
                size_t eq = trimmed.find('=');
                if (eq == string::npos) continue;
                size_t vStart = trimmed.find_first_not_of(" \t", eq + 1);
                if (vStart == string::npos) break;
                size_t vEnd = trimmed.find_last_not_of(" \t");
                displayName = trimmed.substr(vStart, vEnd - vStart + 1);
                break;
            }
            if (!displayName.empty()) {
                result.push_back({code, displayName});
                std::cout << "[Lang] 发现语言: " << code << " -> " << displayName << std::endl;
            }
        }
        // 按 code 排序，保证下拉顺序稳定
        std::sort(result.begin(), result.end(),
                  [](const LanguageInfo& a, const LanguageInfo& b) { return a.code < b.code; });
        return result;
    }();
    return languages;
}

bool Lang::Load(const string& langCode) {
    string path = string(DIR) + langCode + ".lang";
    std::ifstream file(path, std::ios::binary);
    if (!file.is_open()) {
        std::cerr << "[Lang] 无法打开语言文件: " << path << std::endl;
        return false;
    }

    std::unordered_map<string, string> parsed;
    string line;
    int lineNo = 0;
    while (std::getline(file, line)) {
        ++lineNo;
        // 去除BOM（UTF-8文件头，仅第一行可能有）
        if (lineNo == 1 && line.size() >= 3 &&
            static_cast<unsigned char>(line[0]) == 0xEF &&
            static_cast<unsigned char>(line[1]) == 0xBB &&
            static_cast<unsigned char>(line[2]) == 0xBF) {
            line.erase(0, 3);
        }
        // 去除行尾 \r（Windows换行）
        if (!line.empty() && line.back() == '\r') line.pop_back();

        // 跳过空行与注释
        string trimmed = line;
        size_t first = trimmed.find_first_not_of(" \t");
        if (first == string::npos) continue;
        if (trimmed[first] == '#') continue;
        trimmed.erase(0, first);

        // 解析key=value
        size_t eq = trimmed.find('=');
        if (eq == string::npos) continue;
        string key = trimmed.substr(0, eq);
        string value = trimmed.substr(eq + 1);

        // 去掉key两端空白
        size_t kEnd = key.find_last_not_of(" \t");
        if (kEnd != string::npos) key.erase(kEnd + 1);
        size_t kStart = key.find_first_not_of(" \t");
        if (kStart != string::npos) key.erase(0, kStart);
        // 去掉value两端空白
        size_t vEnd = value.find_last_not_of(" \t");
        if (vEnd != string::npos) value.erase(vEnd + 1);
        size_t vStart = value.find_first_not_of(" \t");
        if (vStart != string::npos) value.erase(0, vStart);

        if (!key.empty()) parsed[key] = value;
    }

    if (parsed.empty()) {
        std::cerr << "[Lang] 语言文件为空或格式错误: " << path << std::endl;
        return false;
    }

    s_Strings = std::move(parsed);
    s_Current = langCode;
    std::cout << "[Lang] 已加载语言 " << langCode << " (" << s_Strings.size() << " 项)" << std::endl;
    return true;
}

bool Lang::Reload() {
    return Load(s_Current);
}

const string& Lang::Get(const string& key) {
    auto it = s_Strings.find(key);
    if (it != s_Strings.end()) return it->second;
    // 未找到时返回key本身（用于发现遗漏的翻译项）
    return key;
}

} // namespace CubeDemo
