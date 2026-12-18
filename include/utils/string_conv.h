// include/utils/string_conv.h
#pragma once

using wstring = std::wstring;

namespace CubeDemo {

class StringConvertor {
public:
    // UTF-8转宽字符串 (wstring)
    static wstring U8_to_Wstring(const string& str);
    // 宽字符串 (wstring) 转UTF-8
    static string Wstring_to_U8(const wstring& wstr);
    // UTF-8转平台本地编码 (ANSI on Windows, UTF-8 elsewhere)
    static string U8_to_Native(const string& str);
    // 平台本地编码转UTF-8
    static string Native_to_U8(const string& str);
};

namespace Utils {
// 转小写：仅处理 ASCII A–Z，UTF-8 多字节（中文）原样保留。
// 供搜索框做大小写不敏感的子串匹配。
inline string ToLower(const string& s) {
    string out = s;
    for (char& c : out) {
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    }
    return out;
}
} // namespace Utils
}
