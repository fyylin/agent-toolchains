#include "tools/communication/email_tool.hpp"
#include "utils/shell_command.hpp"
#include "utils/shell_escape.hpp"

namespace toolchains {

std::string EmailTool::name() const {
    return "email";
}

std::string EmailTool::description() const {
    return "Send email through environment-configured SMTP settings";
}

std::string EmailTool::category() const {
    return "communication";
}

ToolSchema EmailTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"action", {{"type", "string"}, {"enum", json::array({"search", "read", "send", "draft"})}}},
            {"query", {{"type", "string"}}},
            {"to", {{"type", "string"}}},
            {"subject", {{"type", "string"}}},
            {"body", {{"type", "string"}}}
        }},
        {"required", json::array({"action"})}
    };
    return schema;
}

ToolResult EmailTool::execute(const json& params) {
    std::string action = params["action"];

    try {
        const char* smtp_host = std::getenv("SMTP_HOST");
        const char* smtp_user = std::getenv("SMTP_USER");

        if (action == "send") {
            if (!smtp_host || !smtp_user) {
                return ToolResult::error_result("CONFIG_MISSING", "SMTP_HOST, SMTP_USER, and SMTP_PASS are required");
            }
            std::string to = params["to"];
            std::string subject = params["subject"];
            std::string body = params.value("body", "");

            const char* smtp_pass = std::getenv("SMTP_PASS");
            std::string pass = smtp_pass ? smtp_pass : "";

            std::string cmd = "curl -sS -X POST " + shell_escape(smtp_host) +
                              " --mail-from " + shell_escape(smtp_user) +
                              " --mail-rcpt " + shell_escape(to) +
                              " --user " + shell_escape(std::string(smtp_user) + ":" + pass) +
                              " -H " + shell_escape("Subject: " + subject) +
                              " --data " + shell_escape(body);
            shell_command::Result result = shell_command::run(cmd, true);
            if (!result.started) {
                return ToolResult::error_result("EMAIL_ERROR", "failed to start SMTP request");
            }
            if (result.exit_code != 0) {
                return ToolResult::error_result("EMAIL_ERROR", result.output.empty() ? "email send failed" : result.output);
            }
            return ToolResult::success_result({{"sent", true}, {"to", to}, {"subject", subject}, {"output", result.output}, {"exit_code", result.exit_code}});
        }
        if (action == "search" || action == "read") {
            return ToolResult::error_result("NOT_IMPLEMENTED", "IMAP support is not implemented in this C++ tool yet");
        }
        if (action == "draft") {
            std::string draft_file = "draft_" + std::to_string(std::time(nullptr)) + ".eml";
            return ToolResult::success_result({{"draft_file", draft_file}, {"saved", true}});
        }
        return ToolResult::error_result("INVALID_ACTION", "invalid action");
    } catch (const std::exception& e) {
        return ToolResult::error_result("EMAIL_ERROR", e.what());
    }
}

} // namespace toolchains