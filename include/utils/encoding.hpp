#pragma once

#include <string>
#include <vector>
#include <cstdint>
#include <filesystem>

namespace toolchains {
namespace encoding {

/**
 * 编码类型
 */
enum class Encoding {
    UTF8,
    GBK,
    GB2312,
    BIG5,
    ASCII,
    UNKNOWN
};

/**
 * 自动检测文本编码
 */
Encoding detect_encoding(const std::vector<uint8_t>& data);

/**
 * 编码转换
 */
std::string convert_encoding(
    const std::string& text,
    Encoding from,
    Encoding to
);

/**
 * UTF-8 验证
 */
bool is_valid_utf8(const std::string& text);

#ifdef _WIN32
/**
 * Windows 宽字符转换
 */
std::wstring utf8_to_wide(const std::string& utf8);
std::string wide_to_utf8(const std::wstring& wide);

/**
 * Windows ANSI 转换（支持 GBK）
 */
std::string ansi_to_utf8(const std::string& ansi);
std::string utf8_to_ansi(const std::string& utf8);
#endif

/**
 * UTF-8 路径转换
 */
std::filesystem::path utf8_to_path(const std::string& utf8);
std::string path_to_utf8(const std::filesystem::path& path);

/**
 * 编码名称转换
 */
Encoding encoding_from_string(const std::string& name);
std::string encoding_to_string(Encoding encoding);

} // namespace encoding
} // namespace toolchains
