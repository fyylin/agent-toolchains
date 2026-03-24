#include "tools/code/find_references_tool.hpp"
#include "utils/shell_command.hpp"
#include "utils/shell_escape.hpp"

namespace toolchains {

std::string FindReferencesTool::name() const {
    return "find_references";
}

std::string FindReferencesTool::description() const {
    return "Find symbol references with ripgrep";
}

std::string FindReferencesTool::category() const {
    return "code";
}

ToolSchema FindReferencesTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"symbol", {{"type", "string"}}},
            {"path", {{"type", "string"}, {"default", "."}}}
        }},
        {"required", json::array({"symbol"})}
    };
    return schema;
}

ToolResult FindReferencesTool::execute(const json& params) {
    std::string symbol = params["symbol"];
    std::string path = params.value("path", ".");

    try {
        std::string pattern = "\\b" + symbol + "\\b";
        std::string cmd = "rg -n -- " + shell_escape(pattern) + " " + shell_escape(path);
        shell_command::Result result = shell_command::run(cmd, true);
        if (!result.started) {
            return ToolResult::error_result("EXEC_FAILED", "failed to start ripgrep");
        }
        if (result.exit_code != 0 && result.exit_code != 1) {
            return ToolResult::error_result("EXEC_FAILED", result.output.empty() ? "ripgrep failed" : result.output);
        }

        return ToolResult::success_result({
            {"references", result.output},
            {"symbol", symbol}
        });

    } catch (const std::exception& e) {
        return ToolResult::error_result("FIND_FAILED", e.what());
    }
}

} // namespace toolchains