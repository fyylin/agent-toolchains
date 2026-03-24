#include "tools/utility/uuid_tool.hpp"
#include <random>
#include <sstream>
#include <iomanip>

namespace toolchains {

std::string UuidTool::name() const {
    return "uuid";
}

std::string UuidTool::description() const {
    return "生成 UUID（v4 随机）";
}

std::string UuidTool::category() const {
    return "utility";
}

ToolSchema UuidTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"count", {{"type", "integer"}, {"default", 1}}}
        }}
    };
    return schema;
}

ToolResult UuidTool::execute(const json& params) {
    int count = params.value("count", 1);

    try {
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<> dis(0, 15);

        json uuids = json::array();
        for (int i = 0; i < count; i++) {
            std::stringstream ss;
            ss << std::hex;
            for (int j = 0; j < 8; j++) ss << dis(gen);
            ss << "-";
            for (int j = 0; j < 4; j++) ss << dis(gen);
            ss << "-4";
            for (int j = 0; j < 3; j++) ss << dis(gen);
            ss << "-";
            ss << (dis(gen) & 0x3 | 0x8);
            for (int j = 0; j < 3; j++) ss << dis(gen);
            ss << "-";
            for (int j = 0; j < 12; j++) ss << dis(gen);
            uuids.push_back(ss.str());
        }

        return ToolResult::success_result({{"uuids", uuids}, {"count", count}});

    } catch (const std::exception& e) {
        return ToolResult::error_result("UUID_ERROR", e.what());
    }
}

} // namespace toolchains
