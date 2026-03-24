#include "tools/text/apply_patch_tool.hpp"
#include "utils/encoding.hpp"
#include <fstream>
#include <sstream>
#include <regex>

namespace toolchains {

std::string ApplyPatchTool::name() const {
    return "apply_patch";
}

std::string ApplyPatchTool::description() const {
    return "应用 unified diff 补丁到文件";
}

std::string ApplyPatchTool::category() const {
    return "text";
}

ToolSchema ApplyPatchTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"path", {{"type", "string"}}},
            {"patch", {{"type", "string"}}},
            {"dry_run", {{"type", "boolean"}, {"default", false}}}
        }},
        {"required", json::array({"path", "patch"})}
    };
    return schema;
}

ToolResult ApplyPatchTool::execute(const json& params) {
    std::string path = params["path"];
    std::string patch = params["patch"];
    bool dry_run = params.value("dry_run", false);

    try {
        // 读取原文件
        std::ifstream file(encoding::utf8_to_wide(path));
        if (!file) {
            return ToolResult::error_result("FILE_NOT_FOUND", "文件不存在");
        }

        std::vector<std::string> lines;
        std::string line;
        while (std::getline(file, line)) {
            lines.push_back(line);
        }
        file.close();

        // 解析补丁
        std::istringstream patch_stream(patch);
        std::vector<std::string> result = lines;
        int offset = 0;

        while (std::getline(patch_stream, line)) {
            if (line.empty() || line[0] == '@') continue;

            if (line[0] == '-') {
                // 删除行
                std::string content = line.substr(1);
                for (size_t i = 0; i < result.size(); ++i) {
                    if (result[i] == content) {
                        result.erase(result.begin() + i);
                        offset--;
                        break;
                    }
                }
            } else if (line[0] == '+') {
                // 添加行
                result.push_back(line.substr(1));
                offset++;
            }
        }

        if (dry_run) {
            return ToolResult::success_result({
                {"dry_run", true},
                {"changes", offset}
            });
        }

        // 写回文件
        std::ofstream out(encoding::utf8_to_wide(path));
        for (const auto& l : result) {
            out << l << "\n";
        }

        return ToolResult::success_result({
            {"path", path},
            {"changes", offset}
        });

    } catch (const std::exception& e) {
        return ToolResult::error_result("PATCH_FAILED", e.what());
    }
}

} // namespace toolchains
