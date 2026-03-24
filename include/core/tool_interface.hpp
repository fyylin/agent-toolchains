#pragma once

#include <cstdio>
#include <future>
#include <string>
#include <vector>
#include <nlohmann/json.hpp>

#ifndef _WIN32
#include <sys/wait.h>
#ifndef _popen
#define _popen popen
#endif
#ifndef _pclose
#define _pclose pclose
#endif
#endif

using json = nlohmann::json;

namespace toolchains {

inline int normalize_process_exit_code(int status) {
#ifdef _WIN32
    return status;
#else
    if (status == -1) {
        return -1;
    }
    if (WIFEXITED(status)) {
        return WEXITSTATUS(status);
    }
    return status;
#endif
}

struct ToolResult {
    bool success;
    json data;
    std::string error;
    int64_t duration_ms = 0;
    json metadata;

    static ToolResult success_result(const json& data) {
        return {true, data, "", 0, {}};
    }

    static ToolResult error_result(const std::string& error_code, const std::string& message) {
        return {false, {}, error_code + ": " + message, 0, {}};
    }
};

struct ToolSchema {
    json parameters;
    json returns;
    std::vector<json> errors;
    std::vector<json> examples;
};

class ITool {
public:
    virtual ~ITool() = default;

    virtual std::string name() const = 0;
    virtual std::string description() const = 0;
    virtual std::string category() const { return "general"; }
    virtual ToolSchema schema() const = 0;

    virtual ToolResult execute(const json& params) = 0;

    virtual std::future<ToolResult> execute_async(const json& params) {
        return std::async(std::launch::async, [this, params]() {
            return execute(params);
        });
    }

    virtual void initialize() {}
    virtual void cleanup() {}

    virtual bool is_idempotent() const { return true; }
};

} // namespace toolchains
