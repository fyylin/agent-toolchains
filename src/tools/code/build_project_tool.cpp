#include "tools/code/build_project_tool.hpp"
#include "utils/shell_command.hpp"
#include "utils/shell_escape.hpp"

namespace toolchains {

std::string BuildProjectTool::name() const {
    return "build_project";
}

std::string BuildProjectTool::description() const {
    return "Build a project (cmake/make/npm/cargo)";
}

std::string BuildProjectTool::category() const {
    return "code";
}

ToolSchema BuildProjectTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"path", {{"type", "string"}, {"default", "."}}},
            {"build_system", {{"type", "string"}, {"enum", json::array({"cmake", "make", "npm", "cargo", "auto"})}, {"default", "auto"}}},
            {"target", {{"type", "string"}, {"default", ""}}},
            {"config", {{"type", "string"}, {"default", ""}}}
        }},
        {"required", json::array()}
    };
    return schema;
}

ToolResult BuildProjectTool::execute(const json& params) {
    std::string path = params.value("path", ".");
    std::string build_system = params.value("build_system", "auto");
    std::string target = params.value("target", "");
    std::string config = params.value("config", "");

    try {
#ifdef _WIN32
        std::string cmd = "cd /d " + shell_escape(path) + " && ";
#else
        std::string cmd = "cd " + shell_escape(path) + " && ";
#endif

        if (build_system == "cmake" || build_system == "auto") {
            cmd += "cmake --build build";
            if (!config.empty()) {
                cmd += " --config " + shell_escape(config);
            }
            if (!target.empty()) {
                cmd += " --target " + shell_escape(target);
            }
        } else if (build_system == "make") {
            cmd += "make";
            if (!target.empty()) {
                cmd += " " + shell_escape(target);
            }
        } else if (build_system == "npm") {
            cmd += "npm run build";
        } else if (build_system == "cargo") {
            cmd += "cargo build";
        }

        shell_command::Result result = shell_command::run(cmd, true);
        if (!result.started) {
            return ToolResult::error_result("EXEC_FAILED", "failed to start build command");
        }
        if (result.exit_code != 0) {
            return ToolResult::error_result("BUILD_FAILED", result.output.empty() ? "build failed" : result.output);
        }

        return ToolResult::success_result({
            {"output", result.output},
            {"success", true}
        });

    } catch (const std::exception& e) {
        return ToolResult::error_result("BUILD_FAILED", e.what());
    }
}

} // namespace toolchains