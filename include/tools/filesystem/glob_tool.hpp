#pragma once

#include "core/tool_interface.hpp"

namespace toolchains {

class GlobTool : public ITool {
public:
    std::string name() const override;
    std::string description() const override;
    std::string category() const override;
    ToolSchema schema() const override;
    ToolResult execute(const json& params) override;

private:
    bool match_pattern(const std::string& path, const std::string& pattern) const;
};

} // namespace toolchains
