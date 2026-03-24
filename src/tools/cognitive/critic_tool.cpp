#include "tools/cognitive/critic_tool.hpp"

namespace toolchains {

std::string CriticTool::name() const {
    return "critic";
}

std::string CriticTool::description() const {
    return "结果评估器（检查完成度、验证约束）";
}

std::string CriticTool::category() const {
    return "cognitive";
}

ToolSchema CriticTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"action", {{"type", "string"}, {"enum", json::array({"evaluate", "check_constraints", "score"})}}},
            {"task", {{"type", "string"}}},
            {"result", {{"type", "string"}}},
            {"constraints", {{"type", "array"}}}
        }},
        {"required", json::array({"action", "task", "result"})}
    };
    return schema;
}

ToolResult CriticTool::execute(const json& params) {
    std::string action = params["action"];
    std::string task = params["task"];
    std::string result = params["result"];

    try {
        if (action == "evaluate") {
            json issues = json::array();
            bool complete = true;

            if (result.empty()) {
                issues.push_back("结果为空");
                complete = false;
            }
            if (result.find("error") != std::string::npos || result.find("failed") != std::string::npos) {
                issues.push_back("结果包含错误");
                complete = false;
            }

            return ToolResult::success_result({
                {"task", task},
                {"complete", complete},
                {"issues", issues},
                {"summary", complete ? "任务完成" : "任务未完成"}
            });
        }
        else if (action == "check_constraints") {
            json constraints = params.value("constraints", json::array());
            json violations = json::array();

            for (const auto& constraint : constraints) {
                std::string c = constraint.get<std::string>();
                if (result.find(c) == std::string::npos) {
                    violations.push_back("缺少约束: " + c);
                }
            }

            return ToolResult::success_result({
                {"task", task},
                {"satisfied", violations.empty()},
                {"violations", violations}
            });
        }
        else if (action == "score") {
            int score = 50;
            if (!result.empty()) score += 20;
            if (result.length() > 100) score += 15;
            if (result.find("success") != std::string::npos) score += 15;

            return ToolResult::success_result({
                {"task", task},
                {"score", score},
                {"max_score", 100}
            });
        }

        return ToolResult::error_result("INVALID_ACTION", "无效操作");

    } catch (const std::exception& e) {
        return ToolResult::error_result("CRITIC_ERROR", e.what());
    }
}

} // namespace toolchains
