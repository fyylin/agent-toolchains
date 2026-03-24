#pragma once
#include "core/tool_interface.hpp"

namespace toolchains {

class BrowserAutomationTool : public ITool {
public:
    std::string name() const override;
    std::string description() const override;
    std::string category() const override;
    ToolSchema schema() const override;
    ToolResult execute(const json& params) override;

private:
    std::string run_playwright_command(const std::string& cmd);
};

} // namespace toolchains
