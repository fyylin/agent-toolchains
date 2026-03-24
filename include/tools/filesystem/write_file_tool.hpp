#pragma once

#include "core/tool_interface.hpp"

namespace toolchains {

class WriteFileTool : public ITool {
public:
    std::string name() const override;
    std::string description() const override;
    std::string category() const override;
    ToolSchema schema() const override;
    ToolResult execute(const json& params) override;
    bool is_idempotent() const override { return false; }
};

} // namespace toolchains
