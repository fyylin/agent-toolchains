#include "tools/filesystem/move_tool.hpp"
#include "utils/encoding.hpp"
#include <filesystem>

namespace fs = std::filesystem;

namespace toolchains {

ToolResult MoveTool::execute(const json& params) {
    try {
        std::string source = params.value("source", "");
        std::string dest = params.value("destination", params.value("dest", ""));

        if (source.empty() || dest.empty()) {
            return ToolResult::error_result("INVALID_PARAMS", "source and destination required");
        }

        fs::path src_path = encoding::utf8_to_path(source);
        fs::path dst_path = encoding::utf8_to_path(dest);

        if (!fs::exists(src_path)) {
            return ToolResult::error_result("NOT_FOUND", "Source not found");
        }

        fs::rename(src_path, dst_path);

        return ToolResult::success_result({
            {"source", source},
            {"dest", dest},
            {"moved", true}
        });
    } catch (const std::exception& e) {
        return ToolResult::error_result("MOVE_ERROR", e.what());
    }
}

} // namespace toolchains
