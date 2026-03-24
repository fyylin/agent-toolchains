#include "tools/system/docker_exec_tool.hpp"
#include "utils/shell_command.hpp"
#include "utils/shell_escape.hpp"

namespace toolchains {

std::string DockerExecTool::name() const {
    return "docker_exec";
}

std::string DockerExecTool::description() const {
    return "Execute a command inside a Docker container";
}

std::string DockerExecTool::category() const {
    return "system";
}

ToolSchema DockerExecTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"container", {{"type", "string"}}},
            {"command", {{"type", "string"}}},
            {"workdir", {{"type", "string"}}}
        }},
        {"required", json::array({"container", "command"})}
    };
    return schema;
}

ToolResult DockerExecTool::execute(const json& params) {
    std::string container = params["container"];
    std::string command = params["command"];
    std::string workdir = params.value("workdir", "");

    try {
        std::string cmd = "docker exec ";
        if (!workdir.empty()) {
            cmd += "-w " + shell_escape(workdir) + " ";
        }
        cmd += shell_escape(container) + " " + shell_escape(command);

        shell_command::Result result = shell_command::run(cmd, true);
        if (!result.started) {
            return ToolResult::error_result("EXEC_FAILED", "failed to start docker command");
        }
        if (result.exit_code != 0) {
            return ToolResult::error_result("DOCKER_FAILED", result.output.empty() ? "docker command failed" : result.output);
        }

        return ToolResult::success_result({
            {"output", result.output},
            {"exit_code", result.exit_code}
        });

    } catch (const std::exception& e) {
        return ToolResult::error_result("DOCKER_FAILED", e.what());
    }
}

} // namespace toolchains