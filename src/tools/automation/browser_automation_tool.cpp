#include "tools/automation/browser_automation_tool.hpp"
#include "utils/shell_command.hpp"
#include "utils/shell_escape.hpp"

#include <filesystem>
#include <sstream>

namespace toolchains {

std::string BrowserAutomationTool::name() const {
    return "browser_automation";
}

std::string BrowserAutomationTool::description() const {
    return "浏览器自动化（基于 Playwright）";
}

std::string BrowserAutomationTool::category() const {
    return "automation";
}

ToolSchema BrowserAutomationTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"action", {{"type", "string"}, {"enum", json::array({"navigate", "click", "type", "screenshot", "get_text"})}}},
            {"url", {{"type", "string"}}},
            {"selector", {{"type", "string"}}},
            {"text", {{"type", "string"}}},
            {"output", {{"type", "string"}}}
        }},
        {"required", json::array({"action"})}
    };
    return schema;
}

std::string BrowserAutomationTool::run_playwright_command(const std::string& cmd) {
    shell_command::Result result = shell_command::run(cmd, true);
    if (!result.started) {
        return "";
    }
    return result.output;
}

ToolResult BrowserAutomationTool::execute(const json& params) {
    std::string action = params["action"];

    try {
        if (action == "navigate") {
            std::string url = params["url"];
            if (url.empty()) {
                return ToolResult::error_result("INVALID_PARAMS", "navigate requires url");
            }
            return ToolResult::error_result(
                "NOT_IMPLEMENTED",
                "navigate requires a persistent browser session; current implementation does not keep Playwright state");
        }
        else if (action == "screenshot") {
            std::string url = params["url"];
            std::string output_file = params.value("output", "screenshot.png");
            if (url.empty()) {
                return ToolResult::error_result("INVALID_PARAMS", "screenshot requires url");
            }

            if (!shell_command::command_exists("playwright")) {
                return ToolResult::error_result(
                    "DEPENDENCY_MISSING",
                    "Playwright CLI not found. Install it with: npm install -g playwright");
            }

            std::string cmd = "playwright screenshot " + shell_escape(url) + " " + shell_escape(output_file);
            shell_command::Result result = shell_command::run(cmd, true);
            if (!result.started) {
                return ToolResult::error_result("BROWSER_AUTOMATION_ERROR", "failed to start Playwright CLI");
            }
            if (result.exit_code != 0) {
                return ToolResult::error_result(
                    "BROWSER_AUTOMATION_ERROR",
                    result.output.empty() ? "Playwright screenshot failed" : result.output);
            }
            if (!std::filesystem::exists(std::filesystem::u8path(output_file))) {
                return ToolResult::error_result(
                    "BROWSER_AUTOMATION_ERROR",
                    "Playwright reported success but did not create the screenshot output");
            }

            return ToolResult::success_result({
                {"action", "screenshot"},
                {"url", url},
                {"output", output_file},
                {"status", "success"}
            });
        }
        else if (action == "click" || action == "type" || action == "get_text") {
            return ToolResult::error_result(
                "NOT_IMPLEMENTED",
                action + " requires a persistent browser session; current implementation does not keep Playwright state");
        }

        return ToolResult::error_result("INVALID_ACTION", "无效操作");

    } catch (const std::exception& e) {
        return ToolResult::error_result("BROWSER_AUTOMATION_ERROR", e.what());
    }
}

} // namespace toolchains
