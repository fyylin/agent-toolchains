#include "tools/filesystem/write_file_tool.hpp"
#include "utils/encoding.hpp"
#include <fstream>
#include <filesystem>

#ifdef _WIN32
#include <windows.h>
#endif

namespace toolchains {

std::string WriteFileTool::name() const {
    return "write_file";
}

std::string WriteFileTool::description() const {
    return "写入内容到文件，支持创建新文件或覆盖现有文件";
}

std::string WriteFileTool::category() const {
    return "filesystem";
}

ToolSchema WriteFileTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"path", {{"type", "string"}}},
            {"content", {{"type", "string"}}},
            {"encoding", {{"type", "string"}, {"enum", json::array({"utf-8", "gbk"})}, {"default", "utf-8"}}},
            {"create_dirs", {{"type", "boolean"}, {"default", true}}},
            {"append", {{"type", "boolean"}, {"default", false}}}
        }},
        {"required", json::array({"path", "content"})}
    };
    return schema;
}

ToolResult WriteFileTool::execute(const json& params) {
    std::string path = params["path"];
    std::string content = params["content"];
    std::string encoding_str = params.value("encoding", "utf-8");
    bool create_dirs = params.value("create_dirs", true);
    bool append = params.value("append", false);

    try {
        std::filesystem::path file_path = encoding::utf8_to_path(path);

        // 创建目录
        if (create_dirs && file_path.has_parent_path()) {
            std::filesystem::create_directories(file_path.parent_path());
        }

        bool existed = std::filesystem::exists(file_path);

        // 编码转换
        encoding::Encoding target_encoding = encoding::encoding_from_string(encoding_str);
        if (target_encoding == encoding::Encoding::GBK) {
#ifdef _WIN32
            content = encoding::utf8_to_ansi(content);
#endif
        }

        // 写入文件
        std::ofstream file(file_path, append ? (std::ios::binary | std::ios::app) : std::ios::binary);

        if (!file) {
            return ToolResult::error_result("PERMISSION_DENIED", "无法写入文件");
        }

        file.write(content.c_str(), content.size());
        file.close();

        return ToolResult::success_result({
            {"path", path},
            {"size", static_cast<int>(content.size())},
            {"created", !existed}
        });

    } catch (const std::exception& e) {
        return ToolResult::error_result("EXECUTION_FAILED", e.what());
    }
}

} // namespace toolchains
