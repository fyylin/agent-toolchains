#include <gtest/gtest.h>
#include "core/tool_registry.hpp"
#include "core/tool_executor.hpp"
#include "tools/builtin_tools.hpp"

using namespace toolchains;

TEST(ToolRegistryTest, RegistersExpectedCoreTools) {
    ToolRegistry registry;
    ToolExecutor executor(registry);
    register_builtin_tools(registry, &executor);

    EXPECT_TRUE(registry.has_tool("read_file"));
    EXPECT_TRUE(registry.has_tool("get_sysinfo"));
    EXPECT_TRUE(registry.has_tool("execute_shell"));
    EXPECT_TRUE(registry.has_tool("pipeline_execute"));
    EXPECT_GE(registry.list_tools().size(), 80u);
}

TEST(ToolRegistryTest, ExportsSchemaForAgents) {
    ToolRegistry registry;
    ToolExecutor executor(registry);
    register_builtin_tools(registry, &executor);

    auto anthropic = registry.generate_anthropic_tools();
    ASSERT_FALSE(anthropic.empty());
    EXPECT_TRUE(anthropic[0].contains("name"));
    EXPECT_TRUE(anthropic[0].contains("input_schema"));
}
