#include "tools/communication/docs_collab_tool.hpp"
#include "utils/encoding.hpp"
#include "utils/shell_command.hpp"
#include "utils/shell_escape.hpp"
#include <filesystem>
#include <fstream>

namespace toolchains {

std::string DocsCollabTool::name() const {
    return "docs_collab";
}

std::string DocsCollabTool::description() const {
    return "Collaborate on local Markdown documents";
}

std::string DocsCollabTool::category() const {
    return "communication";
}

ToolSchema DocsCollabTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"action", {{"type", "string"}, {"enum", json::array({"read", "create", "update", "search"})}}},
            {"path", {{"type", "string"}, {"default", "."}}},
            {"doc_id", {{"type", "string"}}},
            {"title", {{"type", "string"}}},
            {"content", {{"type", "string"}}},
            {"query", {{"type", "string"}}}
        }},
        {"required", json::array({"action"})}
    };
    return schema;
}

ToolResult DocsCollabTool::execute(const json& params) {
    std::string action = params["action"];
    std::filesystem::path base_dir = encoding::utf8_to_path(params.value("path", "."));
    std::filesystem::path docs_dir = base_dir / "docs";

    try {
        std::filesystem::create_directories(docs_dir);

        if (action == "create") {
            std::string title = params["title"];
            std::string content = params.value("content", "");
            std::filesystem::path filename = docs_dir / encoding::utf8_to_path(title + ".md");
            std::ofstream ofs(filename, std::ios::binary);
            ofs << "# " << title << "\n\n" << content;
            return ToolResult::success_result({{"doc_id", encoding::path_to_utf8(filename)}, {"created", true}});
        }
        if (action == "read") {
            std::filesystem::path filename = encoding::utf8_to_path(params["doc_id"]);
            if (filename.is_relative()) {
                filename = base_dir / filename;
            }
            std::ifstream ifs(filename, std::ios::binary);
            if (!ifs.good()) {
                return ToolResult::error_result("NOT_FOUND", "document not found");
            }
            std::string content((std::istreambuf_iterator<char>(ifs)), std::istreambuf_iterator<char>());
            return ToolResult::success_result({{"doc_id", encoding::path_to_utf8(filename)}, {"content", content}});
        }
        if (action == "update") {
            std::filesystem::path filename = encoding::utf8_to_path(params["doc_id"]);
            if (filename.is_relative()) {
                filename = base_dir / filename;
            }
            std::string content = params.value("content", "");
            std::ofstream ofs(filename, std::ios::binary | std::ios::trunc);
            if (!ofs.good()) {
                return ToolResult::error_result("NOT_FOUND", "document not found");
            }
            ofs << content;
            return ToolResult::success_result({{"doc_id", encoding::path_to_utf8(filename)}, {"updated", true}});
        }
        if (action == "search") {
            std::string query = params.value("query", "");
            std::string cmd = "rg -n --no-heading -- " + shell_escape(query) + " " + shell_escape(encoding::path_to_utf8(docs_dir));
            shell_command::Result result = shell_command::run(cmd, true);
            if (!result.started) {
                return ToolResult::error_result("SEARCH_FAILED", "failed to start search command");
            }
            if (result.exit_code != 0 && result.exit_code != 1) {
                return ToolResult::error_result("SEARCH_FAILED", result.output.empty() ? "search command failed" : result.output);
            }

            json results = json::array();
            std::istringstream stream(result.output);
            for (std::string line; std::getline(stream, line); ) {
                if (!line.empty()) {
                    results.push_back(line);
                }
            }
            return ToolResult::success_result({{"results", results}, {"count", results.size()}});
        }
        return ToolResult::error_result("INVALID_ACTION", "supported actions: create, read, update, search");
    } catch (const std::exception& e) {
        return ToolResult::error_result("DOCS_COLLAB_ERROR", e.what());
    }
}

} // namespace toolchains
