#include "tools/meta/pipeline_tool.hpp"

namespace toolchains {

ToolResult PipelineTool::execute(const json& params) {
    try {
        if (params.find("steps") == params.end() || !params["steps"].is_array()) {
            return ToolResult::error_result("INVALID_PARAMS", "steps array required");
        }

        auto steps = params["steps"];
        json results = json::array();
        json last_output;

        for (size_t i = 0; i < steps.size(); ++i) {
            auto step = steps[i];
            std::string tool_name = step.value("tool", "");
            json tool_params = step.value("params", json::object());

            if (tool_name.empty()) {
                return ToolResult::error_result("INVALID_STEP",
                    "Step " + std::to_string(i) + " missing tool name");
            }

            // 支持 $prev 引用上一步输出
            if (i > 0 && tool_params.find("$prev") != tool_params.end()) {
                tool_params["input"] = last_output;
                tool_params.erase("$prev");
            }

            auto result = executor_->execute(tool_name, tool_params);

            if (!result.success) {
                return ToolResult::error_result("PIPELINE_FAILED",
                    "Step " + std::to_string(i) + " (" + tool_name + ") failed: " + result.error);
            }

            last_output = result.data;
            results.push_back({
                {"step", i},
                {"tool", tool_name},
                {"result", result.data}
            });
        }

        return ToolResult::success_result({
            {"steps", results},
            {"final_output", last_output}
        });
    } catch (const std::exception& e) {
        return ToolResult::error_result("PIPELINE_ERROR", e.what());
    }
}

} // namespace toolchains
