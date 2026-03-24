#include "tools/git/git_branch_tool.hpp"
#include "utils/shell_command.hpp"
#include "utils/shell_escape.hpp"

namespace toolchains {

std::string GitBranchTool::name() const {
    return "git_branch";
}

std::string GitBranchTool::description() const {
    return "Manage git branches";
}

std::string GitBranchTool::category() const {
    return "git";
}

ToolSchema GitBranchTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"action", {{"type", "string"}, {"enum", json::array({"list", "create", "checkout", "delete"})}}},
            {"name", {{"type", "string"}}},
            {"path", {{"type", "string"}, {"default", "."}}}
        }},
        {"required", json::array({"action"})}
    };
    return schema;
}

ToolResult GitBranchTool::execute(const json& params) {
    std::string action = params["action"];
    std::string name = params.value("name", "");
    std::string path = params.value("path", ".");

    try {
        std::string command = "git ";
        if (action == "list") {
            command += "branch -a";
        } else if (action == "create") {
            if (name.empty()) {
                return ToolResult::error_result("INVALID_PARAMS", "missing branch name");
            }
            shell_command::Result head_result = shell_command::run(
                shell_command::command_in_dir(path, "git rev-parse --verify HEAD"), true);
            const bool has_commits = head_result.started && head_result.exit_code == 0;
            if (has_commits) {
                command += "branch " + shell_escape(name);
            } else {
                command += "checkout --orphan " + shell_escape(name);
            }
        } else if (action == "checkout") {
            if (name.empty()) {
                return ToolResult::error_result("INVALID_PARAMS", "missing branch name");
            }
            command += "checkout " + shell_escape(name);
        } else if (action == "delete") {
            if (name.empty()) {
                return ToolResult::error_result("INVALID_PARAMS", "missing branch name");
            }
            command += "branch -d " + shell_escape(name);
        } else {
            return ToolResult::error_result("INVALID_PARAMS", "unsupported action");
        }

        shell_command::Result result = shell_command::run(shell_command::command_in_dir(path, command), true);
        if (!result.started) {
            return ToolResult::error_result("GIT_FAILED", "failed to start git command");
        }
        if (result.exit_code != 0) {
            return ToolResult::error_result("GIT_FAILED", result.output.empty() ? "git command failed" : result.output);
        }

        return ToolResult::success_result({
            {"action", action},
            {"output", result.output}
        });

    } catch (const std::exception& e) {
        return ToolResult::error_result("GIT_ERROR", e.what());
    }
}

} // namespace toolchains
