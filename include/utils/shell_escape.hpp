#pragma once

#include <string>
#include <sstream>

namespace toolchains {

inline std::string shell_escape(const std::string& arg) {
#ifdef _WIN32
    if (arg.find_first_of(" \t\n\v\"&<>|^()%!") == std::string::npos) {
        return arg;
    }
    std::string result = "\"";
    size_t backslash_count = 0;
    for (char c : arg) {
        if (c == '\\') {
            ++backslash_count;
            continue;
        }
        if (c == '"') {
            result.append(backslash_count * 2 + 1, '\\');
            result += '"';
            backslash_count = 0;
            continue;
        }

        result.append(backslash_count, '\\');
        backslash_count = 0;
        result += c;
    }
    result.append(backslash_count * 2, '\\');
    result += "\"";
    return result;
#else
    if (arg.find_first_of(" \t\n\v\"'\\$`!*?[](){};<>|&") == std::string::npos) {
        return arg;
    }
    std::string result = "'";
    for (char c : arg) {
        if (c == '\'') {
            result += "'\\''";
        } else {
            result += c;
        }
    }
    result += "'";
    return result;
#endif
}

} // namespace toolchains
