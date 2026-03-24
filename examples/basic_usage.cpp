#include "core/tool_registry.hpp"
#include "core/tool_executor.hpp"
#include "tools/builtin_tools.hpp"
#include <iostream>

using namespace toolchains;

int main() {
    ToolRegistry registry;
    ToolExecutor executor(registry);
    register_builtin_tools(registry, &executor);

    std::cout << "可用工具数量: " << registry.list_tools().size() << "\n\n";

    std::unordered_set<std::string> safe_allowlist = {
        "read_file",
        "list_dir",
        "describe_tool",
        "list_tools"
    };
    ToolRegistry safe_registry;
    ToolExecutor safe_executor(safe_registry);
    register_builtin_tools_filtered(safe_registry, safe_allowlist, &safe_executor);
    std::cout << "示例安全子集工具数量: " << safe_registry.list_tools().size() << "\n\n";

    json anthropic_tools = registry.generate_anthropic_tools();
    std::cout << "Anthropic 工具描述示例:\n";
    std::cout << anthropic_tools.at(0).dump(2) << "\n\n";

    json openai_tools = registry.generate_openai_tools();
    std::cout << "OpenAI tools 描述示例:\n";
    std::cout << openai_tools.at(0).dump(2) << "\n\n";

    json read_params = {
        {"path", "README.md"}
    };

    std::cout << "执行 read_file 工具...\n";
    ToolResult result = executor.execute("read_file", read_params);

    if (result.success) {
        std::cout << "成功! 文件大小: " << result.data["size"] << " 字节\n";
        std::cout << "内容预览: " << result.data["content"].get<std::string>().substr(0, 100) << "...\n";
    } else {
        std::cout << "失败: " << result.error << "\n";
    }

    std::cout << "\n执行 get_sysinfo 工具...\n";
    ToolResult sysinfo_result = executor.execute("get_sysinfo", {});

    if (sysinfo_result.success) {
        std::cout << "系统信息:\n";
        std::cout << "  OS: " << sysinfo_result.data["os"] << "\n";
        std::cout << "  架构: " << sysinfo_result.data["arch"] << "\n";
        std::cout << "  CPU 核心数: " << sysinfo_result.data["cpu_count"] << "\n";
    }

    return 0;
}
