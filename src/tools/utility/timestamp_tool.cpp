#include "tools/utility/timestamp_tool.hpp"
#include <ctime>

namespace toolchains {

std::string TimestampTool::name() const {
    return "timestamp";
}

std::string TimestampTool::description() const {
    return "时间戳工具（获取当前时间、格式化）";
}

std::string TimestampTool::category() const {
    return "utility";
}

ToolSchema TimestampTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"action", {{"type", "string"}, {"enum", json::array({"now", "format"})}}},
            {"timestamp", {{"type", "integer"}}},
            {"format", {{"type", "string"}, {"default", "%Y-%m-%d %H:%M:%S"}}}
        }},
        {"required", json::array({"action"})}
    };
    return schema;
}

ToolResult TimestampTool::execute(const json& params) {
    std::string action = params["action"];

    try {
        if (action == "now") {
            std::time_t now = std::time(nullptr);
            char buf[64];
            std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", std::localtime(&now));
            return ToolResult::success_result({{"timestamp", now}, {"formatted", buf}});
        }
        else if (action == "format") {
            std::time_t ts = params.value("timestamp", std::time(nullptr));
            std::string fmt = params.value("format", "%Y-%m-%d %H:%M:%S");
            char buf[128];
            std::strftime(buf, sizeof(buf), fmt.c_str(), std::localtime(&ts));
            return ToolResult::success_result({{"timestamp", ts}, {"formatted", buf}});
        }
        return ToolResult::error_result("INVALID_ACTION", "无效操作");

    } catch (const std::exception& e) {
        return ToolResult::error_result("TIMESTAMP_ERROR", e.what());
    }
}

} // namespace toolchains
