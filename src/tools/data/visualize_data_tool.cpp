#include "tools/data/visualize_data_tool.hpp"
#include "utils/shell_command.hpp"
#include "utils/shell_escape.hpp"

namespace toolchains {

std::string VisualizeDataTool::name() const {
    return "visualize_data";
}

std::string VisualizeDataTool::description() const {
    return "Visualize CSV data with matplotlib";
}

std::string VisualizeDataTool::category() const {
    return "data";
}

ToolSchema VisualizeDataTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"csv_path", {{"type", "string"}}},
            {"output", {{"type", "string"}}},
            {"chart_type", {{"type", "string"}, {"enum", json::array({"line", "bar", "scatter", "hist"})}, {"default", "line"}}},
            {"x_column", {{"type", "string"}}},
            {"y_column", {{"type", "string"}}}
        }},
        {"required", json::array({"csv_path", "output"})}
    };
    return schema;
}

ToolResult VisualizeDataTool::execute(const json& params) {
    std::string csv_path = params["csv_path"];
    std::string output = params["output"];
    std::string chart_type = params.value("chart_type", "line");
    std::string x_col = params.value("x_column", "");
    std::string y_col = params.value("y_column", "");

    try {
        std::string script = "import pandas as pd; import matplotlib.pyplot as plt; "
                             "df=pd.read_csv(" + json(csv_path).dump() + "); ";

        if (!x_col.empty() && !y_col.empty()) {
            script += "df.plot(x=" + json(x_col).dump() + ", y=" + json(y_col).dump() +
                      ", kind=" + json(chart_type).dump() + "); ";
        } else {
            script += "df.plot(kind=" + json(chart_type).dump() + "); ";
        }

        script += "plt.savefig(" + json(output).dump() + ")";

        shell_command::Result result = shell_command::run("python -c " + shell_escape(script), true);
        if (!result.started) {
            return ToolResult::error_result("VISUALIZE_FAILED", "failed to start Python/matplotlib command");
        }
        if (result.exit_code != 0) {
            return ToolResult::error_result("VISUALIZE_FAILED", result.output.empty() ? "data visualization failed" : result.output);
        }

        return ToolResult::success_result({
            {"output", output}
        });

    } catch (const std::exception& e) {
        return ToolResult::error_result("VISUALIZE_FAILED", e.what());
    }
}

} // namespace toolchains