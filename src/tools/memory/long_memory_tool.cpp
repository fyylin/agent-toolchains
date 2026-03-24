#include "tools/memory/long_memory_tool.hpp"
#ifdef HAS_SQLITE3
#include <sqlite3.h>
#endif
#include <cstring>

namespace toolchains {

LongMemoryTool::LongMemoryTool() {}
LongMemoryTool::~LongMemoryTool() {}

void LongMemoryTool::init_db() {}

std::string LongMemoryTool::name() const {
    return "long_memory";
}

std::string LongMemoryTool::description() const {
    return "长期记忆存储（SQLite持久化，当前禁用）";
}

std::string LongMemoryTool::category() const {
    return "memory";
}

ToolSchema LongMemoryTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"action", {{"type", "string"}}},
            {"category", {{"type", "string"}}},
            {"key", {{"type", "string"}}},
            {"value", {{"type", "string"}}}
        }},
        {"required", json::array({"action"})}
    };
    return schema;
}

ToolResult LongMemoryTool::execute(const json& params) {
    return ToolResult::error_result("SQLITE_DISABLED", "SQLite support disabled (install via vcpkg)");
}

} // namespace toolchains
