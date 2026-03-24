#pragma once

#include "core/tool_interface.hpp"
#include "core/tool_registry.hpp"

namespace toolchains {

class DescribeTool : public ITool {
public:
    explicit DescribeTool(ToolRegistry* registry) : registry_(registry) {}

    std::string name() const override { return "describe_tool"; }
    std::string description() const override { return "获取工具详细信息"; }
    std::string category() const override { return "meta"; }

    ToolSchema schema() const override {
        return {
            {
                {"type", "object"},
                {"properties", {
                    {"name", {{"type", "string"}, {"description", "工具名称"}}}
                }},
                {"required", json::array({"name"})}
            }
        };
    }

    ToolResult execute(const json& params) override;

private:
    ToolRegistry* registry_;
};

} // namespace toolchains
