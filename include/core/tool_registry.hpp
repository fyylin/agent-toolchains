#pragma once

#include "tool_interface.hpp"
#include <memory>
#include <unordered_map>
#include <vector>

namespace toolchains {

class ToolRegistry {
public:
    ToolRegistry() = default;
    ~ToolRegistry() = default;

    // 注册工具
    void register_tool(std::unique_ptr<ITool> tool);
    void register_tools(std::vector<std::unique_ptr<ITool>> tools);

    // 查询工具
    ITool* get_tool(const std::string& name);
    bool has_tool(const std::string& name) const;
    std::vector<std::string> list_tools() const;
    std::vector<std::string> list_tools_by_category(const std::string& category) const;

    // 生成工具描述
    json generate_openai_functions() const;
    json generate_openai_tools() const;
    json generate_anthropic_tools() const;
    std::string generate_text_description() const;
    json get_tool_description(const std::string& name) const;

    // 初始化所有工具
    void initialize_all();
    void cleanup_all();

private:
    std::unordered_map<std::string, std::unique_ptr<ITool>> tools_;
};

} // namespace toolchains
