#include "tools/cognitive/router_tool.hpp"

namespace toolchains {

std::string RouterTool::name() const {
    return "router";
}

std::string RouterTool::description() const {
    return "智能路由器（任务分类、工具选择）";
}

std::string RouterTool::category() const {
    return "cognitive";
}

ToolSchema RouterTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"action", {{"type", "string"}, {"enum", json::array({"route", "select_tool", "classify"})}}},
            {"task", {{"type", "string"}}},
            {"candidates", {{"type", "array"}}}
        }},
        {"required", json::array({"action", "task"})}
    };
    return schema;
}

ToolResult RouterTool::execute(const json& params) {
    std::string action = params["action"];
    std::string task = params["task"];

    try {
        if (action == "route") {
            std::string category;
            std::string agent_type;

            if (task.find("代码") != std::string::npos || task.find("编程") != std::string::npos) {
                category = "coding";
                agent_type = "coding_agent";
            }
            else if (task.find("搜索") != std::string::npos || task.find("查找") != std::string::npos) {
                category = "search";
                agent_type = "search_agent";
            }
            else if (task.find("分析") != std::string::npos || task.find("数据") != std::string::npos) {
                category = "analysis";
                agent_type = "analysis_agent";
            }
            else {
                category = "general";
                agent_type = "general_agent";
            }

            return ToolResult::success_result({
                {"task", task},
                {"category", category},
                {"agent_type", agent_type}
            });
        }
        else if (action == "select_tool") {
            json candidates = params.value("candidates", json::array());
            std::string selected;
            int max_score = 0;

            for (const auto& tool : candidates) {
                std::string tool_name = tool.get<std::string>();
                int score = 0;

                if (task.find("文件") != std::string::npos && tool_name.find("file") != std::string::npos) {
                    score += 10;
                }
                if (task.find("执行") != std::string::npos && tool_name.find("exec") != std::string::npos) {
                    score += 10;
                }

                if (score > max_score) {
                    max_score = score;
                    selected = tool_name;
                }
            }

            if (selected.empty() && !candidates.empty()) {
                selected = candidates[0].get<std::string>();
            }

            return ToolResult::success_result({
                {"task", task},
                {"selected_tool", selected},
                {"confidence", max_score}
            });
        }
        else if (action == "classify") {
            json categories = json::array();

            if (task.find("文件") != std::string::npos) categories.push_back("filesystem");
            if (task.find("网络") != std::string::npos) categories.push_back("network");
            if (task.find("数据") != std::string::npos) categories.push_back("data");
            if (task.find("系统") != std::string::npos) categories.push_back("system");

            if (categories.empty()) categories.push_back("general");

            return ToolResult::success_result({
                {"task", task},
                {"categories", categories}
            });
        }

        return ToolResult::error_result("INVALID_ACTION", "无效操作");

    } catch (const std::exception& e) {
        return ToolResult::error_result("ROUTER_ERROR", e.what());
    }
}

} // namespace toolchains
