#include "tools/filesystem/read_file_tool.hpp"
#include "utils/encoding.hpp"
#include <fstream>
#include <filesystem>

#ifdef _WIN32
#include <windows.h>
#endif

namespace toolchains {

std::string ReadFileTool::name() const {
    return "read_file";
}

std::string ReadFileTool::description() const {
    return "读取文件内容，支持多种编码格式（UTF-8、GBK、ASCII）";
}

std::string ReadFileTool::category() const {
    return "filesystem";
}

ToolSchema ReadFileTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"path", {{"type", "string"}, {"description", "文件路径"}}},
            {"encoding", {{"type", "string"}, {"enum", json::array({"utf-8", "gbk", "ascii", "auto"})}, {"default", "utf-8"}}},
            {"max_size_mb", {{"type", "integer"}, {"minimum", 1}, {"maximum", 1024}, {"default", 10}}}
        }},
        {"required", json::array({"path"})}
    };
    return schema;
}

ToolResult ReadFileTool::execute(const json& params) {
    std::string path = params["path"];
    std::string encoding_str = params.value("encoding", "utf-8");
    int max_size_mb = params.value("max_size_mb", 10);

    try {
        // 检查文件大小
        std::filesystem::path file_path = encoding::utf8_to_path(path);
        if (!std::filesystem::exists(file_path)) {
            return ToolResult::error_result("FILE_NOT_FOUND", "文件不存在: " + path);
        }

        auto file_size = std::filesystem::file_size(file_path);
        if (file_size > static_cast<size_t>(max_size_mb) * 1024 * 1024) {
            return ToolResult::error_result("FILE_TOO_LARGE", "文件超过最大限制");
        }

        // 读取文件
        std::ifstream file(file_path, std::ios::binary);

        if (!file) {
            return ToolResult::error_result("PERMISSION_DENIED", "无法打开文件");
        }

        std::vector<uint8_t> data((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
        file.close();

        // 检测编码
        encoding::Encoding detected_encoding = encoding::detect_encoding(data);
        std::string content(data.begin(), data.end());

        // 转换编码
        if (encoding_str != "auto") {
            encoding::Encoding target_encoding = encoding::encoding_from_string(encoding_str);
            if (detected_encoding != target_encoding && detected_encoding != encoding::Encoding::UNKNOWN) {
                content = encoding::convert_encoding(content, detected_encoding, target_encoding);
            }
        }

        // 统计行数
        int64_t lines = static_cast<int64_t>(std::count(content.begin(), content.end(), '\n')) + 1;

        return ToolResult::success_result({
            {"content", content},
            {"size", static_cast<int64_t>(file_size)},
            {"encoding", encoding::encoding_to_string(detected_encoding)},
            {"lines", lines}
        });

    } catch (const std::exception& e) {
        return ToolResult::error_result("EXECUTION_FAILED", e.what());
    }
}

} // namespace toolchains
