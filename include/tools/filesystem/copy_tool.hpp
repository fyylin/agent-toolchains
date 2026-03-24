#pragma once

#include "core/tool_interface.hpp"

namespace toolchains {

class CopyTool : public ITool {
public:
    std::string name() const override { return "copy_file"; }
    std::string description() const override { return "复制文件或目录"; }
    std::string category() const override { return "filesystem"; }

    ToolSchema schema() const override {
        return {
            {
                {"type", "object"},
                {"properties", {
                    {"source", {{"type", "string"}, {"description", "源路径"}}},
                    {"dest", {{"type", "string"}, {"description", "目标路径"}}},
                    {"recursive", {{"type", "boolean"}, {"description", "递归复制目录"}, {"default", false}}}
                }},
                {"required", json::array({"source", "dest"})}
            }
        };
    }

    ToolResult execute(const json& params) override;
};

} // namespace toolchains
