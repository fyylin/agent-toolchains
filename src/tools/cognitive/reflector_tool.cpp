#include "tools/cognitive/reflector_tool.hpp"

namespace toolchains {

std::string ReflectorTool::name() const {
    return "reflector";
}

std::string ReflectorTool::description() const {
    return "反思器（分析失败、建议策略）";
}

std::string ReflectorTool::category() const {
    return "cognitive";
}

ToolSchema ReflectorTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"action", {{"type", "string"}, {"enum", json::array({"analyze_failure", "suggest_retry", "extract_lessons"})}}},
            {"task", {{"type", "string"}}},
            {"error", {{"type", "string"}}},
            {"history", {{"type", "array"}}}
        }},
        {"required", json::array({"action"})}
    };
    return schema;
}

ToolResult ReflectorTool::execute(const json& params) {
    std::string action = params["action"];

    try {
        if (action == "analyze_failure") {
            std::string task = params.value("task", "");
            std::string error = params.value("error", "");

            json causes = json::array();
            json suggestions = json::array();

            if (error.find("not found") != std::string::npos) {
                causes.push_back("文件或资源不存在");
                suggestions.push_back("检查路径是否正确");
            }
            if (error.find("permission") != std::string::npos) {
                causes.push_back("权限不足");
                suggestions.push_back("检查文件权限或使用管理员权限");
            }
            if (error.find("timeout") != std::string::npos) {
                causes.push_back("操作超时");
                suggestions.push_back("增加超时时间或优化操作");
            }

            if (causes.empty()) {
                causes.push_back("未知错误");
                suggestions.push_back("查看详细日志");
            }

            return ToolResult::success_result({
                {"task", task},
                {"error", error},
                {"possible_causes", causes},
                {"suggestions", suggestions}
            });
        }
        else if (action == "suggest_retry") {
            json history = params.value("history", json::array());
            int attempts = history.size();

            json strategy;
            if (attempts == 0) {
                strategy = {{"action", "直接重试"}, {"wait", 0}};
            } else if (attempts < 3) {
                strategy = {{"action", "延迟重试"}, {"wait", attempts * 2}};
            } else {
                strategy = {{"action", "放弃重试"}, {"reason", "尝试次数过多"}};
            }

            return ToolResult::success_result({
                {"attempts", attempts},
                {"strategy", strategy}
            });
        }
        else if (action == "extract_lessons") {
            json history = params.value("history", json::array());
            json lessons = json::array();

            if (history.size() > 3) {
                lessons.push_back("任务复杂度较高，需要分解");
            }
            if (history.size() > 0) {
                lessons.push_back("记录成功模式以供后续参考");
            }

            return ToolResult::success_result({
                {"lessons", lessons},
                {"count", lessons.size()}
            });
        }

        return ToolResult::error_result("INVALID_ACTION", "无效操作");

    } catch (const std::exception& e) {
        return ToolResult::error_result("REFLECTOR_ERROR", e.what());
    }
}

} // namespace toolchains
