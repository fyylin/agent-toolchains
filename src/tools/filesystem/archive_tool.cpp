#include "tools/filesystem/archive_tool.hpp"
#include <fstream>
#include <filesystem>

#ifdef _WIN32
#include <windows.h>
#else
#include <archive.h>
#include <archive_entry.h>
#endif

namespace toolchains {
namespace fs = std::filesystem;

std::string CreateArchiveTool::name() const { return "create_archive"; }
std::string CreateArchiveTool::description() const { return "创建压缩归档"; }
std::string CreateArchiveTool::category() const { return "filesystem"; }

ToolSchema CreateArchiveTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"archive_path", {{"type", "string"}}},
            {"source_paths", {{"type", "array"}, {"items", {{"type", "string"}}}}},
            {"format", {{"type", "string"}, {"enum", json::array({"zip", "tar"})}, {"default", "zip"}}}
        }},
        {"required", json::array({"archive_path", "source_paths"})}
    };
    return schema;
}

ToolResult CreateArchiveTool::execute(const json& params) {
    std::string archive_path = params["archive_path"];
    json source_paths = params["source_paths"];
    std::string format = params.value("format", "zip");

#ifdef _WIN32
    return ToolResult::error_result("NOT_IMPLEMENTED", "Windows 压缩功能需要第三方库");
#else
    struct archive* a = archive_write_new();

    if (format == "zip") {
        archive_write_set_format_zip(a);
    } else {
        archive_write_set_format_pax_restricted(a);
    }

    archive_write_open_filename(a, archive_path.c_str());

    for (const auto& path : source_paths) {
        std::string file_path = path.get<std::string>();

        if (!fs::exists(file_path)) continue;

        struct archive_entry* entry = archive_entry_new();
        archive_entry_set_pathname(entry, file_path.c_str());
        archive_entry_set_size(entry, fs::file_size(file_path));
        archive_entry_set_filetype(entry, AE_IFREG);
        archive_entry_set_perm(entry, 0644);

        archive_write_header(a, entry);

        std::ifstream file(file_path, std::ios::binary);
        char buffer[8192];
        while (file.read(buffer, sizeof(buffer)) || file.gcount() > 0) {
            archive_write_data(a, buffer, file.gcount());
        }

        archive_entry_free(entry);
    }

    archive_write_close(a);
    archive_write_free(a);

    return ToolResult::success_result({
        {"archive_path", archive_path},
        {"files", source_paths.size()}
    });
#endif
}

std::string ExtractArchiveTool::name() const { return "extract_archive"; }
std::string ExtractArchiveTool::description() const { return "解压归档文件"; }
std::string ExtractArchiveTool::category() const { return "filesystem"; }

ToolSchema ExtractArchiveTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"archive_path", {{"type", "string"}}},
            {"dest_path", {{"type", "string"}}}
        }},
        {"required", json::array({"archive_path", "dest_path"})}
    };
    return schema;
}

ToolResult ExtractArchiveTool::execute(const json& params) {
    std::string archive_path = params["archive_path"];
    std::string dest_path = params["dest_path"];

#ifdef _WIN32
    return ToolResult::error_result("NOT_IMPLEMENTED", "Windows 解压功能需要第三方库");
#else
    struct archive* a = archive_read_new();
    archive_read_support_format_all(a);
    archive_read_support_filter_all(a);

    if (archive_read_open_filename(a, archive_path.c_str(), 10240) != ARCHIVE_OK) {
        archive_read_free(a);
        return ToolResult::error_result("OPEN_ERROR", "无法打开归档文件");
    }

    struct archive_entry* entry;
    int count = 0;

    while (archive_read_next_header(a, &entry) == ARCHIVE_OK) {
        std::string path = dest_path + "/" + archive_entry_pathname(entry);

        fs::create_directories(fs::path(path).parent_path());

        std::ofstream file(path, std::ios::binary);
        const void* buff;
        size_t size;
        int64_t offset;

        while (archive_read_data_block(a, &buff, &size, &offset) == ARCHIVE_OK) {
            file.write((const char*)buff, size);
        }

        count++;
    }

    archive_read_close(a);
    archive_read_free(a);

    return ToolResult::success_result({
        {"archive_path", archive_path},
        {"dest_path", dest_path},
        {"files", count}
    });
#endif
}

} // namespace toolchains
