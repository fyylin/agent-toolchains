#include "tools/filesystem/edit_file_tool.hpp"
#include "utils/encoding.hpp"
#include <fstream>
#include <filesystem>
#include <algorithm>

#ifdef _WIN32
#include <windows.h>
#endif

namespace toolchains {

std::string EditFileTool::name() const {
    return "edit_file";
}

std::string EditFileTool::description() const {
    return "精确替换文件中的文本内容（old_string → new_string）";
}

std::string EditFileTool::category() const {
    return "filesystem";
}

ToolSchema EditFileTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"path", {{"type", "string"}, {"description", "文件路径"}}},
            {"old_string", {{"type", "string"}, {"description", "要替换的文本"}}},
            {"new_string", {{"type", "string"}, {"description", "替换后的文本"}}},
            {"replace_all", {{"type", "boolean"}, {"default", false}, {"description", "是否替换所有匹配"}}}
        }},
        {"required", json::array({"path", "old_string", "new_string"})}
    };
    return schema;
}

ToolResult EditFileTool::execute(const json& params) {
    std::string path = params["path"];
    std::string old_string = params["old_string"];
    std::string new_string = params["new_string"];
    bool replace_all = params.value("replace_all", false);

    try {
        std::filesystem::path file_path = encoding::utf8_to_path(path);
        if (!std::filesystem::exists(file_path)) {
            return ToolResult::error_result("FILE_NOT_FOUND", "文件不存在: " + path);
        }

        std::ifstream file(file_path, std::ios::binary);

        if (!file) {
            return ToolResult::error_result("PERMISSION_DENIED", "无法打开文件");
        }

        std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
        file.close();

        int count = 0;
        size_t pos = 0;

        if (replace_all) {
            while ((pos = content.find(old_string, pos)) != std::string::npos) {
                content.replace(pos, old_string.length(), new_string);
                pos += new_string.length();
                count++;
            }
        } else {
            pos = content.find(old_string);
            if (pos != std::string::npos) {
                content.replace(pos, old_string.length(), new_string);
                count = 1;
            }
        }

        if (count == 0) {
            return ToolResult::error_result("NOT_FOUND", "未找到要替换的文本");
        }

        std::ofstream out_file(file_path, std::ios::binary);

        if (!out_file) {
            return ToolResult::error_result("PERMISSION_DENIED", "无法写入文件");
        }

        out_file << content;
        out_file.close();

        return ToolResult::success_result({
            {"replaced", count},
            {"size", static_cast<int>(content.size())}
        });

    } catch (const std::exception& e) {
        return ToolResult::error_result("EXECUTION_FAILED", e.what());
    }
}

} // namespace toolchains
