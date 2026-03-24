#include "tools/data/analyze_dataframe_tool.hpp"
#include "utils/shell_command.hpp"
#include "utils/shell_escape.hpp"

namespace toolchains {

std::string AnalyzeDataframeTool::name() const {
    return "analyze_dataframe";
}

std::string AnalyzeDataframeTool::description() const {
    return "Analyze CSV data with pandas";
}

std::string AnalyzeDataframeTool::category() const {
    return "data";
}

ToolSchema AnalyzeDataframeTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"csv_path", {{"type", "string"}}},
            {"operation", {{"type", "string"}, {"enum", json::array({"describe", "head", "info", "shape"})}, {"default", "describe"}}}
        }},
        {"required", json::array({"csv_path"})}
    };
    return schema;
}

ToolResult AnalyzeDataframeTool::execute(const json& params) {
    std::string csv_path = params["csv_path"];
    std::string operation = params.value("operation", "describe");

    try {
        std::string script = "import pandas as pd; df=pd.read_csv(" + json(csv_path).dump() + "); print(df." + operation + "())";
        std::string cmd = "python -c " + shell_escape(script);

        shell_command::Result result = shell_command::run(cmd, true);
        if (!result.started) {
            return ToolResult::error_result("EXEC_FAILED", "failed to start Python/pandas command");
        }
        if (result.exit_code != 0) {
            return ToolResult::error_result("EXEC_FAILED", result.output.empty() ? "Python/pandas execution failed" : result.output);
        }

        return ToolResult::success_result({
            {"result", result.output},
            {"operation", operation}
        });

    } catch (const std::exception& e) {
        return ToolResult::error_result("ANALYZE_FAILED", e.what());
    }
}

} // namespace toolchains