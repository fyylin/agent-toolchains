#include "tools/system/install_package_tool.hpp"
#include "utils/shell_command.hpp"
#include "utils/shell_escape.hpp"
#include <vector>

namespace toolchains {

std::string InstallPackageTool::name() const {
    return "install_package";
}

std::string InstallPackageTool::description() const {
    return "Install packages with pip, npm, apt, or brew";
}

std::string InstallPackageTool::category() const {
    return "system";
}

ToolSchema InstallPackageTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"package", {{"type", "string"}}},
            {"manager", {{"type", "string"}, {"enum", json::array({"pip", "npm", "apt", "brew", "auto"})}, {"default", "auto"}}},
            {"global", {{"type", "boolean"}, {"default", false}}},
            {"dry_run", {{"type", "boolean"}, {"default", false}}}
        }},
        {"required", json::array({"package"})}
    };
    return schema;
}

ToolResult InstallPackageTool::execute(const json& params) {
    std::string package = params["package"];
    std::string manager = params.value("manager", "auto");
    bool global = params.value("global", false);
    bool dry_run = params.value("dry_run", false);

    try {
        std::string selected_manager = manager;
        if (selected_manager == "auto") {
#ifdef _WIN32
            selected_manager = shell_command::first_available_command({"pip", "npm"});
#else
            selected_manager = shell_command::first_available_command({"pip", "npm", "brew", "apt-get"});
            if (selected_manager == "apt-get") {
                selected_manager = "apt";
            }
#endif
            if (selected_manager.empty()) {
                return ToolResult::error_result("INVALID_MANAGER", "no supported package manager was found on this host");
            }
        }

        std::string cmd;
        if (selected_manager == "pip") {
            cmd = "pip install " + shell_escape(package);
        } else if (selected_manager == "npm") {
            cmd = "npm install ";
            if (global) {
                cmd += "-g ";
            }
            cmd += shell_escape(package);
        } else if (selected_manager == "apt") {
            cmd = "sudo apt-get install -y " + shell_escape(package);
        } else if (selected_manager == "brew") {
            cmd = "brew install " + shell_escape(package);
        } else {
            return ToolResult::error_result("INVALID_MANAGER", "unsupported package manager");
        }

        if (dry_run) {
            return ToolResult::success_result({
                {"package", package},
                {"manager", selected_manager},
                {"command", cmd},
                {"dry_run", true},
                {"success", true}
            });
        }

        shell_command::Result result = shell_command::run(cmd, true);
        if (!result.started) {
            return ToolResult::error_result("EXEC_FAILED", "failed to start package manager");
        }
        if (result.exit_code != 0) {
            return ToolResult::error_result("INSTALL_FAILED", result.output.empty() ? "package installation failed" : result.output);
        }

        return ToolResult::success_result({
            {"package", package},
            {"manager", selected_manager},
            {"output", result.output},
            {"success", true}
        });

    } catch (const std::exception& e) {
        return ToolResult::error_result("INSTALL_FAILED", e.what());
    }
}

} // namespace toolchains