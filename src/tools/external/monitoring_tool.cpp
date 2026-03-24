#include "tools/external/monitoring_tool.hpp"
#include "utils/shell_command.hpp"
#include "utils/shell_escape.hpp"

#include <sstream>

namespace toolchains {

namespace {

json parse_wmic_kv(const std::string& output) {
    json values = json::object();
    std::istringstream stream(output);
    for (std::string line; std::getline(stream, line); ) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        const size_t pos = line.find('=');
        if (pos == std::string::npos || pos == 0) {
            continue;
        }
        values[line.substr(0, pos)] = line.substr(pos + 1);
    }
    return values;
}

ToolResult metrics_from_wmic() {
    shell_command::Result cpu_result = shell_command::run("wmic cpu get loadpercentage /value 2>nul", true);
    if (!cpu_result.started || cpu_result.exit_code != 0) {
        return ToolResult::error_result("MONITORING_ERROR", cpu_result.output.empty() ? "failed to read CPU metrics" : cpu_result.output);
    }

    shell_command::Result mem_result = shell_command::run("wmic OS get FreePhysicalMemory,TotalVisibleMemorySize /value 2>nul", true);
    if (!mem_result.started || mem_result.exit_code != 0) {
        return ToolResult::error_result("MONITORING_ERROR", mem_result.output.empty() ? "failed to read memory metrics" : mem_result.output);
    }

    const json cpu_values = parse_wmic_kv(cpu_result.output);
    const json mem_values = parse_wmic_kv(mem_result.output);
    double cpu_percent = 0.0;
    double memory_percent = 0.0;

    if (cpu_values.contains("LoadPercentage")) {
        cpu_percent = std::stod(cpu_values.at("LoadPercentage").get<std::string>());
    }
    if (mem_values.contains("FreePhysicalMemory") && mem_values.contains("TotalVisibleMemorySize")) {
        const double free_mem = std::stod(mem_values.at("FreePhysicalMemory").get<std::string>());
        const double total_mem = std::stod(mem_values.at("TotalVisibleMemorySize").get<std::string>());
        if (total_mem > 0.0) {
            memory_percent = ((total_mem - free_mem) / total_mem) * 100.0;
        }
    }

    return ToolResult::success_result({{"cpu_percent", cpu_percent}, {"memory_percent", memory_percent}, {"source", "wmic"}});
}

ToolResult metrics_from_powershell() {
    std::string script =
        "$cpu=(Get-CimInstance Win32_Processor | Measure-Object -Property LoadPercentage -Average).Average; "
        "$os=Get-CimInstance Win32_OperatingSystem; "
        "$total=[double]$os.TotalVisibleMemorySize; "
        "$free=[double]$os.FreePhysicalMemory; "
        "$mem=if ($total -gt 0) { (($total-$free)/$total)*100.0 } else { 0 }; "
        "@{cpu_percent=[double]$cpu; memory_percent=[double]$mem; source='powershell'} | ConvertTo-Json -Compress";
    std::string cmd = "powershell -NoProfile -Command " + shell_escape(script);
    shell_command::Result result = shell_command::run(cmd, true);
    if (!result.started) {
        return ToolResult::error_result("MONITORING_ERROR", "failed to start PowerShell metrics command");
    }
    if (result.exit_code != 0) {
        return ToolResult::error_result("MONITORING_ERROR", result.output.empty() ? "PowerShell metrics command failed" : result.output);
    }

    try {
        json parsed = json::parse(result.output);
        return ToolResult::success_result(parsed);
    } catch (const std::exception& e) {
        return ToolResult::error_result("MONITORING_ERROR", std::string("failed to parse PowerShell metrics output: ") + e.what());
    }
}

} // namespace

std::string MonitoringTool::name() const {
    return "monitoring";
}

std::string MonitoringTool::description() const {
    return "Read simple host health and metrics information";
}

std::string MonitoringTool::category() const {
    return "external";
}

ToolSchema MonitoringTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"action", {{"type", "string"}, {"enum", json::array({"metrics", "alerts", "health"})}}},
            {"service", {{"type", "string"}}},
            {"metric", {{"type", "string"}}}
        }},
        {"required", json::array({"action"})}
    };
    return schema;
}

ToolResult MonitoringTool::execute(const json& params) {
    std::string action = params["action"];

    try {
        if (action == "metrics") {
#ifdef _WIN32
            ToolResult wmic_result = metrics_from_wmic();
            if (wmic_result.success) {
                return wmic_result;
            }
            return metrics_from_powershell();
#else
            return ToolResult::error_result("NOT_IMPLEMENTED", "metrics are only implemented for Windows in the current build");
#endif
        }
        if (action == "health") {
            return ToolResult::success_result({{"status", "ok"}, {"timestamp", std::time(nullptr)}});
        }
        return ToolResult::error_result("INVALID_ACTION", "supported actions: metrics, health");
    } catch (const std::exception& e) {
        return ToolResult::error_result("MONITORING_ERROR", e.what());
    }
}

} // namespace toolchains