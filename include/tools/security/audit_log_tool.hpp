#pragma once
#include "core/tool_interface.hpp"
#include <fstream>

namespace toolchains {

class AuditLogTool : public ITool {
public:
    std::string name() const override;
    std::string description() const override;
    std::string category() const override;
    ToolSchema schema() const override;
    ToolResult execute(const json& params) override;

private:
    static std::string log_file_;
};

} // namespace toolchains
