#pragma once

#include "core/tool_interface.hpp"
#include "utils/encoding.hpp"
#include <cstdlib>

namespace toolchains {

class EnvTool : public ITool {
public:
    std::string name() const override { return "get_env"; }
    std::string description() const override { return "读取环境变量"; }
    std::string category() const override { return "system"; }

    ToolSchema schema() const override {
        ToolSchema schema;
        schema.parameters = {
            {"type", "object"},
            {"properties", {
                {"name", {{"type", "string"}, {"description", "环境变量名"}}}
            }},
            {"required", json::array({"name"})}
        };
        schema.returns = {
            {"type", "object"},
            {"properties", {
                {"value", {{"type", "string"}}},
                {"exists", {{"type", "boolean"}}}
            }}
        };
        return schema;
    }

    ToolResult execute(const json& params) override {
        if (!params.contains("name")) {
            return ToolResult::error_result("INVALID_PARAMS", "缺少参数: name");
        }

        std::string name = params["name"].get<std::string>();
#ifdef _WIN32
        std::wstring wide_name = encoding::utf8_to_wide(name);
        const wchar_t* value = _wgetenv(wide_name.c_str());
        if (value == nullptr) {
            return ToolResult::success_result({
                {"value", ""},
                {"exists", false}
            });
        }

        return ToolResult::success_result({
            {"value", encoding::wide_to_utf8(value)},
            {"exists", true}
        });
#else
        const char* value = std::getenv(name.c_str());
        if (value == nullptr) {
            return ToolResult::success_result({
                {"value", ""},
                {"exists", false}
            });
        }

        return ToolResult::success_result({
            {"value", std::string(value)},
            {"exists", true}
        });
#endif
    }
};

} // namespace toolchains
