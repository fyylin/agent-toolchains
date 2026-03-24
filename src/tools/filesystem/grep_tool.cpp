#include "tools/filesystem/grep_tool.hpp"
#include "utils/encoding.hpp"
#include <fstream>
#include <filesystem>
#include <regex>
#include <sstream>

#ifdef _WIN32
#include <windows.h>
#endif

namespace toolchains {

std::string GrepTool::name() const {
    return "grep_content";
}

std::string GrepTool::description() const {
    return "在文件中搜索匹配的内容，支持正则表达式、上下文行、行号";
}

std::string GrepTool::category() const {
    return "filesystem";
}

ToolSchema GrepTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"path", {{"type", "string"}, {"description", "文件路径"}}},
            {"pattern", {{"type", "string"}, {"description", "搜索模式（正则表达式）"}}},
            {"context", {{"type", "integer"}, {"minimum", 0}, {"default", 0}, {"description", "上下文行数"}}},
            {"line_number", {{"type", "boolean"}, {"default", true}, {"description", "显示行号"}}},
            {"count_only", {{"type", "boolean"}, {"default", false}, {"description", "仅返回匹配数量"}}}
        }},
        {"required", json::array({"path", "pattern"})}
    };
    return schema;
}

ToolResult GrepTool::execute(const json& params) {
    std::string path = params["path"];
    std::string pattern = params["pattern"];
    int context = params.value("context", 0);
    bool line_number = params.value("line_number", true);
    bool count_only = params.value("count_only", false);

    try {
        std::filesystem::path file_path = encoding::utf8_to_path(path);
        if (!std::filesystem::exists(file_path)) {
            return ToolResult::error_result("FILE_NOT_FOUND", "文件不存在: " + path);
        }

        std::ifstream file(file_path);

        if (!file) {
            return ToolResult::error_result("PERMISSION_DENIED", "无法打开文件");
        }

        std::regex regex_pattern(pattern);
        std::vector<std::string> lines;
        std::string line;

        while (std::getline(file, line)) {
            lines.push_back(line);
        }
        file.close();

        std::vector<int> match_lines;
        for (size_t i = 0; i < lines.size(); i++) {
            if (std::regex_search(lines[i], regex_pattern)) {
                match_lines.push_back(static_cast<int>(i));
            }
        }

        if (count_only) {
            return ToolResult::success_result({
                {"count", static_cast<int>(match_lines.size())}
            });
        }

        json matches = json::array();
        for (int match_line : match_lines) {
            json match_obj;
            if (line_number) {
                match_obj["line"] = match_line + 1;
            }
            match_obj["content"] = lines[match_line];

            if (context > 0) {
                json before = json::array();
                json after = json::array();

                int start = (match_line - context) > 0 ? (match_line - context) : 0;
                for (int i = start; i < match_line; i++) {
                    before.push_back(lines[i]);
                }

                int end = (match_line + context + 1) < static_cast<int>(lines.size()) ? (match_line + context + 1) : static_cast<int>(lines.size());
                for (int i = match_line + 1; i < end; i++) {
                    after.push_back(lines[i]);
                }

                match_obj["before"] = before;
                match_obj["after"] = after;
            }

            matches.push_back(match_obj);
        }

        return ToolResult::success_result({
            {"matches", matches},
            {"count", static_cast<int>(match_lines.size())}
        });

    } catch (const std::regex_error&) {
        return ToolResult::error_result("INVALID_PATTERN", "无效的正则表达式");
    } catch (const std::exception& e) {
        return ToolResult::error_result("EXECUTION_FAILED", e.what());
    }
}

} // namespace toolchains
