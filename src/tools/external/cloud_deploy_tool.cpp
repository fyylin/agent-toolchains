#include "tools/external/cloud_deploy_tool.hpp"
#include "utils/shell_command.hpp"
#include "utils/shell_escape.hpp"

namespace toolchains {

std::string CloudDeployTool::name() const {
    return "cloud_deploy";
}

std::string CloudDeployTool::description() const {
    return "Deploy through aws, az, or gcloud CLIs";
}

std::string CloudDeployTool::category() const {
    return "external";
}

ToolSchema CloudDeployTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"action", {{"type", "string"}, {"enum", json::array({"deploy", "status", "logs", "rollback"})}}},
            {"service", {{"type", "string"}}},
            {"environment", {{"type", "string"}}}
        }},
        {"required", json::array({"action"})}
    };
    return schema;
}

ToolResult CloudDeployTool::execute(const json& params) {
    std::string action = params["action"];

    try {
        std::string provider = params.value("provider", "aws");
        std::string service = params.value("service", "");

        if (action == "deploy") {
            if (service.empty()) {
                return ToolResult::error_result("MISSING_PARAM", "service is required");
            }

            std::string cmd;
            if (provider == "aws") {
                cmd = "aws deploy create-deployment --application-name " + shell_escape(service);
            } else if (provider == "gcp") {
                cmd = "gcloud app deploy --project=" + shell_escape(service);
            } else if (provider == "azure") {
                cmd = "az webapp deployment source config-zip --name " + shell_escape(service);
            } else {
                return ToolResult::error_result("INVALID_PROVIDER", "supported providers: aws, gcp, azure");
            }

            shell_command::Result result = shell_command::run(cmd, true);
            if (!result.started) {
                return ToolResult::error_result("EXEC_FAILED", "failed to start cloud deployment command");
            }
            if (result.exit_code != 0) {
                return ToolResult::error_result("CLOUD_DEPLOY_ERROR", result.output.empty() ? "cloud deployment failed" : result.output);
            }

            return ToolResult::success_result({{"deployed", true}, {"output", result.output}, {"provider", provider}, {"exit_code", result.exit_code}});
        }
        if (action == "status" || action == "logs") {
            return ToolResult::error_result("NOT_IMPLEMENTED", "use the provider CLI directly for status/logs in the current implementation");
        }

        return ToolResult::error_result("INVALID_ACTION", "supported action: deploy");
    } catch (const std::exception& e) {
        return ToolResult::error_result("CLOUD_DEPLOY_ERROR", e.what());
    }
}

} // namespace toolchains