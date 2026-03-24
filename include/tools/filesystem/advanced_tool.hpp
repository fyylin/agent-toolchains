#pragma once
#include "core/tool_interface.hpp"

namespace toolchains {

class WatchFileTool : public ITool {
public:
    std::string name() const override { return "watch_file"; }
    std::string description() const override { return "监控文件变化"; }
    std::string category() const override { return "filesystem"; }
    ToolSchema schema() const override;
    ToolResult execute(const json& params) override;
};

class SymlinkTool : public ITool {
public:
    std::string name() const override { return "create_symlink"; }
    std::string description() const override { return "创建符号链接"; }
    std::string category() const override { return "filesystem"; }
    ToolSchema schema() const override;
    ToolResult execute(const json& params) override;
};

class ChmodTool : public ITool {
public:
    std::string name() const override { return "chmod"; }
    std::string description() const override { return "修改文件权限"; }
    std::string category() const override { return "filesystem"; }
    ToolSchema schema() const override;
    ToolResult execute(const json& params) override;
};

} // namespace toolchains
