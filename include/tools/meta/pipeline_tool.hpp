#pragma once

#include "core/tool_interface.hpp"
#include "core/tool_executor.hpp"

namespace toolchains {

class PipelineTool : public ITool {
public:
    explicit PipelineTool(ToolExecutor* executor) : executor_(executor) {}

    std::string name() const override { return "pipeline_execute"; }
    std::string description() const override { return "串联执行多个工具"; }
    std::string category() const override { return "meta"; }

    ToolSchema schema() const override {
        return {
            {
                {"type", "object"},
                {"properties", {
                    {"steps", {
                        {"type", "array"},
                        {"description", "工具执行步骤"},
                        {"items", {
                            {"type", "object"},
                            {"properties", {
                                {"tool", {{"type", "string"}, {"description", "工具名"}}},
                                {"params", {{"type", "object"}, {"description", "参数"}}}
                            }},
                            {"required", json::array({"tool", "params"})}
                        }}
                    }}
                }},
                {"required", json::array({"steps"})}
            }
        };
    }

    ToolResult execute(const json& params) override;

private:
    ToolExecutor* executor_;
};

} // namespace toolchains
