#pragma once

#include "core/tool_interface.hpp"

namespace toolchains {

class RegexReplaceTool : public ITool {
public:
    std::string name() const override;
    std::string description() const override;
    std::string category() const override;
    ToolSchema schema() const override;
    ToolResult execute(const json& params) override;
};

class RegexMatchTool : public ITool {
public:
    std::string name() const override { return "regex_match"; }
    std::string description() const override { return "正则表达式匹配"; }
    std::string category() const override { return "text"; }
    ToolSchema schema() const override;
    ToolResult execute(const json& params) override;
};

} // namespace toolchains
