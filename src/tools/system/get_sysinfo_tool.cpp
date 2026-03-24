#include "tools/system/get_sysinfo_tool.hpp"
#include <thread>

#ifdef _WIN32
#include <windows.h>
#include <sysinfoapi.h>
#elif __linux__
#include <sys/utsname.h>
#include <sys/sysinfo.h>
#elif __APPLE__
#include <sys/utsname.h>
#include <sys/sysctl.h>
#include <mach/mach.h>
#endif

namespace toolchains {

std::string GetSysinfoTool::name() const {
    return "get_sysinfo";
}

std::string GetSysinfoTool::description() const {
    return "获取系统信息，包括操作系统、架构、CPU、内存等";
}

std::string GetSysinfoTool::category() const {
    return "system";
}

ToolSchema GetSysinfoTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {}},
        {"required", json::array()}
    };
    return schema;
}

std::string GetSysinfoTool::get_os_name() {
#ifdef _WIN32
    return "Windows";
#elif __linux__
    return "Linux";
#elif __APPLE__
    return "macOS";
#else
    return "Unknown";
#endif
}

std::string GetSysinfoTool::get_os_version() {
#ifdef _WIN32
    OSVERSIONINFOEXW osvi = {};
    osvi.dwOSVersionInfoSize = sizeof(osvi);
    if (GetVersionExW((OSVERSIONINFOW*)&osvi)) {
        return std::to_string(osvi.dwMajorVersion) + "." + std::to_string(osvi.dwMinorVersion);
    }
    return "Unknown";
#elif __linux__ || __APPLE__
    struct utsname uts;
    if (uname(&uts) == 0) {
        return uts.release;
    }
    return "Unknown";
#else
    return "Unknown";
#endif
}

std::string GetSysinfoTool::get_arch() {
#ifdef _WIN32
    SYSTEM_INFO si;
    GetNativeSystemInfo(&si);
    switch (si.wProcessorArchitecture) {
        case PROCESSOR_ARCHITECTURE_AMD64: return "x64";
        case PROCESSOR_ARCHITECTURE_ARM64: return "arm64";
        case PROCESSOR_ARCHITECTURE_INTEL: return "x86";
        default: return "unknown";
    }
#elif __linux__ || __APPLE__
    struct utsname uts;
    if (uname(&uts) == 0) {
        return uts.machine;
    }
    return "unknown";
#else
    return "unknown";
#endif
}

int GetSysinfoTool::get_cpu_count() {
    return std::thread::hardware_concurrency();
}

int64_t GetSysinfoTool::get_memory_total() {
#ifdef _WIN32
    MEMORYSTATUSEX statex;
    statex.dwLength = sizeof(statex);
    if (GlobalMemoryStatusEx(&statex)) {
        return statex.ullTotalPhys / (1024 * 1024);
    }
    return 0;
#elif __linux__
    struct sysinfo si;
    if (sysinfo(&si) == 0) {
        return (si.totalram * si.mem_unit) / (1024 * 1024);
    }
    return 0;
#elif __APPLE__
    int64_t mem;
    size_t len = sizeof(mem);
    if (sysctlbyname("hw.memsize", &mem, &len, nullptr, 0) == 0) {
        return mem / (1024 * 1024);
    }
    return 0;
#else
    return 0;
#endif
}

int64_t GetSysinfoTool::get_memory_available() {
#ifdef _WIN32
    MEMORYSTATUSEX statex;
    statex.dwLength = sizeof(statex);
    if (GlobalMemoryStatusEx(&statex)) {
        return statex.ullAvailPhys / (1024 * 1024);
    }
    return 0;
#elif __linux__
    struct sysinfo si;
    if (sysinfo(&si) == 0) {
        return (si.freeram * si.mem_unit) / (1024 * 1024);
    }
    return 0;
#elif __APPLE__
    vm_statistics64_data_t vm_stat;
    mach_msg_type_number_t count = HOST_VM_INFO64_COUNT;
    if (host_statistics64(mach_host_self(), HOST_VM_INFO64, (host_info64_t)&vm_stat, &count) == KERN_SUCCESS) {
        return (vm_stat.free_count * vm_page_size) / (1024 * 1024);
    }
    return 0;
#else
    return 0;
#endif
}

ToolResult GetSysinfoTool::execute(const json& params) {
    try {
        return ToolResult::success_result({
            {"os", get_os_name()},
            {"os_version", get_os_version()},
            {"arch", get_arch()},
            {"cpu_count", get_cpu_count()},
            {"memory_total_mb", static_cast<int>(get_memory_total())},
            {"memory_available_mb", static_cast<int>(get_memory_available())},
            {"hostname", "localhost"}
        });
    } catch (const std::exception& e) {
        return ToolResult::error_result("EXECUTION_FAILED", e.what());
    }
}

} // namespace toolchains
