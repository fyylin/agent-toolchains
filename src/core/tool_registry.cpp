#include "core/tool_registry.hpp"
#include <algorithm>

namespace toolchains {

void ToolRegistry::register_tool(std::unique_ptr<ITool> tool) {
    if (!tool) return;
    std::string name = tool->name();
    tools_[name] = std::move(tool);
}

void ToolRegistry::register_tools(std::vector<std::unique_ptr<ITool>> tools) {
    for (auto& tool : tools) {
        register_tool(std::move(tool));
    }
}

ITool* ToolRegistry::get_tool(const std::string& name) {
    auto it = tools_.find(name);
    return it != tools_.end() ? it->second.get() : nullptr;
}

bool ToolRegistry::has_tool(const std::string& name) const {
    return tools_.find(name) != tools_.end();
}

std::vector<std::string> ToolRegistry::list_tools() const {
    std::vector<std::string> names;
    names.reserve(tools_.size());
    for (const auto& [name, _] : tools_) {
        names.push_back(name);
    }
    return names;
}

std::vector<std::string> ToolRegistry::list_tools_by_category(const std::string& category) const {
    std::vector<std::string> names;
    for (const auto& [name, tool] : tools_) {
        if (tool->category() == category) {
            names.push_back(name);
        }
    }
    return names;
}

json ToolRegistry::generate_anthropic_tools() const {
    json tools = json::array();
    for (const auto& [name, tool] : tools_) {
        ToolSchema schema = tool->schema();
        tools.push_back({
            {"name", name},
            {"description", tool->description()},
            {"input_schema", schema.parameters}
        });
    }
    return tools;
}

json ToolRegistry::generate_openai_functions() const {
    json functions = json::array();
    for (const auto& [name, tool] : tools_) {
        ToolSchema schema = tool->schema();
        functions.push_back({
            {"name", name},
            {"description", tool->description()},
            {"parameters", schema.parameters}
        });
    }
    return functions;
}

json ToolRegistry::generate_openai_tools() const {
    json tools = json::array();
    for (const auto& [name, tool] : tools_) {
        ToolSchema schema = tool->schema();
        tools.push_back({
            {"type", "function"},
            {"function", {
                {"name", name},
                {"description", tool->description()},
                {"parameters", schema.parameters}
            }}
        });
    }
    return tools;
}

std::string ToolRegistry::generate_text_description() const {
    std::string desc = "Available Tools:\n\n";
    for (const auto& [name, tool] : tools_) {
        desc += "## " + name + "\n";
        desc += tool->description() + "\n\n";
    }
    return desc;
}

json ToolRegistry::get_tool_description(const std::string& name) const {
    auto it = tools_.find(name);
    if (it == tools_.end()) return nullptr;

    ToolSchema schema = it->second->schema();
    return {
        {"name", name},
        {"description", it->second->description()},
        {"category", it->second->category()},
        {"parameters", schema.parameters},
        {"returns", schema.returns}
    };
}

void ToolRegistry::initialize_all() {
    for (auto& [_, tool] : tools_) {
        tool->initialize();
    }
}

void ToolRegistry::cleanup_all() {
    for (auto& [_, tool] : tools_) {
        tool->cleanup();
    }
}

} // namespace toolchains
