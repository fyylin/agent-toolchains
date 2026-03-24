#pragma once
#include "core/tool_interface.hpp"
#include <chrono>
#include <map>
#include <mutex>

namespace toolchains {

class ShortMemoryTool : public ITool {
public:
    std::string name() const override;
    std::string description() const override;
    std::string category() const override;
    ToolSchema schema() const override;
    ToolResult execute(const json& params) override;

private:
    static std::map<std::string, std::pair<json, std::chrono::system_clock::time_point>> memory_;
    static std::mutex mutex_;
};

} // namespace toolchains
