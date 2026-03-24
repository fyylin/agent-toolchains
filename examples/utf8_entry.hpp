#pragma once

#include "utils/encoding.hpp"
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

namespace toolchains::examples {

#ifdef _WIN32
inline void configure_utf8_console() {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
}

inline std::vector<std::string> collect_utf8_args(int argc, wchar_t* argv[]) {
    std::vector<std::string> args;
    args.reserve(static_cast<size_t>(argc));
    for (int i = 0; i < argc; ++i) {
        args.push_back(encoding::wide_to_utf8(argv[i]));
    }
    return args;
}
#else
inline void configure_utf8_console() {}

inline std::vector<std::string> collect_utf8_args(int argc, char* argv[]) {
    std::vector<std::string> args;
    args.reserve(static_cast<size_t>(argc));
    for (int i = 0; i < argc; ++i) {
        args.emplace_back(argv[i]);
    }
    return args;
}
#endif

} // namespace toolchains::examples