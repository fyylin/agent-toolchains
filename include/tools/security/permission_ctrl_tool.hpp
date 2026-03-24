#pragma once
#include "core/tool_interface.hpp"
#include <map>
#include <set>

namespace toolchains {

class PermissionCtrlTool : public ITool {
public:
    std::string name() const override;
    std::string description() const override;
    std::string category() const override;
    ToolSchema schema() const override;
    ToolResult execute(const json& params) override;

private:
    static std::map<std::string, std::set<std::string>> role_permissions_;
};

} // namespace toolchains
