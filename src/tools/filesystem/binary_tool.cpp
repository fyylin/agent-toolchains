#include "tools/filesystem/binary_tool.hpp"
#include "utils/encoding.hpp"
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace fs = std::filesystem;

namespace toolchains {

static std::string to_hex(const std::vector<uint8_t>& data, size_t offset = 0, size_t length = 0) {
    if (length == 0 || offset + length > data.size()) {
        length = offset < data.size() ? data.size() - offset : 0;
    }

    std::ostringstream oss;
    for (size_t i = offset; i < offset + length && i < data.size(); ++i) {
        oss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(data[i]);
    }
    return oss.str();
}

static bool decode_hex(const std::string& input, std::vector<uint8_t>& data, std::string& error) {
    auto hex_value = [](unsigned char c) -> int {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    };

    std::string filtered;
    filtered.reserve(input.size());
    for (unsigned char c : input) {
        if (!std::isspace(c)) {
            filtered.push_back(static_cast<char>(c));
        }
    }

    if (filtered.size() % 2 != 0) {
        error = "hex 数据长度必须是偶数";
        return false;
    }

    data.clear();
    data.reserve(filtered.size() / 2);
    for (size_t i = 0; i < filtered.size(); i += 2) {
        int high = hex_value(static_cast<unsigned char>(filtered[i]));
        int low = hex_value(static_cast<unsigned char>(filtered[i + 1]));
        if (high < 0 || low < 0) {
            error = "hex 数据包含非法字符";
            return false;
        }
        data.push_back(static_cast<uint8_t>((high << 4) | low));
    }
    return true;
}

static std::string encode_base64(const std::vector<uint8_t>& data) {
    static const char* table =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
        "abcdefghijklmnopqrstuvwxyz"
        "0123456789+/";

    std::string output;
    output.reserve(((data.size() + 2) / 3) * 4);

    for (size_t i = 0; i < data.size(); i += 3) {
        uint32_t chunk = static_cast<uint32_t>(data[i]) << 16;
        if (i + 1 < data.size()) {
            chunk |= static_cast<uint32_t>(data[i + 1]) << 8;
        }
        if (i + 2 < data.size()) {
            chunk |= static_cast<uint32_t>(data[i + 2]);
        }

        output.push_back(table[(chunk >> 18) & 0x3F]);
        output.push_back(table[(chunk >> 12) & 0x3F]);
        output.push_back(i + 1 < data.size() ? table[(chunk >> 6) & 0x3F] : '=');
        output.push_back(i + 2 < data.size() ? table[chunk & 0x3F] : '=');
    }

    return output;
}

static bool decode_base64(const std::string& input, std::vector<uint8_t>& data, std::string& error) {
    static std::vector<int> table = [] {
        std::vector<int> values(256, -1);
        const std::string alphabet =
            "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
            "abcdefghijklmnopqrstuvwxyz"
            "0123456789+/";
        for (size_t i = 0; i < alphabet.size(); ++i) {
            values[static_cast<unsigned char>(alphabet[i])] = static_cast<int>(i);
        }
        return values;
    }();

    data.clear();
    int value = 0;
    int bits = -8;

    for (unsigned char c : input) {
        if (std::isspace(c)) {
            continue;
        }
        if (c == '=') {
            break;
        }

        int decoded = table[c];
        if (decoded < 0) {
            error = "base64 数据包含非法字符";
            return false;
        }

        value = (value << 6) | decoded;
        bits += 6;
        if (bits >= 0) {
            data.push_back(static_cast<uint8_t>((value >> bits) & 0xFF));
            bits -= 8;
        }
    }

    return true;
}

std::string ReadBinaryTool::name() const { return "read_binary"; }
std::string ReadBinaryTool::description() const { return "读取二进制文件"; }
std::string ReadBinaryTool::category() const { return "filesystem"; }

ToolSchema ReadBinaryTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"path", {{"type", "string"}}},
            {"offset", {{"type", "integer"}, {"default", 0}}},
            {"length", {{"type", "integer"}, {"default", -1}}},
            {"format", {{"type", "string"}, {"enum", json::array({"hex", "base64"})}, {"default", "hex"}}}
        }},
        {"required", json::array({"path"})}
    };
    return schema;
}

ToolResult ReadBinaryTool::execute(const json& params) {
    std::string path = params["path"];
    int offset = params.value("offset", 0);
    int length = params.value("length", -1);
    std::string format = params.value("format", "hex");

    fs::path file_path = encoding::utf8_to_path(path);
    std::ifstream file(file_path, std::ios::binary);
    if (!file) {
        return ToolResult::error_result("FILE_NOT_FOUND", "文件不存在");
    }

    file.seekg(0, std::ios::end);
    size_t file_size = static_cast<size_t>(file.tellg());
    if (offset < 0 || static_cast<size_t>(offset) > file_size) {
        return ToolResult::error_result("INVALID_PARAMS", "offset 超出文件范围");
    }
    file.seekg(offset, std::ios::beg);

    size_t read_size = (length < 0)
        ? (file_size - static_cast<size_t>(offset))
        : std::min(static_cast<size_t>(length), file_size - static_cast<size_t>(offset));
    std::vector<uint8_t> data(read_size);
    if (read_size > 0) {
        file.read(reinterpret_cast<char*>(data.data()), static_cast<std::streamsize>(read_size));
        data.resize(static_cast<size_t>(file.gcount()));
    }

    std::string encoded;
    if (format == "hex") {
        encoded = to_hex(data);
    } else if (format == "base64") {
        encoded = encode_base64(data);
    } else {
        return ToolResult::error_result("INVALID_PARAMS", "不支持的 format: " + format);
    }

    return ToolResult::success_result({
        {"path", path},
        {"size", static_cast<int>(data.size())},
        {"offset", offset},
        {"data", encoded},
        {"format", format}
    });
}

std::string WriteBinaryTool::name() const { return "write_binary"; }
std::string WriteBinaryTool::description() const { return "写入二进制文件"; }
std::string WriteBinaryTool::category() const { return "filesystem"; }

ToolSchema WriteBinaryTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"path", {{"type", "string"}}},
            {"data", {{"type", "string"}}},
            {"format", {{"type", "string"}, {"enum", json::array({"hex", "base64"})}, {"default", "hex"}}},
            {"offset", {{"type", "integer"}, {"default", -1}}}
        }},
        {"required", json::array({"path", "data"})}
    };
    return schema;
}

ToolResult WriteBinaryTool::execute(const json& params) {
    std::string path = params["path"];
    std::string data_str = params["data"];
    std::string format = params.value("format", "hex");
    int offset = params.value("offset", -1);

    std::vector<uint8_t> data;
    std::string decode_error;
    if (format == "hex") {
        if (!decode_hex(data_str, data, decode_error)) {
            return ToolResult::error_result("INVALID_PARAMS", decode_error);
        }
    } else if (format == "base64") {
        if (!decode_base64(data_str, data, decode_error)) {
            return ToolResult::error_result("INVALID_PARAMS", decode_error);
        }
    } else {
        return ToolResult::error_result("INVALID_PARAMS", "不支持的 format: " + format);
    }

    fs::path file_path = encoding::utf8_to_path(path);
    if (file_path.has_parent_path()) {
        std::filesystem::create_directories(file_path.parent_path());
    }

    std::ios::openmode mode = std::ios::binary;
    if (offset >= 0) {
        mode |= std::ios::in | std::ios::out;
    } else {
        mode |= std::ios::out | std::ios::trunc;
    }

    std::fstream file(file_path, mode);
    if (!file) {
        if (offset >= 0 && !fs::exists(file_path)) {
            return ToolResult::error_result("FILE_NOT_FOUND", "文件不存在");
        }
        return ToolResult::error_result("PERMISSION_DENIED", "无法写入文件");
    }

    if (offset >= 0) {
        file.seekp(offset, std::ios::beg);
    }

    if (!data.empty()) {
        file.write(reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()));
    }
    file.flush();

    if (!file) {
        return ToolResult::error_result("EXECUTION_FAILED", "写入文件失败");
    }

    return ToolResult::success_result({
        {"path", path},
        {"bytes_written", static_cast<int>(data.size())},
        {"format", format}
    });
}

std::string HexDumpTool::name() const { return "hex_dump"; }
std::string HexDumpTool::description() const { return "十六进制查看文件"; }
std::string HexDumpTool::category() const { return "filesystem"; }

ToolSchema HexDumpTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"path", {{"type", "string"}}},
            {"offset", {{"type", "integer"}, {"default", 0}}},
            {"length", {{"type", "integer"}, {"default", 256}}}
        }},
        {"required", json::array({"path"})}
    };
    return schema;
}

ToolResult HexDumpTool::execute(const json& params) {
    std::string path = params["path"];
    int offset = params.value("offset", 0);
    int length = params.value("length", 256);

    fs::path file_path = encoding::utf8_to_path(path);
    std::ifstream file(file_path, std::ios::binary);
    if (!file) {
        return ToolResult::error_result("FILE_NOT_FOUND", "文件不存在");
    }

    file.seekg(offset);
    std::vector<uint8_t> data(length);
    file.read(reinterpret_cast<char*>(data.data()), length);
    size_t read_size = static_cast<size_t>(file.gcount());

    std::ostringstream oss;
    for (size_t i = 0; i < read_size; i += 16) {
        oss << std::hex << std::setw(8) << std::setfill('0') << (offset + i) << "  ";
        for (size_t j = 0; j < 16; ++j) {
            if (i + j < read_size) {
                oss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(data[i + j]) << " ";
            } else {
                oss << "   ";
            }
            if (j == 7) oss << " ";
        }
        oss << " |";
        for (size_t j = 0; j < 16 && i + j < read_size; ++j) {
            char c = static_cast<char>(data[i + j]);
            oss << (c >= 32 && c <= 126 ? c : '.');
        }
        oss << "|\n";
    }

    return ToolResult::success_result({
        {"path", path},
        {"offset", offset},
        {"size", static_cast<int>(read_size)},
        {"dump", oss.str()}
    });
}

std::string FileInfoTool::name() const { return "file_info"; }
std::string FileInfoTool::description() const { return "获取文件详细信息"; }
std::string FileInfoTool::category() const { return "filesystem"; }

ToolSchema FileInfoTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"path", {{"type", "string"}}}
        }},
        {"required", json::array({"path"})}
    };
    return schema;
}

ToolResult FileInfoTool::execute(const json& params) {
    std::string path = params["path"];
    fs::path file_path = encoding::utf8_to_path(path);

    if (!fs::exists(file_path)) {
        return ToolResult::error_result("FILE_NOT_FOUND", "文件不存在");
    }

    std::string type = fs::is_directory(file_path) ? "directory" :
                       (fs::is_regular_file(file_path) ? "file" : "other");

    uintmax_t size = 0;
    if (fs::is_regular_file(file_path)) {
        size = fs::file_size(file_path);
    }

    std::ifstream file(file_path, std::ios::binary);
    std::vector<uint8_t> header(16);
    if (file) {
        file.read(reinterpret_cast<char*>(header.data()), 16);
    }

    std::string format = "unknown";
    if (header.size() >= 4) {
        if (header[0] == 0xFF && header[1] == 0xD8) format = "jpeg";
        else if (header[0] == 0x89 && header[1] == 0x50 && header[2] == 0x4E && header[3] == 0x47) format = "png";
        else if (header[0] == 0x47 && header[1] == 0x49 && header[2] == 0x46) format = "gif";
        else if (header[0] == 0x25 && header[1] == 0x50 && header[2] == 0x44 && header[3] == 0x46) format = "pdf";
        else if (header[0] == 0x50 && header[1] == 0x4B) format = "zip";
        else if (header[0] == 0x7B || header[0] == 0x5B) format = "json";
    }

    return ToolResult::success_result({
        {"path", path},
        {"type", type},
        {"size", static_cast<int>(size)},
        {"format", format},
        {"header", to_hex(header, 0, 16)}
    });
}

} // namespace toolchains