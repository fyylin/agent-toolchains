#include "utils/encoding.hpp"
#include <algorithm>
#include <filesystem>

#ifdef _WIN32
#include <windows.h>
#endif

namespace toolchains {
namespace encoding {

Encoding detect_encoding(const std::vector<uint8_t>& data) {
    if (data.size() < 3) return Encoding::ASCII;

    // UTF-8 BOM
    if (data[0] == 0xEF && data[1] == 0xBB && data[2] == 0xBF) {
        return Encoding::UTF8;
    }

    // UTF-8 验证
    bool is_utf8 = true;
    for (size_t i = 0; i < data.size(); ) {
        if ((data[i] & 0x80) == 0) {
            i++;
        } else if ((data[i] & 0xE0) == 0xC0) {
            if (i + 1 >= data.size() || (data[i+1] & 0xC0) != 0x80) {
                is_utf8 = false;
                break;
            }
            i += 2;
        } else if ((data[i] & 0xF0) == 0xE0) {
            if (i + 2 >= data.size() || (data[i+1] & 0xC0) != 0x80 || (data[i+2] & 0xC0) != 0x80) {
                is_utf8 = false;
                break;
            }
            i += 3;
        } else if ((data[i] & 0xF8) == 0xF0) {
            if (i + 3 >= data.size()) {
                is_utf8 = false;
                break;
            }
            i += 4;
        } else {
            is_utf8 = false;
            break;
        }
    }

    if (is_utf8) return Encoding::UTF8;

    // 简化的 GBK 检测
    return Encoding::GBK;
}

bool is_valid_utf8(const std::string& text) {
    std::vector<uint8_t> data(text.begin(), text.end());
    return detect_encoding(data) == Encoding::UTF8;
}

#ifdef _WIN32
std::wstring utf8_to_wide(const std::string& utf8) {
    if (utf8.empty()) return L"";

    int size = MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), -1, nullptr, 0);
    if (size == 0) return L"";

    std::wstring result(size - 1, 0);
    MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), -1, &result[0], size);

    return result;
}

std::string wide_to_utf8(const std::wstring& wide) {
    if (wide.empty()) return "";

    int size = WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), -1, nullptr, 0, nullptr, nullptr);
    if (size == 0) return "";

    std::string result(size - 1, 0);
    WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), -1, &result[0], size, nullptr, nullptr);

    return result;
}

std::string ansi_to_utf8(const std::string& ansi) {
    if (ansi.empty()) return "";

    int wide_size = MultiByteToWideChar(CP_ACP, 0, ansi.c_str(), -1, nullptr, 0);
    if (wide_size == 0) return "";

    std::wstring wide(wide_size - 1, 0);
    MultiByteToWideChar(CP_ACP, 0, ansi.c_str(), -1, &wide[0], wide_size);

    return wide_to_utf8(wide);
}

std::string utf8_to_ansi(const std::string& utf8) {
    if (utf8.empty()) return "";

    std::wstring wide = utf8_to_wide(utf8);

    int size = WideCharToMultiByte(CP_ACP, 0, wide.c_str(), -1, nullptr, 0, nullptr, nullptr);
    if (size == 0) return "";

    std::string result(size - 1, 0);
    WideCharToMultiByte(CP_ACP, 0, wide.c_str(), -1, &result[0], size, nullptr, nullptr);

    return result;
}
#endif

std::filesystem::path utf8_to_path(const std::string& utf8) {
#ifdef _WIN32
    return std::filesystem::path(utf8_to_wide(utf8));
#else
    return std::filesystem::path(utf8);
#endif
}

std::string path_to_utf8(const std::filesystem::path& path) {
#ifdef _WIN32
    return wide_to_utf8(path.wstring());
#else
    return path.string();
#endif
}

Encoding encoding_from_string(const std::string& name) {
    std::string lower = name;
    std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

    if (lower == "utf-8" || lower == "utf8") return Encoding::UTF8;
    if (lower == "gbk") return Encoding::GBK;
    if (lower == "gb2312") return Encoding::GB2312;
    if (lower == "big5") return Encoding::BIG5;
    if (lower == "ascii") return Encoding::ASCII;

    return Encoding::UNKNOWN;
}

std::string encoding_to_string(Encoding encoding) {
    switch (encoding) {
        case Encoding::UTF8: return "utf-8";
        case Encoding::GBK: return "gbk";
        case Encoding::GB2312: return "gb2312";
        case Encoding::BIG5: return "big5";
        case Encoding::ASCII: return "ascii";
        default: return "unknown";
    }
}

std::string convert_encoding(const std::string& text, Encoding from, Encoding to) {
    // 简化实现，实际应使用 iconv 或 ICU
    if (from == to) return text;

#ifdef _WIN32
    if (from == Encoding::GBK && to == Encoding::UTF8) {
        return ansi_to_utf8(text);
    }
    if (from == Encoding::UTF8 && to == Encoding::GBK) {
        return utf8_to_ansi(text);
    }
#endif

    return text;
}

} // namespace encoding
} // namespace toolchains
