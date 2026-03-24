#include "tools/filesystem/copy_tool.hpp"
#include "utils/encoding.hpp"
#include <filesystem>

namespace fs = std::filesystem;

namespace toolchains {

ToolResult CopyTool::execute(const json& params) {
    try {
        std::string source = params.value("source", "");
        std::string dest = params.value("destination", params.value("dest", ""));
        bool recursive = params.value("recursive", false);

        if (source.empty() || dest.empty()) {
            return ToolResult::error_result("INVALID_PARAMS", "source and destination required");
        }

        fs::path src_path = encoding::utf8_to_path(source);
        fs::path dst_path = encoding::utf8_to_path(dest);

        if (!fs::exists(src_path)) {
            return ToolResult::error_result("NOT_FOUND", "Source not found");
        }

        if (fs::is_directory(src_path)) {
            if (!recursive) {
                return ToolResult::error_result("IS_DIRECTORY", "Use recursive=true for directories");
            }
            fs::copy(src_path, dst_path, fs::copy_options::recursive);
        } else {
            fs::copy_file(src_path, dst_path, fs::copy_options::overwrite_existing);
        }

        return ToolResult::success_result({
            {"source", source},
            {"dest", dest},
            {"copied", true}
        });
    } catch (const std::exception& e) {
        return ToolResult::error_result("COPY_ERROR", e.what());
    }
}

} // namespace toolchains
