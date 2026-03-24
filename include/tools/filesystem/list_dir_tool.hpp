#pragma once

#include "core/tool_interface.hpp"

namespace toolchains {

class ListDirTool : public ITool {
public:
    std::string name() const override;
    std::string description() const override;
    std::string category() const override;
    ToolSchema schema() const override;
    ToolResult execute(const json& params) override;

private:
    void list_recursive(const std::filesystem::path& dir,
                        json& files,
                        int64_t& total_size,
                        int depth,
                        int max_depth,
                        const std::string& pattern,
                        bool include_hidden);
    bool match_pattern(const std::string& name, const std::string& pattern);
};

} // namespace toolchains
