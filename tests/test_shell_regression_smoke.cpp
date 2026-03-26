#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <system_error>
#include <thread>

#include "tools/async/background_tool.hpp"
#include "tools/code/search_code_tool.hpp"
#include "tools/code/build_project_tool.hpp"
#include "tools/automation/browser_automation_tool.hpp"
#include "tools/communication/docs_collab_tool.hpp"
#include "tools/filesystem/list_dir_tool.hpp"
#include "tools/git/git_branch_tool.hpp"
#include "tools/git/git_tool.hpp"
#include "tools/system/execute_shell_tool.hpp"
#include "tools/system/install_package_tool.hpp"
#include "tools/system/run_tests_tool.hpp"
#include "utils/encoding.hpp"
#include "utils/shell_command.hpp"
#include "utils/shell_escape.hpp"

using namespace toolchains;

namespace {

bool require_true(bool condition, const std::string& message) {
    if (!condition) {
        std::cerr << message << std::endl;
        return false;
    }
    return true;
}

std::string encode_base64(const std::string& input) {
    static const char* table =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
        "abcdefghijklmnopqrstuvwxyz"
        "0123456789+/";

    std::string output;
    output.reserve(((input.size() + 2) / 3) * 4);
    for (size_t i = 0; i < input.size(); i += 3) {
        uint32_t chunk = static_cast<uint32_t>(static_cast<unsigned char>(input[i])) << 16;
        if (i + 1 < input.size()) {
            chunk |= static_cast<uint32_t>(static_cast<unsigned char>(input[i + 1])) << 8;
        }
        if (i + 2 < input.size()) {
            chunk |= static_cast<uint32_t>(static_cast<unsigned char>(input[i + 2]));
        }

        output.push_back(table[(chunk >> 18) & 0x3F]);
        output.push_back(table[(chunk >> 12) & 0x3F]);
        output.push_back(i + 1 < input.size() ? table[(chunk >> 6) & 0x3F] : '=');
        output.push_back(i + 2 < input.size() ? table[chunk & 0x3F] : '=');
    }
    return output;
}

} // namespace

int main(int argc, char* argv[]) {
    (void)argc;
    {
        BrowserAutomationTool tool;
        ToolResult result = tool.execute({
            {"action", "navigate"},
            {"url", "https://example.com"}
        });
        if (!require_true(!result.success, "browser_automation navigate should not report success without a real session")) {
            return 1;
        }
        if (!require_true(result.error.find("NOT_IMPLEMENTED") != std::string::npos,
                          "browser_automation navigate should return NOT_IMPLEMENTED")) {
            return 1;
        }
    }

    {
        RunTestsTool tool;
        const json properties = tool.schema().parameters.at("properties");
        if (!require_true(properties.contains("config"), "run_tests schema is missing config")) {
            return 1;
        }
    }

    {
        RunTestsTool tool;
        const std::filesystem::path build_dir = std::filesystem::absolute(argv[0]).parent_path().parent_path();
        ToolResult result = tool.execute({
            {"path", encoding::path_to_utf8(build_dir)},
            {"framework", "ctest"},
            {"config", "Release"},
            {"pattern", "smoke_tool_list"}
        });
        if (!require_true(result.success, std::string("run_tests ctest pattern failed: ") + result.error)) {
            return 1;
        }

        const std::string output = result.data.at("output").get<std::string>();
        if (!require_true(output.find("smoke_tool_list") != std::string::npos,
                          "run_tests ctest pattern output did not include the targeted test")) {
            return 1;
        }
        if (!require_true(output.find("1/1") != std::string::npos,
                          "run_tests ctest pattern did not narrow execution to one test")) {
            return 1;
        }
    }

    {
        BuildProjectTool tool;
        const json properties = tool.schema().parameters.at("properties");
        if (!require_true(properties.contains("config"), "build_project schema is missing config")) {
            return 1;
        }
    }

    {
        InstallPackageTool tool;
        const json properties = tool.schema().parameters.at("properties");
        if (!require_true(properties.contains("dry_run"), "install_package schema is missing dry_run")) {
            return 1;
        }

        ToolResult result = tool.execute({{"package", "demo-package"}, {"manager", "pip"}, {"dry_run", true}});
        if (!require_true(result.success, std::string("install_package dry_run failed: ") + result.error)) {
            return 1;
        }
        if (!require_true(result.data.value("dry_run", false), "install_package dry_run did not report dry_run=true")) {
            return 1;
        }
        if (!require_true(result.data.contains("command"), "install_package dry_run did not return command")) {
            return 1;
        }
    }

    {
        ExecuteShellTool tool;
        const json properties = tool.schema().parameters.at("properties");
        if (!require_true(properties.contains("working_dir"), "execute_shell schema is missing working_dir")) {
            return 1;
        }
        if (!require_true(properties.contains("program"), "execute_shell schema is missing program")) {
            return 1;
        }
        if (!require_true(properties.contains("args"), "execute_shell schema is missing args")) {
            return 1;
        }
    }

    {
        DocsCollabTool tool;
        const json properties = tool.schema().parameters.at("properties");
        if (!require_true(properties.contains("path"), "docs_collab schema is missing path")) {
            return 1;
        }
    }

    {
        DocsCollabTool tool;
        std::error_code ec;
#ifdef _WIN32
        const std::filesystem::path dir = std::filesystem::temp_directory_path() / L"agent_toolchains_docs_collab";
#else
        const std::filesystem::path dir = std::filesystem::temp_directory_path() / "agent_toolchains_docs_collab";
#endif
        std::filesystem::remove_all(dir, ec);
        std::filesystem::create_directories(dir, ec);
        if (!require_true(!ec, std::string("failed to create docs_collab temp dir: ") + ec.message())) {
            return 1;
        }

        ToolResult created = tool.execute({
            {"action", "create"},
            {"path", encoding::path_to_utf8(dir)},
            {"title", "Sprint Notes"},
            {"content", "initial line\n"}
        });
        if (!require_true(created.success, std::string("docs_collab create failed: ") + created.error)) {
            return 1;
        }

        const std::string doc_id = created.data.at("doc_id").get<std::string>();
        ToolResult updated = tool.execute({
            {"action", "update"},
            {"path", encoding::path_to_utf8(dir)},
            {"doc_id", doc_id},
            {"content", "# Sprint Notes\n\nupdated line\n"}
        });
        if (!require_true(updated.success, std::string("docs_collab update failed: ") + updated.error)) {
            return 1;
        }

        ToolResult searched = tool.execute({
            {"action", "search"},
            {"path", encoding::path_to_utf8(dir)},
            {"query", "updated line"}
        });
        std::filesystem::remove_all(dir, ec);

        if (!require_true(searched.success, std::string("docs_collab search failed: ") + searched.error)) {
            return 1;
        }
        if (!require_true(searched.data.at("count").get<size_t>() == 1,
                          "docs_collab scoped search did not return the expected result count")) {
            return 1;
        }
    }

    {
        GitBranchTool tool;
        std::error_code ec;
#ifdef _WIN32
        const std::filesystem::path dir = std::filesystem::temp_directory_path() / L"agent_toolchains_git_branch";
#else
        const std::filesystem::path dir = std::filesystem::temp_directory_path() / "agent_toolchains_git_branch";
#endif
        std::filesystem::remove_all(dir, ec);
        std::filesystem::create_directories(dir, ec);
        if (!require_true(!ec, std::string("failed to create git_branch temp dir: ") + ec.message())) {
            return 1;
        }

        shell_command::Result init_result = shell_command::run(
            shell_command::command_in_dir(encoding::path_to_utf8(dir),
                                          "git init && git config user.name test && git config user.email test@example.com"),
            true);
        if (!require_true(init_result.started && init_result.exit_code == 0,
                          std::string("failed to initialize temporary git repo: ") + init_result.output)) {
            return 1;
        }

        ToolResult branch_result = tool.execute({
            {"action", "create"},
            {"name", "feature/test"},
            {"path", encoding::path_to_utf8(dir)}
        });
        std::filesystem::remove_all(dir, ec);

        if (!require_true(branch_result.success, std::string("git_branch create on unborn repo failed: ") + branch_result.error)) {
            return 1;
        }
    }

    {
        GitDiffTool tool;
        std::error_code ec;
#ifdef _WIN32
        const std::filesystem::path dir = std::filesystem::temp_directory_path() / L"agent_toolchains_git_diff";
#else
        const std::filesystem::path dir = std::filesystem::temp_directory_path() / "agent_toolchains_git_diff";
#endif
        std::filesystem::remove_all(dir, ec);
        std::filesystem::create_directories(dir, ec);
        if (!require_true(!ec, std::string("failed to create git_diff temp dir: ") + ec.message())) {
            return 1;
        }

        shell_command::Result init_result = shell_command::run(
            shell_command::command_in_dir(encoding::path_to_utf8(dir), "git init"),
            true);
        if (!require_true(init_result.started && init_result.exit_code == 0,
                          std::string("failed to initialize git repo for git_diff test: ") + init_result.output)) {
            return 1;
        }

        {
            std::ofstream(dir / "new_file.txt", std::ios::binary) << "hello";
        }

        ToolResult diff_result = tool.execute({
            {"path", encoding::path_to_utf8(dir)},
            {"staged", false}
        });
        std::filesystem::remove_all(dir, ec);

        if (!require_true(diff_result.success, std::string("git_diff failed on untracked files: ") + diff_result.error)) {
            return 1;
        }
        if (!require_true(diff_result.data.contains("untracked"), "git_diff did not report untracked files")) {
            return 1;
        }
        if (!require_true(diff_result.data.at("untracked").size() == 1,
                          "git_diff reported an unexpected untracked file count")) {
            return 1;
        }
    }

    {
        SearchCodeTool tool;
        std::error_code ec;
#ifdef _WIN32
        const std::filesystem::path dir = std::filesystem::temp_directory_path() / L"agent_toolchains_search_code";
#else
        const std::filesystem::path dir = std::filesystem::temp_directory_path() / "agent_toolchains_search_code";
#endif
        std::filesystem::remove_all(dir, ec);
        std::filesystem::create_directories(dir, ec);
        if (!require_true(!ec, std::string("failed to create search_code temp dir: ") + ec.message())) {
            return 1;
        }

        const std::filesystem::path source_path = dir / "sample.cpp";
        {
            std::ofstream output(source_path, std::ios::binary);
            output << "int pick_top_category();\n";
        }

        ToolResult result = tool.execute({
            {"path", encoding::path_to_utf8(dir)},
            {"pattern", "pick_top_category"},
            {"type", "function"}
        });
        std::filesystem::remove_all(dir, ec);

        if (!require_true(result.success, std::string("search_code function search failed: ") + result.error)) {
            return 1;
        }
        if (!require_true(result.data.at("matches").get<std::string>().find("pick_top_category") != std::string::npos,
                          "search_code function search did not find a C++ function-style symbol")) {
            return 1;
        }
    }

    {
        ListDirTool tool;
        std::error_code ec;
#ifdef _WIN32
        const std::filesystem::path dir = std::filesystem::temp_directory_path() / L"agent_toolchains_list_dir";
#else
        const std::filesystem::path dir = std::filesystem::temp_directory_path() / "agent_toolchains_list_dir";
#endif
        const std::filesystem::path nested = dir / "nested";
        std::filesystem::remove_all(dir, ec);
        std::filesystem::create_directories(nested, ec);
        if (!require_true(!ec, std::string("failed to create list_dir temp dir: ") + ec.message())) {
            return 1;
        }

        {
            std::ofstream(dir / "root.cpp", std::ios::binary) << "abc";
            std::ofstream(nested / "child.cpp", std::ios::binary) << "wxyz";
            std::ofstream(dir / ".hidden.cpp", std::ios::binary) << "hidden";
            std::ofstream(dir / "note.txt", std::ios::binary) << "note";
        }

        ToolResult result = tool.execute({
            {"path", encoding::path_to_utf8(dir)},
            {"recursive", true},
            {"pattern", "*.cpp"},
            {"include_hidden", false}
        });
        std::filesystem::remove_all(dir, ec);

        if (!require_true(result.success, std::string("list_dir recursive search failed: ") + result.error)) {
            return 1;
        }
        if (!require_true(result.data.at("total_count").get<int>() == 2,
                          "list_dir recursive filtering returned an unexpected file count")) {
            return 1;
        }
        if (!require_true(result.data.at("total_size").get<int>() == 7,
                          "list_dir recursive total_size did not sum visible matching files")) {
            return 1;
        }
    }

    {
        const std::string escaped = shell_escape("frame_%04d.png");
        if (!require_true(escaped.find("%%04d") == std::string::npos,
                          "shell_escape should not duplicate percent in ffmpeg-style patterns")) {
            return 1;
        }
    }

    {
        ExecuteShellTool tool;
#ifdef _WIN32
        ToolResult result = tool.execute({{"command", "cmd /c (echo fail) & exit /b 7"}});
#else
        ToolResult result = tool.execute({{"command", "sh -c 'echo fail; exit 7'"}});
#endif
        if (!require_true(!result.success, "execute_shell should fail on non-zero exit")) {
            return 1;
        }
        if (!require_true(result.error.find("EXECUTION_ERROR") != std::string::npos,
                          "execute_shell did not report EXECUTION_ERROR")) {
            return 1;
        }
        if (!require_true(result.error.find("fail") != std::string::npos,
                          "execute_shell did not include command output in the failure message")) {
            return 1;
        }
    }

    {
        ExecuteShellTool tool;
        const std::string expected = u8"\u4e2d\u6587\u8f93\u51faOK";
#ifdef _WIN32
        const std::filesystem::path dir = std::filesystem::temp_directory_path() / L"agent_toolchains_\u4e2d\u6587\u76ee\u5f55";
#else
        const std::filesystem::path dir = std::filesystem::temp_directory_path() / u8"agent_toolchains_\u4e2d\u6587\u76ee\u5f55";
#endif
        std::error_code ec;
        std::filesystem::remove_all(dir, ec);
        std::filesystem::create_directories(dir, ec);
        if (!require_true(!ec, std::string("failed to create unicode temp dir: ") + ec.message())) {
            return 1;
        }

        ToolResult result = tool.execute({
            {"command", "echo " + expected},
            {"working_dir", encoding::path_to_utf8(dir)}
        });

        std::filesystem::remove_all(dir, ec);

        if (!require_true(result.success, std::string("execute_shell failed in unicode dir: ") + result.error)) {
            return 1;
        }
        if (!require_true(result.data.contains("stdout"), "execute_shell unicode result missing stdout")) {
            return 1;
        }

        const std::string stdout_text = result.data.at("stdout").get<std::string>();
        if (!require_true(stdout_text.find(expected) != std::string::npos,
                          "execute_shell unicode stdout did not preserve Chinese text")) {
            return 1;
        }
    }

    {
        ExecuteShellTool tool;
        const std::string expected = "quoted path ok";
#ifdef _WIN32
        ToolResult result = tool.execute({
            {"program", "cmd"},
            {"args", json::array({"/c", "echo " + expected})}
        });
#else
        ToolResult result = tool.execute({
            {"program", "sh"},
            {"args", json::array({"-c", "printf '" + expected + "\\n'"})}
        });
#endif
        if (!require_true(result.success, std::string("execute_shell program/args failed: ") + result.error)) {
            return 1;
        }
        const std::string stdout_text = result.data.at("stdout").get<std::string>();
        if (!require_true(stdout_text.find(expected) != std::string::npos,
                          "execute_shell program/args did not preserve the expected output")) {
            return 1;
        }
    }

    {
        BackgroundExecuteTool execute_tool;
        TaskOutputTool output_tool;
        std::error_code ec;
#ifdef _WIN32
        const std::filesystem::path dir = std::filesystem::temp_directory_path() / L"agent_toolchains_background_output";
#else
        const std::filesystem::path dir = std::filesystem::temp_directory_path() / "agent_toolchains_background_output";
#endif
        const std::filesystem::path original_dir = std::filesystem::current_path();
        std::filesystem::remove_all(dir, ec);
        std::filesystem::create_directories(dir, ec);
        if (!require_true(!ec, std::string("failed to create background task temp dir: ") + ec.message())) {
            return 1;
        }

        std::filesystem::current_path(dir, ec);
        if (!require_true(!ec, std::string("failed to enter background task temp dir: ") + ec.message())) {
            std::filesystem::remove_all(dir, ec);
            return 1;
        }

#ifdef _WIN32
        ToolResult started = execute_tool.execute({{"command", "cmd /c echo background-ok"}});
#else
        ToolResult started = execute_tool.execute({{"command", "echo background-ok"}});
#endif

        bool restored = false;
        auto restore_and_cleanup = [&]() {
            if (!restored) {
                std::filesystem::current_path(original_dir, ec);
                restored = true;
            }
            std::filesystem::remove_all(dir, ec);
        };

        if (!require_true(started.success, std::string("background_execute failed: ") + started.error)) {
            restore_and_cleanup();
            return 1;
        }

        const int task_id = started.data.at("task_id").get<int>();
        bool saw_output = false;
        std::string last_output;
        for (int attempt = 0; attempt < 20; ++attempt) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            ToolResult output = output_tool.execute({{"task_id", task_id}});
            if (!require_true(output.success, std::string("task_output failed: ") + output.error)) {
                restore_and_cleanup();
                return 1;
            }
            last_output = output.data.value("output", "");
            if (last_output.find("background-ok") != std::string::npos) {
                saw_output = true;
                break;
            }
        }

        restore_and_cleanup();
        if (!require_true(saw_output,
                          std::string("task_output did not capture short background command output: ") + last_output)) {
            return 1;
        }
    }

#ifdef _WIN32
    {
        const std::filesystem::path tool_path = std::filesystem::absolute(argv[0]).parent_path() / "tool.exe";
        if (!require_true(std::filesystem::exists(tool_path), "tool.exe was not found next to the regression executable")) {
            return 1;
        }

        const std::filesystem::path dir = std::filesystem::temp_directory_path() / L"agent_toolchains_base64_stdin";
        const std::filesystem::path output_path = dir / L"base64_payload.txt";
        std::error_code ec;
        std::filesystem::remove_all(dir, ec);
        std::filesystem::create_directories(dir, ec);
        if (!require_true(!ec, std::string("failed to create base64 temp dir: ") + ec.message())) {
            return 1;
        }

        const std::string expected = "base64-ok";
        const json payload = {
            {"path", encoding::path_to_utf8(output_path)},
            {"content", expected}
        };
        const std::string base64_payload = encode_base64(payload.dump());
        const std::string command =
            "powershell -Command " +
            shell_escape("'" + base64_payload + "' | & '" + encoding::path_to_utf8(tool_path) + "' write_file --params-stdin-base64");

        shell_command::Result command_result = shell_command::run(command, true);
        if (!require_true(command_result.started, "failed to launch PowerShell base64 stdin regression command")) {
            return 1;
        }
        if (!require_true(command_result.exit_code == 0,
                          std::string("PowerShell base64 stdin regression failed: ") + command_result.output)) {
            return 1;
        }
        if (!require_true(std::filesystem::exists(output_path), "base64 stdin regression did not create the output file")) {
            return 1;
        }

        std::ifstream input(output_path, std::ios::binary);
        std::string content((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
        std::filesystem::remove_all(dir, ec);
        if (!require_true(content == expected, "base64 stdin regression wrote unexpected content")) {
            return 1;
        }
    }

    {
        const std::filesystem::path tool_path = std::filesystem::absolute(argv[0]).parent_path() / "tool.exe";
        if (!require_true(std::filesystem::exists(tool_path), "tool.exe was not found for --list encoding regression")) {
            return 1;
        }

        shell_command::Result command_result = shell_command::run(
            shell_escape(encoding::path_to_utf8(tool_path)) + " --list",
            true);
        if (!require_true(command_result.started, "failed to launch tool --list regression command")) {
            return 1;
        }
        if (!require_true(command_result.exit_code == 0,
                          std::string("tool --list regression failed: ") + command_result.output)) {
            return 1;
        }
        if (!require_true(command_result.output.find("read_file") != std::string::npos &&
                          command_result.output.find("execute_shell") != std::string::npos,
                          std::string("tool --list output did not contain expected tool names: ") + command_result.output)) {
            return 1;
        }
    }
#endif

    return 0;
}
