#pragma once

#include "core/tool_interface.hpp"

namespace toolchains {

class FindTool : public ITool {
public:
    std::string name() const override { return "find_files"; }
    std::string description() const override { return "查找文件"; }
    std::string category() const override { return "filesystem"; }

    ToolSchema schema() const override {
        return {
            {
                {"type", "object"},
                {"properties", {
                    {"path", {{"type", "string"}, {"description", "搜索路径"}, {"default", "."}}},
                    {"pattern", {{"type", "string"}, {"description", "文件名模式(支持*和?)"}}},
                    {"type", {{"type", "string"}, {"description", "类型:file/dir"}, {"default", "file"}}}
                }},
                {"required", json::array({"pattern"})}
            }
        };
    }

    ToolResult execute(const json& params) override;
};

} // namespace toolchains
