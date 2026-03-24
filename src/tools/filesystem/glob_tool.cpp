#include "tools/filesystem/glob_tool.hpp"
#include "utils/encoding.hpp"
#include <filesystem>
#include <algorithm>

#ifdef _WIN32
#include <windows.h>
#endif

namespace toolchains {

std::string GlobTool::name() const {
    return "glob_files";
}

std::string GlobTool::description() const {
    return "高级文件模式匹配，支持 **/*.cpp 递归匹配";
}

std::string GlobTool::category() const {
    return "filesystem";
}

ToolSchema GlobTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"path", {{"type", "string"}, {"description", "搜索路径"}, {"default", "."}}},
            {"pattern", {{"type", "string"}, {"description", "匹配模式（支持 * 和 **）"}}},
            {"max_results", {{"type", "integer"}, {"minimum", 1}, {"default", 1000}}}
        }},
        {"required", json::array({"pattern"})}
    };
    return schema;
}

bool GlobTool::match_pattern(const std::string& path, const std::string& pattern) const {
    size_t p_idx = 0, s_idx = 0;
    size_t star_idx = std::string::npos, match_idx = 0;

    while (s_idx < path.size()) {
        if (p_idx < pattern.size() && (pattern[p_idx] == path[s_idx] || pattern[p_idx] == '?')) {
            p_idx++;
            s_idx++;
        } else if (p_idx < pattern.size() && pattern[p_idx] == '*') {
            star_idx = p_idx;
            match_idx = s_idx;
            p_idx++;
        } else if (star_idx != std::string::npos) {
            p_idx = star_idx + 1;
            match_idx++;
            s_idx = match_idx;
        } else {
            return false;
        }
    }

    while (p_idx < pattern.size() && pattern[p_idx] == '*') {
        p_idx++;
    }

    return p_idx == pattern.size();
}

ToolResult GlobTool::execute(const json& params) {
    std::string base_path = params.value("path", ".");
    std::string pattern = params["pattern"];
    int max_results = params.value("max_results", 1000);

    try {
        std::filesystem::path search_path = encoding::utf8_to_path(base_path);
        if (!std::filesystem::exists(search_path)) {
            return ToolResult::error_result("PATH_NOT_FOUND", "路径不存在: " + base_path);
        }

        bool recursive = pattern.find("**") != std::string::npos;
        std::string file_pattern = pattern;

        if (recursive) {
            size_t pos = pattern.find("**/");
            if (pos != std::string::npos) {
                file_pattern = pattern.substr(pos + 3);
            }
        }

        json matches = json::array();
        int count = 0;

        auto process_entry = [&](const std::filesystem::directory_entry& entry) {
            if (count >= max_results) return;

            std::string rel_path = encoding::path_to_utf8(std::filesystem::relative(entry.path(), search_path));
            std::replace(rel_path.begin(), rel_path.end(), '\\', '/');

            if (match_pattern(rel_path, recursive ? pattern : file_pattern)) {
                matches.push_back(encoding::path_to_utf8(entry.path()));
                count++;
            }
        };

        if (recursive) {
            for (const auto& entry : std::filesystem::recursive_directory_iterator(search_path)) {
                if (entry.is_regular_file()) {
                    process_entry(entry);
                }
            }
        } else {
            for (const auto& entry : std::filesystem::directory_iterator(search_path)) {
                if (entry.is_regular_file()) {
                    process_entry(entry);
                }
            }
        }

        return ToolResult::success_result({
            {"files", matches},
            {"count", count}
        });

    } catch (const std::exception& e) {
        return ToolResult::error_result("EXECUTION_FAILED", e.what());
    }
}

} // namespace toolchains
