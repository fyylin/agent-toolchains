#include <gtest/gtest.h>

#include <filesystem>

#include "tools/code/build_project_tool.hpp"
#include "tools/system/execute_shell_tool.hpp"
#include "tools/system/run_tests_tool.hpp"
#include "utils/encoding.hpp"
#include "utils/shell_escape.hpp"

using namespace toolchains;

TEST(ShellToolSchemaTest, RunTestsExposesConfigParameter) {
    RunTestsTool tool;
    const json properties = tool.schema().parameters.at("properties");
    ASSERT_TRUE(properties.contains("config"));
    EXPECT_EQ(properties.at("config").at("default"), "");
}

TEST(ShellToolSchemaTest, BuildProjectExposesConfigParameter) {
    BuildProjectTool tool;
    const json properties = tool.schema().parameters.at("properties");
    ASSERT_TRUE(properties.contains("config"));
    EXPECT_EQ(properties.at("config").at("default"), "");
}

TEST(ExecuteShellToolTest, ReportsCommandFailures) {
    ExecuteShellTool tool;
#ifdef _WIN32
    auto result = tool.execute({{"command", "cmd /c exit 7"}});
#else
    auto result = tool.execute({{"command", "sh -c 'exit 7'"}});
#endif
    EXPECT_FALSE(result.success);
    EXPECT_NE(result.error.find("EXECUTION_ERROR"), std::string::npos);
}

TEST(ExecuteShellToolTest, SupportsUnicodeWorkingDirectory) {
    ExecuteShellTool tool;
#ifdef _WIN32
    std::filesystem::path dir = std::filesystem::temp_directory_path() / L"agent_toolchains_中文_测试";
#else
    std::filesystem::path dir = std::filesystem::temp_directory_path() / u8"agent_toolchains_中文_测试";
#endif
    std::filesystem::create_directories(dir);

    const std::string path = shell_escape(encoding::path_to_utf8(dir));
#ifdef _WIN32
    const std::string command = "cd /d " + path + " && echo 中文OK";
#else
    const std::string command = "cd " + path + " && printf '中文OK\\n'";
#endif

    auto result = tool.execute({{"command", command}});
    std::filesystem::remove_all(dir);

    ASSERT_TRUE(result.success) << result.error;
    ASSERT_TRUE(result.data.contains("stdout"));
    EXPECT_NE(result.data.at("stdout").get<std::string>().find("中文OK"), std::string::npos);
}