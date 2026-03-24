#include "tools/code/lint_code_tool.hpp"
#include "utils/shell_command.hpp"
#include "utils/shell_escape.hpp"

namespace toolchains {

std::string LintCodeTool::name() const {
    return "lint_code";
}

std::string LintCodeTool::description() const {
    return "Lint code with clang-tidy, pylint, or eslint";
}

std::string LintCodeTool::category() const {
    return "code";
}

ToolSchema LintCodeTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"path", {{"type", "string"}}},
            {"language", {{"type", "string"}, {"enum", json::array({"cpp", "python", "javascript", "auto"})}, {"default", "auto"}}},
            {"fix", {{"type", "boolean"}, {"default", false}}}
        }},
        {"required", json::array({"path"})}
    };
    return schema;
}

ToolResult LintCodeTool::execute(const json& params) {
    std::string path = params["path"];
    std::string language = params.value("language", "auto");
    bool fix = params.value("fix", false);

    try {
        auto ends_with = [](const std::string& s, const std::string& suffix) {
            return s.size() >= suffix.size() && s.compare(s.size() - suffix.size(), suffix.size(), suffix) == 0;
        };

        std::string cmd;
        if (language == "cpp" || (language == "auto" && (ends_with(path, ".cpp") || ends_with(path, ".hpp") || ends_with(path, ".cc") || ends_with(path, ".h")))) {
            cmd = "clang-tidy " + shell_escape(path);
            if (fix) {
                cmd += " --fix";
            }
        } else if (language == "python" || (language == "auto" && ends_with(path, ".py"))) {
            cmd = "pylint " + shell_escape(path);
        } else if (language == "javascript" || (language == "auto" && (ends_with(path, ".js") || ends_with(path, ".ts") || ends_with(path, ".tsx") || ends_with(path, ".jsx")))) {
            cmd = "eslint " + shell_escape(path);
            if (fix) {
                cmd += " --fix";
            }
        } else {
            return ToolResult::error_result("UNSUPPORTED_LANGUAGE", "unsupported language");
        }

        shell_command::Result result = shell_command::run(cmd, true);
        if (!result.started) {
            return ToolResult::error_result("EXEC_FAILED", "failed to start linter");
        }
        if (result.exit_code != 0) {
            return ToolResult::error_result("LINT_FAILED", result.output.empty() ? "lint failed" : result.output);
        }

        return ToolResult::success_result({
            {"output", result.output},
            {"issues_found", false}
        });

    } catch (const std::exception& e) {
        return ToolResult::error_result("LINT_FAILED", e.what());
    }
}

} // namespace toolchains