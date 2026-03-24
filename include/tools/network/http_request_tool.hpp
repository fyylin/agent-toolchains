#pragma once

#include "core/tool_interface.hpp"
#include "utils/shell_command.hpp"
#include "utils/shell_escape.hpp"

namespace toolchains {

class HttpRequestTool : public ITool {
public:
    std::string name() const override { return "http_request"; }
    std::string description() const override { return "Send an HTTP request"; }
    std::string category() const override { return "network"; }

    ToolSchema schema() const override {
        ToolSchema schema;
        schema.parameters = {
            {"type", "object"},
            {"properties", {
                {"url", {{"type", "string"}, {"description", "Request URL"}}},
                {"method", {{"type", "string"}, {"description", "HTTP method"}, {"default", "GET"}}},
                {"headers", {{"type", "object"}, {"description", "Request headers"}, {"default", json::object()}}},
                {"body", {{"type", "string"}, {"description", "Request body"}, {"default", ""}}},
                {"timeout_ms", {{"type", "integer"}, {"description", "Timeout in milliseconds"}, {"default", 30000}}}
            }},
            {"required", json::array({"url"})}
        };
        schema.returns = {
            {"type", "object"},
            {"properties", {
                {"status_code", {{"type", "integer"}}},
                {"body", {{"type", "string"}}},
                {"headers", {{"type", "object"}}}
            }}
        };
        return schema;
    }

    ToolResult execute(const json& params) override {
        if (!params.contains("url")) {
            return ToolResult::error_result("INVALID_PARAMS", "missing url parameter");
        }

        std::string url = params["url"].get<std::string>();
        std::string method = params.value("method", "GET");
        std::string body = params.value("body", "");
        int timeout_ms = params.value("timeout_ms", 30000);

        std::string command = "curl -sS -L -X " + shell_escape(method);
        if (timeout_ms > 0) {
            double timeout_seconds = static_cast<double>(timeout_ms) / 1000.0;
            command += " --max-time " + std::to_string(timeout_seconds);
        }

        if (params.contains("headers")) {
            for (const auto& [key, value] : params["headers"].items()) {
                command += " -H " + shell_escape(key + ": " + value.get<std::string>());
            }
        }

        if (!body.empty()) {
            command += " --data " + shell_escape(body);
        }

        command += " -w \"\\n%{http_code}\" " + shell_escape(url);

        shell_command::Result result = shell_command::run(command, true);
        if (!result.started) {
            return ToolResult::error_result("EXECUTION_ERROR", "failed to start curl");
        }
        if (result.exit_code != 0) {
            return ToolResult::error_result("NETWORK_ERROR", result.output.empty() ? "curl failed" : result.output);
        }

        size_t last_newline = result.output.find_last_of('\n');
        if (last_newline == std::string::npos || last_newline + 1 >= result.output.size()) {
            return ToolResult::error_result("NETWORK_ERROR", "failed to parse HTTP status code");
        }

        std::string response_body = result.output.substr(0, last_newline);
        std::string status = result.output.substr(last_newline + 1);
        if (!status.empty() && status.back() == '\r') {
            status.pop_back();
        }

        try {
            return ToolResult::success_result({
                {"status_code", std::stoi(status)},
                {"body", response_body},
                {"headers", json::object()}
            });
        } catch (const std::exception& e) {
            return ToolResult::error_result("NETWORK_ERROR", std::string("failed to parse HTTP status code: ") + e.what());
        }
    }
};

} // namespace toolchains