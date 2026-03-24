#pragma once
#include "core/tool_interface.hpp"
#include <filesystem>

namespace toolchains {

class DeleteTool : public ITool {
public:
    std::string name() const override { return "delete_path"; }

    std::string description() const override {
        return "删除文件或目录";
    }

    ToolSchema schema() const override {
        return {
            {
                {"type", "object"},
                {"properties", {
                    {"path", {{"type", "string"}, {"description", "要删除的路径"}}},
                    {"recursive", {{"type", "boolean"}, {"description", "递归删除目录"}, {"default", false}}}
                }},
                {"required", json::array({"path"})}
            }
        };
    }

    ToolResult execute(const json& params) override {
        std::string path = params["path"];
        bool recursive = params.value("recursive", false);

        std::filesystem::path fs_path(path);

        if (!std::filesystem::exists(fs_path)) {
            return ToolResult::error_result("NOT_FOUND", "路径不存在: " + path);
        }

        try {
            if (std::filesystem::is_directory(fs_path)) {
                if (!recursive) {
                    return ToolResult::error_result("IS_DIRECTORY", "需要 recursive=true 才能删除目录");
                }
                std::filesystem::remove_all(fs_path);
            } else {
                std::filesystem::remove(fs_path);
            }

            return ToolResult::success_result({{"deleted", path}});
        } catch (const std::filesystem::filesystem_error& e) {
            return ToolResult::error_result("DELETE_ERROR", e.what());
        }
    }
};

} // namespace toolchains
