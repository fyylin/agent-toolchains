#include "tools/code/search_code_tool.hpp"
#include "utils/shell_command.hpp"
#include "utils/shell_escape.hpp"

namespace toolchains {

std::string SearchCodeTool::name() const {
    return "search_code";
}

std::string SearchCodeTool::description() const {
    return "Search source code with ripgrep";
}

std::string SearchCodeTool::category() const {
    return "code";
}

ToolSchema SearchCodeTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"pattern", {{"type", "string"}}},
            {"path", {{"type", "string"}, {"default", "."}}},
            {"type", {{"type", "string"}, {"enum", json::array({"function", "class", "variable", "any"})}, {"default", "any"}}}
        }},
        {"required", json::array({"pattern"})}
    };
    return schema;
}

ToolResult SearchCodeTool::execute(const json& params) {
    std::string pattern = params["pattern"];
    std::string path = params.value("path", ".");
    std::string type = params.value("type", "any");

    try {
        std::string rg_pattern;
        if (type == "function") {
            rg_pattern =
                "((def|function|fn)\\s+" + pattern + "\\b)|"
                "(\\b" + pattern + "\\b\\s*\\()";
        } else if (type == "class") {
            rg_pattern = "((class|struct)\\s+" + pattern + "\\b)";
        } else {
            rg_pattern = pattern;
        }

        std::string cmd = "rg -n -- " + shell_escape(rg_pattern) + " " + shell_escape(path);
        shell_command::Result result = shell_command::run(cmd, true);
        if (!result.started) {
            return ToolResult::error_result("EXEC_FAILED", "failed to start ripgrep");
        }
        if (result.exit_code != 0 && result.exit_code != 1) {
            return ToolResult::error_result("SEARCH_FAILED", result.output.empty() ? "ripgrep failed" : result.output);
        }

        return ToolResult::success_result({
            {"matches", result.output},
            {"pattern", pattern}
        });

    } catch (const std::exception& e) {
        return ToolResult::error_result("SEARCH_FAILED", e.what());
    }
}

} // namespace toolchains
