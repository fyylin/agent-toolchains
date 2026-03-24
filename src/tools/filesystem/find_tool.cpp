#include "tools/filesystem/find_tool.hpp"
#include "utils/encoding.hpp"
#include <filesystem>
#include <regex>

namespace fs = std::filesystem;

namespace toolchains {

static std::string glob_to_regex(const std::string& pattern) {
    std::string result;
    for (char c : pattern) {
        if (c == '*') result += ".*";
        else if (c == '?') result += ".";
        else if (c == '.') result += "\\.";
        else result += c;
    }
    return result;
}

ToolResult FindTool::execute(const json& params) {
    try {
        std::string path = params.value("path", ".");
        std::string pattern = params.value("pattern", "");
        std::string type = params.value("type", "file");

        if (pattern.empty()) {
            return ToolResult::error_result("INVALID_PARAMS", "pattern required");
        }

        std::regex re(glob_to_regex(pattern));
        json results = json::array();
        fs::path root_path = encoding::utf8_to_path(path);

        for (const auto& entry : fs::recursive_directory_iterator(root_path)) {
            bool match_type = (type == "file" && entry.is_regular_file()) ||
                              (type == "dir" && entry.is_directory());

            std::string filename = encoding::path_to_utf8(entry.path().filename());
            if (match_type && std::regex_match(filename, re)) {
                results.push_back(encoding::path_to_utf8(entry.path()));
            }
        }

        return ToolResult::success_result({
            {"files", results},
            {"count", results.size()}
        });
    } catch (const std::exception& e) {
        return ToolResult::error_result("FIND_ERROR", e.what());
    }
}

} // namespace toolchains
