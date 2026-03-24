#pragma once

#include "core/tool_interface.hpp"

namespace toolchains {

class ProcessTool : public ITool {
public:
    std::string name() const override { return "list_processes"; }
    std::string description() const override { return "列出运行中的进程"; }
    std::string category() const override { return "system"; }

    ToolSchema schema() const override {
        return {
            {
                {"type", "object"},
                {"properties", {
                    {"filter", {{"type", "string"}, {"description", "进程名过滤"}, {"default", ""}}}
                }}
            }
        };
    }

    ToolResult execute(const json& params) override;
};

} // namespace toolchains
