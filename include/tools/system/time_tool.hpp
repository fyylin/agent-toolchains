#pragma once
#include "core/tool_interface.hpp"
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>

namespace toolchains {

class TimeTool : public ITool {
public:
    std::string name() const override { return "get_time"; }

    std::string description() const override {
        return "获取当前时间和时间戳";
    }

    ToolSchema schema() const override {
        return {
            {
                {"type", "object"},
                {"properties", {
                    {"format", {{"type", "string"}, {"description", "时间格式: iso/timestamp/readable"}, {"default", "iso"}}}
                }}
            }
        };
    }

    ToolResult execute(const json& params) override {
        std::string format = params.value("format", "iso");

        auto now = std::chrono::system_clock::now();
        auto timestamp = std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch()).count();
        std::time_t time = std::chrono::system_clock::to_time_t(now);

        json result;
        result["timestamp"] = timestamp;

        std::stringstream ss;
        if (format == "iso") {
            ss << std::put_time(std::gmtime(&time), "%Y-%m-%dT%H:%M:%SZ");
            result["time"] = ss.str();
        } else if (format == "readable") {
            ss << std::put_time(std::localtime(&time), "%Y-%m-%d %H:%M:%S");
            result["time"] = ss.str();
        }

        return ToolResult::success_result(result);
    }
};

} // namespace toolchains
