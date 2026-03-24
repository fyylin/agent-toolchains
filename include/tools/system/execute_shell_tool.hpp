#pragma once

#include "core/tool_interface.hpp"
#include "utils/shell_command.hpp"

namespace toolchains {

class ExecuteShellTool : public ITool {
public:
    std::string name() const override { return "execute_shell"; }
    std::string description() const override { return "Execute a shell command (stderr is merged into stdout)"; }
    std::string category() const override { return "system"; }
    bool is_idempotent() const override { return false; }

    ToolSchema schema() const override {
        ToolSchema schema;
        schema.parameters = {
            {"type", "object"},
            {"properties", {
                {"command", {{"type", "string"}, {"description", "Command to execute"}}},
                {"program", {{"type", "string"}, {"description", "Program to execute without manual shell quoting"}}},
                {"args", {{"type", "array"}, {"items", {{"type", "string"}}}, {"description", "Arguments used with program"}}},
                {"working_dir", {{"type", "string"}, {"description", "Optional working directory"}}},
                {"capture_output", {{"type", "boolean"}, {"description", "Capture stdout/stderr output"}, {"default", true}}}
            }},
            {"required", json::array()}
        };
        schema.returns = {
            {"type", "object"},
            {"properties", {
                {"stdout", {{"type", "string"}}},
                {"stderr", {{"type", "string"}}},
                {"exit_code", {{"type", "integer"}}}
            }}
        };
        return schema;
    }

    ToolResult execute(const json& params) override {
        std::string command;
        if (params.contains("command")) {
            command = params["command"].get<std::string>();
        } else if (params.contains("program")) {
            command = shell_escape(params["program"].get<std::string>());
            if (params.contains("args")) {
                for (const auto& arg : params["args"]) {
                    command += " " + shell_escape(arg.get<std::string>());
                }
            }
        } else {
            return ToolResult::error_result("INVALID_PARAMS", "missing command or program parameter");
        }

        std::string working_dir = params.value("working_dir", "");
        bool capture_output = params.value("capture_output", true);
        if (!working_dir.empty()) {
            command = shell_command::command_in_dir(working_dir, command);
        }
        shell_command::Result result = shell_command::run(command, capture_output);

        if (!result.started) {
            return ToolResult::error_result("EXECUTION_ERROR", "failed to start command");
        }
        if (result.exit_code != 0) {
            std::string message = "command failed with exit code: " + std::to_string(result.exit_code);
            if (capture_output && !result.output.empty()) {
                message += "\n" + result.output;
            }
            return ToolResult::error_result("EXECUTION_ERROR", message);
        }

        return ToolResult::success_result({
            {"stdout", result.output},
            {"stderr", ""},
            {"exit_code", result.exit_code}
        });
    }
};

} // namespace toolchains
