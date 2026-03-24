#pragma once

#include "core/tool_interface.hpp"
#include "utils/encoding.hpp"
#include <filesystem>
#include <fstream>
#include <optional>
#include <stdexcept>
#include <string>
#include <system_error>
#include <unordered_set>
#include <vector>

namespace toolchains::examples {

namespace fs = std::filesystem;

struct LoadedProfile {
    std::string name;
    fs::path path;
    std::vector<std::string> tools;
    std::unordered_set<std::string> tool_set;
};

inline std::string display_path(const fs::path& path) {
    return encoding::path_to_utf8(path.lexically_normal());
}

inline std::optional<fs::path> find_repo_root(fs::path start = fs::current_path()) {
    std::error_code ec;
    fs::path current = fs::absolute(std::move(start), ec);
    if (ec) {
        current = fs::current_path();
    }

    while (true) {
        if (fs::exists(current / "CMakeLists.txt") && fs::exists(current / "docs" / "profiles")) {
            return current;
        }

        fs::path parent = current.parent_path();
        if (parent.empty() || parent == current) {
            break;
        }
        current = parent;
    }

    return std::nullopt;
}

inline LoadedProfile load_profile(const fs::path& profile_path) {
    std::ifstream input(profile_path, std::ios::binary);
    if (!input) {
        throw std::runtime_error("Failed to open profile file: " + display_path(profile_path));
    }

    json payload;
    input >> payload;

    if (!payload.contains("tools") || !payload["tools"].is_array()) {
        throw std::runtime_error("Profile is missing a tools array: " + display_path(profile_path));
    }

    LoadedProfile profile;
    profile.path = profile_path;
    profile.name = payload.value("profile", encoding::path_to_utf8(profile_path.stem()));

    for (const auto& item : payload["tools"]) {
        if (!item.is_string()) {
            throw std::runtime_error("Profile contains a non-string tool entry: " + display_path(profile_path));
        }

        const std::string tool_name = item.get<std::string>();
        profile.tools.push_back(tool_name);
        profile.tool_set.insert(tool_name);
    }

    return profile;
}

} // namespace toolchains::examples