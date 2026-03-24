#include "tools/git/git_tool.hpp"
#include "utils/shell_command.hpp"
#include "utils/shell_escape.hpp"

namespace toolchains {

static ToolResult exec_git_command(const std::string& cmd) {
    shell_command::Result result = shell_command::run(cmd, true);
    if (!result.started) {
        return ToolResult::error_result("GIT_FAILED", "failed to start git command");
    }
    if (result.exit_code != 0) {
        return ToolResult::error_result("GIT_FAILED", result.output.empty() ? "git command failed" : result.output);
    }
    return ToolResult::success_result({{"output", result.output}});
}

std::string GitStatusTool::name() const { return "git_status"; }
std::string GitStatusTool::description() const { return "Get git status"; }
std::string GitStatusTool::category() const { return "git"; }

ToolSchema GitStatusTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"path", {{"type", "string"}, {"default", "."}}}
        }}
    };
    return schema;
}

ToolResult GitStatusTool::execute(const json& params) {
    std::string path = params.value("path", ".");
    return exec_git_command(shell_command::command_in_dir(path, "git status --porcelain"));
}

std::string GitDiffTool::name() const { return "git_diff"; }
std::string GitDiffTool::description() const { return "Show git diff"; }
std::string GitDiffTool::category() const { return "git"; }

ToolSchema GitDiffTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"path", {{"type", "string"}, {"default", "."}}},
            {"staged", {{"type", "boolean"}, {"default", false}}}
        }}
    };
    return schema;
}

ToolResult GitDiffTool::execute(const json& params) {
    std::string path = params.value("path", ".");
    bool staged = params.value("staged", false);
    std::string command = std::string("git diff") + (staged ? " --cached" : "");
    shell_command::Result diff_result = shell_command::run(shell_command::command_in_dir(path, command), true);
    if (!diff_result.started) {
        return ToolResult::error_result("GIT_FAILED", "failed to start git command");
    }
    if (diff_result.exit_code != 0) {
        return ToolResult::error_result("GIT_FAILED", diff_result.output.empty() ? "git diff failed" : diff_result.output);
    }

    json response = {
        {"output", diff_result.output}
    };

    if (!staged) {
        shell_command::Result untracked_result = shell_command::run(
            shell_command::command_in_dir(path, "git ls-files --others --exclude-standard"), true);
        if (!untracked_result.started) {
            return ToolResult::error_result("GIT_FAILED", "failed to inspect untracked files");
        }
        if (untracked_result.exit_code != 0) {
            return ToolResult::error_result("GIT_FAILED", untracked_result.output.empty() ? "failed to inspect untracked files" : untracked_result.output);
        }

        json untracked = json::array();
        std::istringstream stream(untracked_result.output);
        for (std::string line; std::getline(stream, line); ) {
            if (!line.empty()) {
                untracked.push_back(line);
            }
        }
        response["untracked"] = untracked;
    }

    return ToolResult::success_result(response);
}

std::string GitCommitTool::name() const { return "git_commit"; }
std::string GitCommitTool::description() const { return "Create a git commit"; }
std::string GitCommitTool::category() const { return "git"; }

ToolSchema GitCommitTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"path", {{"type", "string"}, {"default", "."}}},
            {"message", {{"type", "string"}}},
            {"add_all", {{"type", "boolean"}, {"default", false}}}
        }},
        {"required", json::array({"message"})}
    };
    return schema;
}

ToolResult GitCommitTool::execute(const json& params) {
    std::string path = params.value("path", ".");
    std::string message = params["message"];
    bool add_all = params.value("add_all", false);

    std::string command;
    if (add_all) {
        command += "git add -A && ";
    }
    command += "git commit -m " + shell_escape(message);
    return exec_git_command(shell_command::command_in_dir(path, command));
}

std::string GitLogTool::name() const { return "git_log"; }
std::string GitLogTool::description() const { return "Show recent git history"; }
std::string GitLogTool::category() const { return "git"; }

ToolSchema GitLogTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"path", {{"type", "string"}, {"default", "."}}},
            {"limit", {{"type", "integer"}, {"default", 10}}}
        }}
    };
    return schema;
}

ToolResult GitLogTool::execute(const json& params) {
    std::string path = params.value("path", ".");
    int limit = params.value("limit", 10);
    return exec_git_command(shell_command::command_in_dir(path, "git log --oneline -n " + std::to_string(limit)));
}

} // namespace toolchains
