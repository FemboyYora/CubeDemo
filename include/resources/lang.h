// include/resources/lang.h
#pragma once

namespace CubeDemo {

// 多语言管理器。从resources/lang/*.lang加载key=value文本。
// 未找到的key会原样返回，便于发现遗漏的翻译项。
class Lang {
public:
    // 语言文件目录（相对程序工作目录bin/）
    static constexpr const char* DIR = "../resources/lang/";

    // 加载指定语言（如"zh_cn"/"en_us"），成功返回true
    static bool Load(const string& langCode);

    // 重新加载当前语言
    static bool Reload();

    // 查询文本；key不存在时返回key本身
    static const string& Get(const string& key);

    // 当前语言代码
    static const string& Current() { return s_Current; }

    // 支持的语言列表（用于设置界面下拉框）
    // 由 resources/lang/*.lang 动态扫描得到：code 为文件名（不含扩展名），
    // displayName 为文件内 language= 的值。新增语言只需放入符合格式的 .lang 文件。
    struct LanguageInfo {
        string code;
        string displayName;
    };
    static const std::vector<LanguageInfo>& Available();

    // 格式化查询：把文本中的 {0} {1} ... 依次替换为参数
    template<typename... Args>
    static string Fmt(const string& key, Args&&... args) {
        string text = Get(key);
        std::vector<string> params = { ToString(std::forward<Args>(args))... };
        for (size_t i = 0; i < params.size(); ++i) {
            string token = "{" + std::to_string(i) + "}";
            size_t pos = 0;
            while ((pos = text.find(token, pos)) != string::npos) {
                text.replace(pos, token.size(), params[i]);
                pos += params[i].size();
            }
        }
        return text;
    }

private:
    template<typename T>
    static string ToString(T&& v) {
        if constexpr (std::is_convertible_v<T, string>) return string(v);
        else return std::to_string(v);
    }
    static string s_Current;
    static std::unordered_map<string, string> s_Strings;
};

} // namespace CubeDemo

// 便捷宏：L("some.key") 返回const string&
#define L(key) CubeDemo::Lang::Get(key)
// 格式化宏：LF("key", arg0, arg1...)
#define LF(key, ...) CubeDemo::Lang::Fmt(key, __VA_ARGS__)
