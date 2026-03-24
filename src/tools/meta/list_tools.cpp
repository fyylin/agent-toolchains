#include "tools/meta/list_tools.hpp"

namespace toolchains {

ToolResult ListToolsTool::execute(const json& params) {
    try {
        std::string filter_category = params.value("category", "");
        auto tool_names = registry_->list_tools();

        json tools = json::array();
        for (const auto& name : tool_names) {
            auto tool = registry_->get_tool(name);
            if (!filter_category.empty() && tool->category() != filter_category) {
                continue;
            }
            tools.push_back({
                {"name", tool->name()},
                {"description", tool->description()},
                {"category", tool->category()}
            });
        }

        return ToolResult::success_result({
            {"tools", tools},
            {"count", tools.size()}
        });
    } catch (const std::exception& e) {
        return ToolResult::error_result("LIST_ERROR", e.what());
    }
}

} // namespace toolchains
