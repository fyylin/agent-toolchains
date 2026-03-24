#include "tools/cognitive/planner_tool.hpp"
#include <sstream>

namespace toolchains {

std::string PlannerTool::name() const {
    return "planner";
}

std::string PlannerTool::description() const {
    return "任务规划器（分解任务、生成步骤）";
}

std::string PlannerTool::category() const {
    return "cognitive";
}

ToolSchema PlannerTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"action", {{"type", "string"}, {"enum", json::array({"decompose", "suggest_tools", "validate"})}}},
            {"goal", {{"type", "string"}}},
            {"context", {{"type", "object"}}}
        }},
        {"required", json::array({"action", "goal"})}
    };
    return schema;
}

ToolResult PlannerTool::execute(const json& params) {
    std::string action = params["action"];
    std::string goal = params["goal"];

    try {
        if (action == "decompose") {
            json steps = json::array();

            // 简单规则分解
            if (goal.find("修复") != std::string::npos || goal.find("fix") != std::string::npos) {
                steps.push_back({{"step", 1}, {"action", "读取相关文件"}, {"tools", json::array({"read_file", "grep_content"})}});
                steps.push_back({{"step", 2}, {"action", "分析问题"}, {"tools", json::array()}});
                steps.push_back({{"step", 3}, {"action", "修改代码"}, {"tools", json::array({"edit_file", "apply_patch"})}});
                steps.push_back({{"step", 4}, {"action", "运行测试"}, {"tools", json::array({"run_tests"})}});
            }
            else if (goal.find("实现") != std::string::npos || goal.find("implement") != std::string::npos) {
                steps.push_back({{"step", 1}, {"action", "理解需求"}, {"tools", json::array()}});
                steps.push_back({{"step", 2}, {"action", "设计方案"}, {"tools", json::array()}});
                steps.push_back({{"step", 3}, {"action", "编写代码"}, {"tools", json::array({"write_file", "edit_file"})}});
                steps.push_back({{"step", 4}, {"action", "测试验证"}, {"tools", json::array({"run_tests", "execute_shell"})}});
            }
            else {
                steps.push_back({{"step", 1}, {"action", "分析任务"}, {"tools", json::array()}});
                steps.push_back({{"step", 2}, {"action", "执行操作"}, {"tools", json::array()}});
                steps.push_back({{"step", 3}, {"action", "验证结果"}, {"tools", json::array()}});
            }

            return ToolResult::success_result({{"goal", goal}, {"steps", steps}, {"count", steps.size()}});
        }
        else if (action == "suggest_tools") {
            json tools = json::array();

            if (goal.find("文件") != std::string::npos) {
                tools.push_back("read_file");
                tools.push_back("write_file");
                tools.push_back("list_dir");
            }
            if (goal.find("搜索") != std::string::npos || goal.find("查找") != std::string::npos) {
                tools.push_back("grep_content");
                tools.push_back("find_files");
            }
            if (goal.find("测试") != std::string::npos) {
                tools.push_back("run_tests");
            }
            if (goal.find("构建") != std::string::npos || goal.find("编译") != std::string::npos) {
                tools.push_back("build_project");
            }

            return ToolResult::success_result({{"goal", goal}, {"suggested_tools", tools}});
        }
        else if (action == "validate") {
            bool valid = !goal.empty();
            json issues = json::array();

            if (goal.empty()) {
                issues.push_back("目标为空");
            }
            if (goal.length() < 5) {
                issues.push_back("目标描述过短");
            }

            return ToolResult::success_result({{"goal", goal}, {"valid", valid}, {"issues", issues}});
        }

        return ToolResult::error_result("INVALID_ACTION", "无效操作");

    } catch (const std::exception& e) {
        return ToolResult::error_result("PLANNER_ERROR", e.what());
    }
}

} // namespace toolchains
