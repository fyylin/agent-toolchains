#pragma once

#include "core/tool_interface.hpp"
#include "utils/shell_escape.hpp"

#include <array>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

#ifdef _WIN32
#include "utils/encoding.hpp"
#include <windows.h>
#endif

namespace toolchains::shell_command {

struct Result {
    bool started = false;
    int exit_code = -1;
    std::string output;
};

inline Result run(const std::string& command, bool capture_output);

inline std::string command_in_dir(const std::string& path, const std::string& command) {
#ifdef _WIN32
    return "cd /d " + shell_escape(path) + " && " + command;
#else
    return "cd " + shell_escape(path) + " && " + command;
#endif
}

inline bool command_exists(const std::string& command) {
#ifdef _WIN32
    Result result = run("where " + shell_escape(command), true);
#else
    Result result = run("command -v " + shell_escape(command), true);
#endif
    return result.started && result.exit_code == 0;
}

inline std::string first_available_command(const std::vector<std::string>& commands) {
    for (const auto& command : commands) {
        if (command_exists(command)) {
            return command;
        }
    }
    return "";
}

#ifdef _WIN32
inline std::string codepage_to_utf8(const std::string& text, UINT code_page) {
    if (text.empty()) {
        return "";
    }

    int wide_size = MultiByteToWideChar(code_page, 0, text.data(), static_cast<int>(text.size()), nullptr, 0);
    if (wide_size <= 0) {
        return "";
    }

    std::wstring wide(static_cast<size_t>(wide_size), L'\0');
    if (MultiByteToWideChar(code_page, 0, text.data(), static_cast<int>(text.size()), wide.data(), wide_size) <= 0) {
        return "";
    }

    int utf8_size = WideCharToMultiByte(CP_UTF8, 0, wide.data(), wide_size, nullptr, 0, nullptr, nullptr);
    if (utf8_size <= 0) {
        return "";
    }

    std::string utf8(static_cast<size_t>(utf8_size), '\0');
    if (WideCharToMultiByte(CP_UTF8, 0, wide.data(), wide_size, utf8.data(), utf8_size, nullptr, nullptr) <= 0) {
        return "";
    }

    return utf8;
}

inline std::string normalize_windows_output(const std::string& text) {
    if (text.empty() || encoding::is_valid_utf8(text)) {
        return text;
    }

    std::string utf8 = codepage_to_utf8(text, GetOEMCP());
    if (!utf8.empty() && encoding::is_valid_utf8(utf8)) {
        return utf8;
    }

    utf8 = codepage_to_utf8(text, GetACP());
    if (!utf8.empty() && encoding::is_valid_utf8(utf8)) {
        return utf8;
    }

    return text;
}
#endif

inline Result run(const std::string& command, bool capture_output = true) {
#ifdef _WIN32
    std::wstring wrapped_command = encoding::utf8_to_wide(capture_output ? command + " 2>&1" : command);
    if (!capture_output) {
        int raw_exit_code = _wsystem(wrapped_command.c_str());
        return {raw_exit_code != -1, normalize_process_exit_code(raw_exit_code), ""};
    }

    std::unique_ptr<FILE, decltype(&_pclose)> pipe(_wpopen(wrapped_command.c_str(), L"rb"), _pclose);
#else
    if (!capture_output) {
        int raw_exit_code = std::system(command.c_str());
        return {raw_exit_code != -1, normalize_process_exit_code(raw_exit_code), ""};
    }

    std::string wrapped_command = command + " 2>&1";
    std::unique_ptr<FILE, decltype(&pclose)> pipe(popen(wrapped_command.c_str(), "r"), pclose);
#endif
    if (!pipe) {
        return {false, -1, ""};
    }

    std::array<char, 256> buffer;
    std::string result;
    while (fgets(buffer.data(), static_cast<int>(buffer.size()), pipe.get()) != nullptr) {
        result += buffer.data();
    }

#ifdef _WIN32
    FILE* raw_pipe = pipe.release();
    int exit_code = normalize_process_exit_code(_pclose(raw_pipe));
    result = normalize_windows_output(result);
#else
    FILE* raw_pipe = pipe.release();
    int exit_code = normalize_process_exit_code(pclose(raw_pipe));
#endif

    return {true, exit_code, result};
}

} // namespace toolchains::shell_command
