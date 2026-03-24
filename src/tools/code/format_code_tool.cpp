#include "tools/code/format_code_tool.hpp"
#include "utils/shell_command.hpp"
#include "utils/shell_escape.hpp"

namespace toolchains {

std::string FormatCodeTool::name() const {
    return "format_code";
}

std::string FormatCodeTool::description() const {
    return "Format code with clang-format, black, or prettier";
}

std::string FormatCodeTool::category() const {
    return "code";
}

ToolSchema FormatCodeTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"path", {{"type", "string"}}},
            {"language", {{"type", "string"}, {"enum", json::array({"cpp", "python", "javascript", "auto"})}, {"default", "auto"}}},
            {"style", {{"type", "string"}, {"default", "google"}}}
        }},
        {"required", json::array({"path"})}
    };
    return schema;
}

ToolResult FormatCodeTool::execute(const json& params) {
    std::string path = params["path"];
    std::string language = params.value("language", "auto");
    std::string style = params.value("style", "google");

    try {
        auto ends_with = [](const std::string& s, const std::string& suffix) {
            return s.size() >= suffix.size() && s.compare(s.size() - suffix.size(), suffix.size(), suffix) == 0;
        };

        std::string cmd;
        if (language == "cpp" || (language == "auto" && (ends_with(path, ".cpp") || ends_with(path, ".hpp") || ends_with(path, ".cc") || ends_with(path, ".h")))) {
            cmd = "clang-format -i -style=" + shell_escape(style) + " " + shell_escape(path);
        } else if (language == "python" || (language == "auto" && ends_with(path, ".py"))) {
            cmd = "black " + shell_escape(path);
        } else if (language == "javascript" || (language == "auto" && (ends_with(path, ".js") || ends_with(path, ".ts") || ends_with(path, ".tsx") || ends_with(path, ".jsx")))) {
            cmd = "prettier --write " + shell_escape(path);
        } else {
            return ToolResult::error_result("UNSUPPORTED_LANGUAGE", "unsupported language");
        }

        shell_command::Result result = shell_command::run(cmd, true);
        if (!result.started) {
            return ToolResult::error_result("EXEC_FAILED", "failed to start formatter");
        }
        if (result.exit_code != 0) {
            return ToolResult::error_result("FORMAT_FAILED", result.output.empty() ? "formatting failed" : result.output);
        }

        return ToolResult::success_result({
            {"path", path},
            {"formatted", true},
            {"output", result.output}
        });

    } catch (const std::exception& e) {
        return ToolResult::error_result("FORMAT_FAILED", e.what());
    }
}

} // namespace toolchains