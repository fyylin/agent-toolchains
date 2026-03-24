#include "tools/external/cicd_tool.hpp"
#include "utils/shell_command.hpp"
#include "utils/shell_escape.hpp"

namespace toolchains {

std::string CiCdTool::name() const {
    return "cicd";
}

std::string CiCdTool::description() const {
    return "Trigger CI/CD workflows through the GitHub API";
}

std::string CiCdTool::category() const {
    return "external";
}

ToolSchema CiCdTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"action", {{"type", "string"}, {"enum", json::array({"trigger", "status", "logs", "cancel"})}}},
            {"pipeline", {{"type", "string"}}},
            {"branch", {{"type", "string"}}}
        }},
        {"required", json::array({"action"})}
    };
    return schema;
}

ToolResult CiCdTool::execute(const json& params) {
    std::string action = params["action"];

    try {
        const char* gh_token = std::getenv("GITHUB_TOKEN");
        const char* gh_repo = std::getenv("GITHUB_REPO");

        if (action == "trigger") {
            if (!gh_token || !gh_repo) {
                return ToolResult::error_result("CONFIG_MISSING", "GITHUB_TOKEN and GITHUB_REPO are required");
            }
            std::string workflow = params.value("pipeline", "ci.yml");
            std::string branch = params.value("branch", "main");
            std::string url = "https://api.github.com/repos/" + std::string(gh_repo) + "/actions/workflows/" + workflow + "/dispatches";
            json payload = {{"ref", branch}};

            std::string cmd = "curl -sS -X POST " + shell_escape(url) +
                              " -H " + shell_escape("Authorization: token " + std::string(gh_token)) +
                              " -H " + shell_escape("Accept: application/vnd.github.v3+json") +
                              " --data " + shell_escape(payload.dump());
            shell_command::Result result = shell_command::run(cmd, true);
            if (!result.started) {
                return ToolResult::error_result("CICD_ERROR", "failed to start GitHub API request");
            }
            if (result.exit_code != 0) {
                return ToolResult::error_result("CICD_ERROR", result.output.empty() ? "workflow trigger failed" : result.output);
            }
            return ToolResult::success_result({{"triggered", true}, {"workflow", workflow}, {"output", result.output}, {"exit_code", result.exit_code}});
        }
        return ToolResult::error_result("INVALID_ACTION", "only trigger is currently supported");
    } catch (const std::exception& e) {
        return ToolResult::error_result("CICD_ERROR", e.what());
    }
}

} // namespace toolchains