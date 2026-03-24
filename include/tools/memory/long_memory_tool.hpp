#pragma once
#include "core/tool_interface.hpp"
// #include <sqlite3.h>  // 暂时禁用
#include <memory>

namespace toolchains {

class LongMemoryTool : public ITool {
public:
    LongMemoryTool();
    ~LongMemoryTool();

    std::string name() const override;
    std::string description() const override;
    std::string category() const override;
    ToolSchema schema() const override;
    ToolResult execute(const json& params) override;

private:
    void init_db();
};

} // namespace toolchains
