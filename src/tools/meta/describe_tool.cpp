#include "tools/meta/describe_tool.hpp"

namespace toolchains {

ToolResult DescribeTool::execute(const json& params) {
    try {
        std::string tool_name = params.value("name", "");
        if (tool_name.empty()) {
            return ToolResult::error_result("INVALID_PARAMS", "name required");
        }

        auto tool = registry_->get_tool(tool_name);
        if (!tool) {
            return ToolResult::error_result("NOT_FOUND", "Tool not found");
        }

        auto schema = tool->schema();
        return ToolResult::success_result({
            {"name", tool->name()},
            {"description", tool->description()},
            {"category", tool->category()},
            {"schema", schema.parameters},
            {"idempotent", tool->is_idempotent()}
        });
    } catch (const std::exception& e) {
        return ToolResult::error_result("DESCRIBE_ERROR", e.what());
    }
}

} // namespace toolchains
