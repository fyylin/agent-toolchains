#include "tools/communication/chat_tool.hpp"
#include "utils/shell_command.hpp"
#include "utils/shell_escape.hpp"

namespace toolchains {

std::string ChatTool::name() const {
    return "chat";
}

std::string ChatTool::description() const {
    return "Send chat messages through a webhook";
}

std::string ChatTool::category() const {
    return "communication";
}

ToolSchema ChatTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"action", {{"type", "string"}, {"enum", json::array({"send", "read", "search"})}}},
            {"channel", {{"type", "string"}}},
            {"message", {{"type", "string"}}},
            {"query", {{"type", "string"}}}
        }},
        {"required", json::array({"action"})}
    };
    return schema;
}

ToolResult ChatTool::execute(const json& params) {
    std::string action = params["action"];

    try {
        if (action == "send") {
            const char* webhook = std::getenv("CHAT_WEBHOOK_URL");
            if (!webhook) {
                return ToolResult::error_result("CONFIG_MISSING", "CHAT_WEBHOOK_URL is required");
            }
            std::string message = params["message"];
            std::string channel = params.value("channel", "general");

            json payload = {
                {"text", message},
                {"channel", channel}
            };
            std::string cmd = "curl -sS -X POST " + shell_escape(webhook) +
                              " -H " + shell_escape("Content-Type: application/json") +
                              " --data " + shell_escape(payload.dump());
            shell_command::Result result = shell_command::run(cmd, true);
            if (!result.started) {
                return ToolResult::error_result("CHAT_ERROR", "failed to start webhook request");
            }
            if (result.exit_code != 0) {
                return ToolResult::error_result("CHAT_ERROR", result.output.empty() ? "webhook request failed" : result.output);
            }
            return ToolResult::success_result({{"sent", true}, {"channel", channel}, {"output", result.output}, {"exit_code", result.exit_code}});
        }
        return ToolResult::error_result("INVALID_ACTION", "only send is currently supported");
    } catch (const std::exception& e) {
        return ToolResult::error_result("CHAT_ERROR", e.what());
    }
}

} // namespace toolchains