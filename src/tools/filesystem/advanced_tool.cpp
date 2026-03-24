#include "tools/filesystem/advanced_tool.hpp"
#include <fstream>
#ifdef _WIN32
#include <windows.h>
#else
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace toolchains {

ToolSchema WatchFileTool::schema() const {
    return {{{{"type", "object"}, {"properties", {{{"path", {{"type", "string"}}}, {"timeout_ms", {{"type", "integer"}, {"default", 5000}}}}}}, {"required", json::array({"path"})}}}};
}

ToolResult WatchFileTool::execute(const json& params) {
    std::string path = params["path"];
    int timeout = params.value("timeout_ms", 5000);

#ifdef _WIN32
    HANDLE hFile = CreateFileA(path.c_str(), FILE_LIST_DIRECTORY, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, NULL);
    if (hFile == INVALID_HANDLE_VALUE) return ToolResult::error_result("FILE_ERROR", "Cannot watch file");

    DWORD dwWaitStatus = WaitForSingleObject(hFile, timeout);
    CloseHandle(hFile);
    return ToolResult::success_result({{"changed", dwWaitStatus == WAIT_OBJECT_0}});
#else
    struct stat st1, st2;
    if (stat(path.c_str(), &st1) != 0) return ToolResult::error_result("FILE_NOT_FOUND", "File not found");
    usleep(timeout * 1000);
    if (stat(path.c_str(), &st2) != 0) return ToolResult::error_result("FILE_ERROR", "File disappeared");
    return ToolResult::success_result({{"changed", st1.st_mtime != st2.st_mtime}});
#endif
}

ToolSchema SymlinkTool::schema() const {
    return {{{{"type", "object"}, {"properties", {{{"target", {{"type", "string"}}}, {"link", {{"type", "string"}}}}}}, {"required", json::array({"target", "link"})}}}};
}

ToolResult SymlinkTool::execute(const json& params) {
    std::string target = params["target"];
    std::string link = params["link"];

#ifdef _WIN32
    DWORD flags = SYMBOLIC_LINK_FLAG_ALLOW_UNPRIVILEGED_CREATE;
    if (!CreateSymbolicLinkA(link.c_str(), target.c_str(), flags)) {
        return ToolResult::error_result("SYMLINK_ERROR", "Failed to create symlink");
    }
#else
    if (symlink(target.c_str(), link.c_str()) != 0) {
        return ToolResult::error_result("SYMLINK_ERROR", "Failed to create symlink");
    }
#endif
    return ToolResult::success_result({{"link", link}});
}

ToolSchema ChmodTool::schema() const {
    return {{{{"type", "object"}, {"properties", {{{"path", {{"type", "string"}}}, {"mode", {{"type", "string"}}}}}}, {"required", json::array({"path", "mode"})}}}};
}

ToolResult ChmodTool::execute(const json& params) {
    std::string path = params["path"];

#ifdef _WIN32
    return ToolResult::error_result("NOT_SUPPORTED", "chmod not supported on Windows");
#else
    std::string mode_str = params["mode"].is_string() ? params["mode"].get<std::string>() : params["mode"].dump();
    mode_t mode = std::stoi(mode_str, nullptr, 8);
    if (chmod(path.c_str(), mode) != 0) {
        return ToolResult::error_result("CHMOD_ERROR", "Failed to change permissions");
    }
    return ToolResult::success_result({{"path", path}, {"mode", mode_str}});
#endif
}

} // namespace toolchains
