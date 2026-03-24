#include "tools/network/web_tool.hpp"
#include "utils/shell_command.hpp"
#include "utils/shell_escape.hpp"

namespace toolchains {

static ToolResult fetch_via_curl(const std::string& url) {
    shell_command::Result result = shell_command::run("curl -sS -L " + shell_escape(url), true);
    if (!result.started) {
        return ToolResult::error_result("FETCH_FAILED", "failed to start curl");
    }
    if (result.exit_code != 0) {
        return ToolResult::error_result("FETCH_FAILED", result.output.empty() ? "curl failed" : result.output);
    }
    if (result.output.empty()) {
        return ToolResult::error_result("FETCH_FAILED", "empty response body");
    }
    return ToolResult::success_result({{"content", result.output}});
}

std::string WebSearchTool::name() const { return "web_search"; }
std::string WebSearchTool::description() const { return "Search the web"; }
std::string WebSearchTool::category() const { return "network"; }

ToolSchema WebSearchTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"query", {{"type", "string"}}},
            {"limit", {{"type", "integer"}, {"default", 5}}}
        }},
        {"required", json::array({"query"})}
    };
    return schema;
}

ToolResult WebSearchTool::execute(const json& params) {
    std::string query = params["query"];
    int limit = params.value("limit", 5);

    return ToolResult::success_result({
        {"query", query},
        {"limit", limit},
        {"message", "web_search requires a configured search backend"}
    });
}

std::string WebFetchTool::name() const { return "web_fetch"; }
std::string WebFetchTool::description() const { return "Fetch a web page"; }
std::string WebFetchTool::category() const { return "network"; }

ToolSchema WebFetchTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"url", {{"type", "string"}}}
        }},
        {"required", json::array({"url"})}
    };
    return schema;
}

ToolResult WebFetchTool::execute(const json& params) {
    std::string url = params["url"];
    ToolResult fetched = fetch_via_curl(url);
    if (!fetched.success) {
        return fetched;
    }

    std::string content = fetched.data["content"];
    return ToolResult::success_result({
        {"url", url},
        {"content", content},
        {"size", static_cast<int>(content.size())}
    });
}

} // namespace toolchains