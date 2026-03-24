#include "tools/security/audit_log_tool.hpp"
#include <ctime>
#include <sstream>

namespace toolchains {

std::string AuditLogTool::log_file_ = "audit.log";

std::string AuditLogTool::name() const {
    return "audit_log";
}

std::string AuditLogTool::description() const {
    return "审计日志（工具调用记录）";
}

std::string AuditLogTool::category() const {
    return "security";
}

ToolSchema AuditLogTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"action", {{"type", "string"}, {"enum", json::array({"log", "query", "clear"})}}},
            {"tool_name", {{"type", "string"}}},
            {"params", {{"type", "object"}}},
            {"result", {{"type", "string"}}},
            {"limit", {{"type", "integer"}, {"default", 100}}}
        }},
        {"required", json::array({"action"})}
    };
    return schema;
}

ToolResult AuditLogTool::execute(const json& params) {
    std::string action = params["action"];

    try {
        if (action == "log") {
            std::string tool_name = params["tool_name"];
            json tool_params = params.value("params", json::object());
            std::string result = params.value("result", "");

            std::time_t now = std::time(nullptr);
            char timestamp[64];
            std::strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", std::localtime(&now));

            std::ofstream log(log_file_, std::ios::app);
            if (!log) {
                return ToolResult::error_result("LOG_FAILED", "无法写入日志");
            }

            log << "[" << timestamp << "] tool=" << tool_name
                << " params=" << tool_params.dump()
                << " result=" << result << "\n";
            log.close();

            return ToolResult::success_result({{"logged", true}, {"timestamp", timestamp}});
        }
        else if (action == "query") {
            int limit = params.value("limit", 100);
            std::ifstream log(log_file_);

            if (!log) {
                return ToolResult::success_result({{"logs", json::array()}, {"count", 0}});
            }

            json logs = json::array();
            std::string line;
            std::vector<std::string> lines;

            while (std::getline(log, line)) {
                lines.push_back(line);
            }
            log.close();

            int start = std::max(0, (int)lines.size() - limit);
            for (int i = start; i < lines.size(); i++) {
                logs.push_back(lines[i]);
            }

            return ToolResult::success_result({{"logs", logs}, {"count", logs.size()}});
        }
        else if (action == "clear") {
            std::ofstream log(log_file_, std::ios::trunc);
            log.close();
            return ToolResult::success_result({{"cleared", true}});
        }

        return ToolResult::error_result("INVALID_ACTION", "无效操作");

    } catch (const std::exception& e) {
        return ToolResult::error_result("AUDIT_ERROR", e.what());
    }
}

} // namespace toolchains
