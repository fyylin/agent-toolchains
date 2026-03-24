#include "tools/filesystem/list_dir_tool.hpp"
#include "utils/encoding.hpp"
#include <filesystem>
#include <algorithm>

#ifdef _WIN32
#include <windows.h>
#endif

namespace toolchains {

std::string ListDirTool::name() const {
    return "list_dir";
}

std::string ListDirTool::description() const {
    return "列出目录内容，支持递归和模式匹配";
}

std::string ListDirTool::category() const {
    return "filesystem";
}

ToolSchema ListDirTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"path", {{"type", "string"}}},
            {"recursive", {{"type", "boolean"}, {"default", false}}},
            {"pattern", {{"type", "string"}}},
            {"include_hidden", {{"type", "boolean"}, {"default", false}}},
            {"max_depth", {{"type", "integer"}, {"minimum", 1}, {"maximum", 10}}}
        }},
        {"required", json::array({"path"})}
    };
    return schema;
}

bool ListDirTool::match_pattern(const std::string& name, const std::string& pattern) {
    if (pattern.empty()) return true;

    // 简化的 glob 匹配
    if (pattern == "*") return true;
    if (pattern.find('*') != std::string::npos) {
        std::string ext = pattern.substr(pattern.find('*') + 1);
        return name.size() >= ext.size() &&
               name.compare(name.size() - ext.size(), ext.size(), ext) == 0;
    }

    return name == pattern;
}

void ListDirTool::list_recursive(const std::filesystem::path& dir,
                                 json& files,
                                 int64_t& total_size,
                                 int depth,
                                 int max_depth,
                                 const std::string& pattern,
                                 bool include_hidden) {
    if (max_depth > 0 && depth >= max_depth) return;

    try {
        for (const auto& entry : std::filesystem::directory_iterator(dir)) {
            std::string name = encoding::path_to_utf8(entry.path().filename());
            if (!include_hidden && !name.empty() && name[0] == '.') {
                continue;
            }

            const bool include_entry = match_pattern(name, pattern);
            if (include_entry) {
                json file_info = {
                    {"name", name},
                    {"path", encoding::path_to_utf8(entry.path())},
                    {"is_dir", entry.is_directory()}
                };

                if (!entry.is_directory()) {
                    auto size = std::filesystem::file_size(entry);
                    file_info["size"] = static_cast<int>(size);
                    total_size += size;
                }

                auto ftime = std::filesystem::last_write_time(entry);
                auto sctp = std::chrono::time_point_cast<std::chrono::system_clock::duration>(
                    ftime - std::filesystem::file_time_type::clock::now() + std::chrono::system_clock::now()
                );
                file_info["modified_time"] = std::chrono::system_clock::to_time_t(sctp);

                files.push_back(file_info);
            }

            if (entry.is_directory()) {
                list_recursive(entry.path(), files, total_size, depth + 1, max_depth, pattern, include_hidden);
            }
        }
    } catch (...) {
        // 忽略无权限的目录
    }
}

ToolResult ListDirTool::execute(const json& params) {
    std::string path = params["path"];
    bool recursive = params.value("recursive", false);
    std::string pattern = params.value("pattern", "");
    bool include_hidden = params.value("include_hidden", false);
    int max_depth = params.value("max_depth", 0);

    try {
        std::filesystem::path dir_path = encoding::utf8_to_path(path);
        if (!std::filesystem::exists(dir_path)) {
            return ToolResult::error_result("DIR_NOT_FOUND", "目录不存在: " + path);
        }

        if (!std::filesystem::is_directory(dir_path)) {
            return ToolResult::error_result("NOT_A_DIRECTORY", "路径不是目录: " + path);
        }

        json files = json::array();
        int64_t total_size = 0;

        if (recursive) {
            list_recursive(dir_path, files, total_size, 0, max_depth, pattern, include_hidden);
        } else {
            for (const auto& entry : std::filesystem::directory_iterator(dir_path)) {
                std::string name = encoding::path_to_utf8(entry.path().filename());

                // 跳过隐藏文件
                if (!include_hidden && !name.empty() && name[0] == '.') continue;

                // 模式匹配
                if (!match_pattern(name, pattern)) continue;

                json file_info = {
                    {"name", name},
                    {"path", encoding::path_to_utf8(entry.path())},
                    {"is_dir", entry.is_directory()}
                };

                if (!entry.is_directory()) {
                    auto size = std::filesystem::file_size(entry);
                    file_info["size"] = static_cast<int>(size);
                    total_size += size;
                }

                auto ftime = std::filesystem::last_write_time(entry);
                auto sctp = std::chrono::time_point_cast<std::chrono::system_clock::duration>(
                    ftime - std::filesystem::file_time_type::clock::now() + std::chrono::system_clock::now()
                );
                file_info["modified_time"] = std::chrono::system_clock::to_time_t(sctp);

                files.push_back(file_info);
            }
        }

        return ToolResult::success_result({
            {"files", files},
            {"total_count", static_cast<int>(files.size())},
            {"total_size", static_cast<int>(total_size)}
        });

    } catch (const std::exception& e) {
        return ToolResult::error_result("EXECUTION_FAILED", e.what());
    }
}

} // namespace toolchains
