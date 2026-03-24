#include "core/tool_executor.hpp"
#include "tools/builtin_tools.hpp"
#include "profile_support.hpp"
#include "utf8_entry.hpp"
#include <algorithm>
#include <iostream>
#include <stdexcept>

using namespace toolchains;
using namespace toolchains::examples;

namespace {

int run_profiled_usage(const std::vector<std::string>& args) {
    auto repo_root = find_repo_root();
    if (!repo_root) {
        throw std::runtime_error("Could not locate the repository root from the current working directory.");
    }

    std::filesystem::path profile_path = (args.size() > 1)
        ? encoding::utf8_to_path(args[1])
        : (*repo_root / "docs" / "profiles" / "core-safe.json");

    LoadedProfile profile = load_profile(profile_path);

    ToolRegistry registry;
    ToolExecutor executor(registry);
    register_builtin_tools_filtered(registry, profile.tool_set, &executor);

    std::vector<std::string> registered_tools = registry.list_tools();
    std::sort(registered_tools.begin(), registered_tools.end());

    std::cout << "Profile: " << profile.name << '\n';
    std::cout << "Profile file: " << display_path(profile.path) << '\n';
    std::cout << "Registered tools: " << registered_tools.size() << "\n\n";

    const size_t preview_count = std::min<size_t>(8, registered_tools.size());
    std::cout << "First tools:";
    if (preview_count == 0) {
        std::cout << " (none)";
    }
    std::cout << '\n';
    for (size_t i = 0; i < preview_count; ++i) {
        std::cout << "  - " << registered_tools[i] << '\n';
    }
    std::cout << '\n';

    json anthropic_tools = registry.generate_anthropic_tools();
    json openai_tools = registry.generate_openai_tools();
    std::cout << "Anthropic descriptors: " << anthropic_tools.size() << '\n';
    std::cout << "OpenAI tools descriptors: " << openai_tools.size() << '\n';

    if (!openai_tools.empty()) {
        std::cout << "First OpenAI descriptor name: "
                  << openai_tools.at(0).at("function").at("name").get<std::string>()
                  << "\n\n";
    } else {
        std::cout << '\n';
    }

    std::filesystem::path sample_path = (args.size() > 2)
        ? encoding::utf8_to_path(args[2])
        : (*repo_root / "README.md");

    if (registry.has_tool("read_file")) {
        ToolResult result = executor.execute("read_file", {
            {"path", encoding::path_to_utf8(sample_path)}
        });

        if (!result.success) {
            throw std::runtime_error("read_file failed: " + result.error);
        }

        std::cout << "read_file call succeeded.\n";
        std::cout << "read_file size: " << result.data.value("size", 0) << " bytes\n";
        if (result.data.contains("encoding") && result.data["encoding"].is_string()) {
            std::cout << "read_file encoding: " << result.data["encoding"].get<std::string>() << '\n';
        }
    } else {
        std::cout << "Selected profile does not expose read_file; skipping sample execution.\n";
    }

    return 0;
}

} // namespace

#ifdef _WIN32
int wmain(int argc, wchar_t* argv[]) {
    try {
        configure_utf8_console();
        return run_profiled_usage(collect_utf8_args(argc, argv));
    } catch (const std::exception& e) {
        std::cerr << "profiled_usage error: " << e.what() << std::endl;
        return 1;
    }
}
#else
int main(int argc, char* argv[]) {
    try {
        configure_utf8_console();
        return run_profiled_usage(collect_utf8_args(argc, argv));
    } catch (const std::exception& e) {
        std::cerr << "profiled_usage error: " << e.what() << std::endl;
        return 1;
    }
}
#endif