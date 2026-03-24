#include "tools/system/process_mgmt_tool.hpp"
#include "utils/encoding.hpp"
#include <cstdlib>

#ifdef _WIN32
#include <windows.h>
#include <tlhelp32.h>
#else
#include <signal.h>
#endif

namespace toolchains {

std::string KillProcessTool::name() const { return "kill_process"; }
std::string KillProcessTool::description() const { return "终止进程"; }
std::string KillProcessTool::category() const { return "system"; }

ToolSchema KillProcessTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"pid", {{"type", "integer"}}}
        }},
        {"required", json::array({"pid"})}
    };
    return schema;
}

ToolResult KillProcessTool::execute(const json& params) {
    int pid = params["pid"];

#ifdef _WIN32
    HANDLE hProcess = OpenProcess(PROCESS_TERMINATE, FALSE, pid);
    if (!hProcess) {
        return ToolResult::error_result("PROCESS_NOT_FOUND", "进程不存在");
    }

    bool success = TerminateProcess(hProcess, 1);
    CloseHandle(hProcess);

    if (!success) {
        return ToolResult::error_result("KILL_FAILED", "终止进程失败");
    }
#else
    if (kill(pid, SIGTERM) != 0) {
        return ToolResult::error_result("KILL_FAILED", "终止进程失败");
    }
#endif

    return ToolResult::success_result({{"pid", pid}});
}

std::string SetEnvTool::name() const { return "set_env"; }
std::string SetEnvTool::description() const { return "设置环境变量"; }
std::string SetEnvTool::category() const { return "system"; }

ToolSchema SetEnvTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"name", {{"type", "string"}}},
            {"value", {{"type", "string"}}}
        }},
        {"required", json::array({"name", "value"})}
    };
    return schema;
}

ToolResult SetEnvTool::execute(const json& params) {
    std::string name = params["name"];
    std::string value = params["value"];

#ifdef _WIN32
    std::wstring wide_name = encoding::utf8_to_wide(name);
    std::wstring wide_value = encoding::utf8_to_wide(value);
    if (!SetEnvironmentVariableW(wide_name.c_str(), wide_value.c_str())) {
        return ToolResult::error_result("SET_FAILED", "设置环境变量失败");
    }
#else
    if (setenv(name.c_str(), value.c_str(), 1) != 0) {
        return ToolResult::error_result("SET_FAILED", "设置环境变量失败");
    }
#endif

    return ToolResult::success_result({{"name", name}, {"value", value}});
}

} // namespace toolchains
