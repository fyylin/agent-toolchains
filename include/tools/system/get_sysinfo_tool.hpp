#pragma once

#include "core/tool_interface.hpp"

namespace toolchains {

class GetSysinfoTool : public ITool {
public:
    std::string name() const override;
    std::string description() const override;
    std::string category() const override;
    ToolSchema schema() const override;
    ToolResult execute(const json& params) override;

private:
    std::string get_os_name();
    std::string get_os_version();
    std::string get_arch();
    int get_cpu_count();
    int64_t get_memory_total();
    int64_t get_memory_available();
};

} // namespace toolchains
