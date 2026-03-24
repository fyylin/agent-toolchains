#include "tools/network/api_query_tool.hpp"
#include "utils/shell_command.hpp"
#include "utils/shell_escape.hpp"

namespace toolchains {

std::string ApiQueryTool::name() const {
    return "api_query";
}

std::string ApiQueryTool::description() const {
    return "Query a REST API";
}

std::string ApiQueryTool::category() const {
    return "network";
}

ToolSchema ApiQueryTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"url", {{"type", "string"}}},
            {"method", {{"type", "string"}, {"enum", json::array({"GET", "POST", "PUT", "DELETE"})}, {"default", "GET"}}},
            {"headers", {{"type", "object"}}},
            {"body", {{"type", "string"}}}
        }},
        {"required", json::array({"url"})}
    };
    return schema;
}

ToolResult ApiQueryTool::execute(const json& params) {
    std::string url = params["url"];
    std::string method = params.value("method", "GET");
    std::string body = params.value("body", "");

    try {
        std::string cmd = "curl -sS -L -X " + shell_escape(method) + " " + shell_escape(url);

        if (params.find("headers") != params.end()) {
            for (auto& [key, value] : params["headers"].items()) {
                cmd += " -H " + shell_escape(key + ": " + value.get<std::string>());
            }
        }

        if (!body.empty()) {
            cmd += " -d " + shell_escape(body);
        }

        shell_command::Result result = shell_command::run(cmd, true);
        if (!result.started) {
            return ToolResult::error_result("EXEC_FAILED", "failed to start curl");
        }
        if (result.exit_code != 0) {
            return ToolResult::error_result("API_QUERY_FAILED", result.output.empty() ? "curl failed" : result.output);
        }

        json response;
        try {
            response = json::parse(result.output);
        } catch (...) {
            response = result.output;
        }

        return ToolResult::success_result({
            {"url", url},
            {"method", method},
            {"response", response}
        });

    } catch (const std::exception& e) {
        return ToolResult::error_result("API_QUERY_FAILED", e.what());
    }
}

} // namespace toolchains