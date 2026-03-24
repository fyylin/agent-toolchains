#pragma once

#include "core/tool_interface.hpp"

namespace toolchains {

class MoveTool : public ITool {
public:
    std::string name() const override { return "move_file"; }
    std::string description() const override { return "移动或重命名文件"; }
    std::string category() const override { return "filesystem"; }

    ToolSchema schema() const override {
        return {
            {
                {"type", "object"},
                {"properties", {
                    {"source", {{"type", "string"}, {"description", "源路径"}}},
                    {"dest", {{"type", "string"}, {"description", "目标路径"}}}
                }},
                {"required", json::array({"source", "dest"})}
            }
        };
    }

    ToolResult execute(const json& params) override;
};

} // namespace toolchains
