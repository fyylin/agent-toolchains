#include <gtest/gtest.h>
#include "core/tool_registry.hpp"
#include "core/tool_executor.hpp"
#include "tools/builtin_tools.hpp"

using namespace toolchains;

TEST(ToolExecutorTest, ReportsMissingTool) {
    ToolRegistry registry;
    ToolExecutor executor(registry);

    auto result = executor.execute("missing_tool", json::object());
    EXPECT_FALSE(result.success);
    EXPECT_NE(result.error.find("TOOL_NOT_FOUND"), std::string::npos);
}

TEST(ToolExecutorTest, ValidatesRequiredParameters) {
    ToolRegistry registry;
    ToolExecutor executor(registry);
    register_builtin_tools(registry, &executor);

    auto result = executor.execute("get_env", json::object());
    EXPECT_FALSE(result.success);
    EXPECT_NE(result.error.find("INVALID_PARAMS"), std::string::npos);
}

TEST(ToolExecutorTest, ExecutesSimpleTool) {
    ToolRegistry registry;
    ToolExecutor executor(registry);
    register_builtin_tools(registry, &executor);

    auto result = executor.execute("get_time", json::object());
    EXPECT_TRUE(result.success);
    EXPECT_TRUE(result.data.contains("timestamp"));
}
