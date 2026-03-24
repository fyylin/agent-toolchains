#include "tools/system/process_tool.hpp"
#include "utils/encoding.hpp"
#include <fstream>

#ifdef _WIN32
#include <windows.h>
#include <tlhelp32.h>
#else
#include <dirent.h>
#include <unistd.h>
#endif

namespace toolchains {

ToolResult ProcessTool::execute(const json& params) {
    try {
        std::string filter = params.value("filter", "");
        json processes = json::array();

#ifdef _WIN32
        HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (snapshot == INVALID_HANDLE_VALUE) {
            return ToolResult::error_result("ERROR", "Failed to create snapshot");
        }

        PROCESSENTRY32W pe32;
        pe32.dwSize = sizeof(pe32);

        if (Process32FirstW(snapshot, &pe32)) {
            do {
                std::string name = encoding::wide_to_utf8(pe32.szExeFile);

                if (filter.empty() || name.find(filter) != std::string::npos) {
                    processes.push_back({
                        {"pid", pe32.th32ProcessID},
                        {"name", name}
                    });
                }
            } while (Process32NextW(snapshot, &pe32));
        }
        CloseHandle(snapshot);
#else
        DIR* dir = opendir("/proc");
        if (!dir) {
            return ToolResult::error_result("ERROR", "Failed to open /proc");
        }

        struct dirent* entry;
        while ((entry = readdir(dir)) != nullptr) {
            if (entry->d_type != DT_DIR) {
                continue;
            }

            try {
                int pid = std::stoi(entry->d_name);
                if (pid <= 0) {
                    continue;
                }

                std::string cmdline_path = "/proc/" + std::string(entry->d_name) + "/cmdline";
                std::ifstream cmdline(cmdline_path);
                std::string name;
                std::getline(cmdline, name, '\0');

                if (filter.empty() || name.find(filter) != std::string::npos) {
                    processes.push_back({
                        {"pid", pid},
                        {"name", name}
                    });
                }
            } catch (...) {
                // Ignore transient /proc entries that disappear while iterating.
            }
        }
        closedir(dir);
#endif

        return ToolResult::success_result({
            {"processes", processes},
            {"count", processes.size()}
        });
    } catch (const std::exception& e) {
        return ToolResult::error_result("ERROR", e.what());
    }
}

} // namespace toolchains
