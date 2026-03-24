#include "core/tool_executor.hpp"
#include "tools/builtin_tools.hpp"
#include "profile_support.hpp"
#include "utf8_entry.hpp"
#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <unordered_map>
#include <unordered_set>
#include <vector>

using namespace toolchains;
using namespace toolchains::examples;

namespace {

int run_validate_profiles(const std::vector<std::string>& args) {
    auto repo_root = find_repo_root();
    if (!repo_root) {
        throw std::runtime_error("Could not locate the repository root from the current working directory.");
    }

    std::filesystem::path profiles_dir = (args.size() > 1)
        ? encoding::utf8_to_path(args[1])
        : (*repo_root / "docs" / "profiles");

    if (!std::filesystem::exists(profiles_dir)) {
        throw std::runtime_error("Profiles directory does not exist: " + display_path(profiles_dir));
    }

    ToolRegistry registry;
    ToolExecutor executor(registry);
    register_builtin_tools(registry, &executor);

    std::vector<std::string> runtime_tools = registry.list_tools();
    std::sort(runtime_tools.begin(), runtime_tools.end());
    std::unordered_set<std::string> runtime_set(runtime_tools.begin(), runtime_tools.end());

    std::vector<std::filesystem::path> profile_files;
    for (const auto& entry : std::filesystem::directory_iterator(profiles_dir)) {
        if (entry.is_regular_file() && entry.path().extension() == ".json") {
            profile_files.push_back(entry.path());
        }
    }
    std::sort(profile_files.begin(), profile_files.end());

    if (profile_files.empty()) {
        throw std::runtime_error("No profile JSON files were found in: " + display_path(profiles_dir));
    }

    bool all_ok = true;
    size_t validated = 0;
    size_t skipped = 0;

    for (const auto& profile_path : profile_files) {
        std::ifstream input(profile_path, std::ios::binary);
        if (!input) {
            throw std::runtime_error("Failed to open profile file: " + display_path(profile_path));
        }

        json payload;
        input >> payload;

        const std::string file_name = encoding::path_to_utf8(profile_path.filename());
        const std::string expected_profile_name = encoding::path_to_utf8(profile_path.stem());

        if (!payload.contains("tools")) {
            ++skipped;
            std::cout << "[SKIP] " << file_name << " (no tools array)\n";
            continue;
        }

        ++validated;
        std::vector<std::string> issues;
        std::unordered_map<std::string, size_t> counts;
        std::unordered_set<std::string> profile_tool_set;
        size_t tool_count = 0;

        if (!payload["tools"].is_array()) {
            issues.push_back("tools must be a JSON array");
        } else {
            for (const auto& item : payload["tools"]) {
                if (!item.is_string()) {
                    issues.push_back("tools contains a non-string entry");
                    continue;
                }

                const std::string tool_name = item.get<std::string>();
                ++tool_count;
                ++counts[tool_name];
                profile_tool_set.insert(tool_name);

                if (runtime_set.find(tool_name) == runtime_set.end()) {
                    issues.push_back("unknown tool: " + tool_name);
                }
            }
        }

        for (const auto& [tool_name, count] : counts) {
            if (count > 1) {
                issues.push_back("duplicate tool entry: " + tool_name);
            }
        }

        const std::string profile_name = payload.value("profile", expected_profile_name);
        if (profile_name != expected_profile_name) {
            issues.push_back("profile field does not match file name stem: expected "
                + expected_profile_name + ", got " + profile_name);
        }

        if (expected_profile_name == "full-host") {
            for (const auto& runtime_tool : runtime_tools) {
                if (profile_tool_set.find(runtime_tool) == profile_tool_set.end()) {
                    issues.push_back("full-host is missing runtime tool: " + runtime_tool);
                }
            }

            if (tool_count != runtime_tools.size()) {
                issues.push_back("full-host tool count does not match runtime registry count");
            }
        }

        if (issues.empty()) {
            std::cout << "[OK]   " << file_name << " (" << tool_count << " tools)\n";
            continue;
        }

        all_ok = false;
        std::cout << "[FAIL] " << file_name << "\n";
        for (const auto& issue : issues) {
            std::cout << "  - " << issue << '\n';
        }
    }

    std::cout << "\nValidated " << validated
              << " profile file(s) against " << runtime_tools.size()
              << " registered tool(s); skipped " << skipped
              << " metadata file(s).\n";

    return all_ok ? 0 : 1;
}

} // namespace

#ifdef _WIN32
int wmain(int argc, wchar_t* argv[]) {
    try {
        configure_utf8_console();
        return run_validate_profiles(collect_utf8_args(argc, argv));
    } catch (const std::exception& e) {
        std::cerr << "validate_profiles error: " << e.what() << std::endl;
        return 1;
    }
}
#else
int main(int argc, char* argv[]) {
    try {
        configure_utf8_console();
        return run_validate_profiles(collect_utf8_args(argc, argv));
    } catch (const std::exception& e) {
        std::cerr << "validate_profiles error: " << e.what() << std::endl;
        return 1;
    }
}
#endif