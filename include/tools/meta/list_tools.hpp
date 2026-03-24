#pragma once

#include "core/tool_interface.hpp"
#include "core/tool_registry.hpp"

namespace toolchains {

class ListToolsTool : public ITool {
public:
    explicit ListToolsTool(ToolRegistry* registry) : registry_(registry) {}

    std::string name() const override { return "list_tools"; }
    std::string description() const override { return "列出所有可用工具"; }
    std::string category() const override { return "meta"; }

    ToolSchema schema() const override {
        return {
            {
                {"type", "object"},
                {"properties", {
                    {"category", {{"type", "string"}, {"description", "按类别过滤"}}}
                }}
            }
        };
    }

    ToolResult execute(const json& params) override;

private:
    ToolRegistry* registry_;
};

} // namespace toolchains
