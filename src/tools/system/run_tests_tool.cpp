#include "tools/system/run_tests_tool.hpp"
#include "utils/shell_command.hpp"
#include "utils/shell_escape.hpp"

namespace toolchains {

std::string RunTestsTool::name() const {
    return "run_tests";
}

std::string RunTestsTool::description() const {
    return "Run tests (pytest/jest/ctest)";
}

std::string RunTestsTool::category() const {
    return "system";
}

ToolSchema RunTestsTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"path", {{"type", "string"}, {"default", "."}}},
            {"framework", {{"type", "string"}, {"enum", json::array({"pytest", "jest", "ctest", "auto"})}, {"default", "auto"}}},
            {"pattern", {{"type", "string"}}},
            {"config", {{"type", "string"}, {"default", ""}}}
        }},
        {"required", json::array()}
    };
    return schema;
}

ToolResult RunTestsTool::execute(const json& params) {
    std::string path = params.value("path", ".");
    std::string framework = params.value("framework", "auto");
    std::string pattern = params.value("pattern", "");
    std::string config = params.value("config", "");

    try {
        std::string cmd;

#ifdef _WIN32
        std::string prefix = "cd /d " + shell_escape(path) + " && ";
#else
        std::string prefix = "cd " + shell_escape(path) + " && ";
#endif

        if (framework == "pytest" || framework == "auto") {
            cmd = prefix + "pytest";
            if (!pattern.empty()) {
                cmd += " " + shell_escape(pattern);
            }
        } else if (framework == "jest") {
            cmd = prefix + "jest";
            if (!pattern.empty()) {
                cmd += " " + shell_escape(pattern);
            }
        } else if (framework == "ctest") {
            cmd = prefix + "ctest --output-on-failure";
            if (!config.empty()) {
                cmd += " -C " + shell_escape(config);
            }
            if (!pattern.empty()) {
                cmd += " -R " + shell_escape(pattern);
            }
        }

        shell_command::Result result = shell_command::run(cmd, true);
        if (!result.started) {
            return ToolResult::error_result("EXEC_FAILED", "failed to start test command");
        }
        if (result.exit_code != 0) {
            return ToolResult::error_result("TEST_FAILED", result.output.empty() ? "tests failed" : result.output);
        }

        return ToolResult::success_result({
            {"output", result.output},
            {"passed", true}
        });

    } catch (const std::exception& e) {
        return ToolResult::error_result("TEST_FAILED", e.what());
    }
}

} // namespace toolchains
