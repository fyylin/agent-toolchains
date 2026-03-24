#include "tools/multimodal/read_image_tool.hpp"
#include "utils/encoding.hpp"
#include <filesystem>
#include <fstream>

#ifdef _WIN32
#include <windows.h>
#endif

namespace toolchains {

std::string ReadImageTool::name() const {
    return "read_image";
}

std::string ReadImageTool::description() const {
    return "读取图像文件信息，返回 base64 编码供 LLM 直接识别";
}

std::string ReadImageTool::category() const {
    return "multimodal";
}

ToolSchema ReadImageTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"path", {{"type", "string"}}},
            {"return_base64", {{"type", "boolean"}, {"default", true}}},
            {"extract_metadata", {{"type", "boolean"}, {"default", true}}}
        }},
        {"required", json::array({"path"})}
    };
    return schema;
}

std::string ReadImageTool::encode_base64(const std::vector<uint8_t>& data) const {
    static const char* base64_chars =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
        "abcdefghijklmnopqrstuvwxyz"
        "0123456789+/";

    std::string result;
    result.reserve(((data.size() + 2) / 3) * 4);

    for (size_t i = 0; i < data.size(); i += 3) {
        uint32_t val = (data[i] << 16);
        if (i + 1 < data.size()) val |= (data[i + 1] << 8);
        if (i + 2 < data.size()) val |= data[i + 2];

        result += base64_chars[(val >> 18) & 0x3F];
        result += base64_chars[(val >> 12) & 0x3F];
        result += (i + 1 < data.size()) ? base64_chars[(val >> 6) & 0x3F] : '=';
        result += (i + 2 < data.size()) ? base64_chars[val & 0x3F] : '=';
    }

    return result;
}

std::string ReadImageTool::get_mime_type(const std::string& format) const {
    if (format == "png") return "image/png";
    if (format == "jpg" || format == "jpeg") return "image/jpeg";
    if (format == "gif") return "image/gif";
    if (format == "bmp") return "image/bmp";
    if (format == "webp") return "image/webp";
    return "image/unknown";
}

ToolResult ReadImageTool::execute(const json& params) {
    std::string path = params["path"];
    bool return_base64 = params.value("return_base64", true);

    try {
        std::filesystem::path file_path = encoding::utf8_to_path(path);
        if (!std::filesystem::exists(file_path)) {
            return ToolResult::error_result("IMAGE_NOT_FOUND", "图像文件不存在: " + path);
        }

        auto file_size = std::filesystem::file_size(file_path);

        std::ifstream file(file_path, std::ios::binary);

        if (!file) {
            return ToolResult::error_result("PERMISSION_DENIED", "无法打开文件");
        }

        std::vector<uint8_t> data((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
        file.close();

        std::string format = "unknown";
        if (data.size() >= 8) {
            if (data[0] == 0x89 && data[1] == 0x50 && data[2] == 0x4E && data[3] == 0x47) {
                format = "png";
            } else if (data[0] == 0xFF && data[1] == 0xD8 && data[2] == 0xFF) {
                format = "jpeg";
            } else if (data[0] == 0x47 && data[1] == 0x49 && data[2] == 0x46) {
                format = "gif";
            } else if (data[0] == 0x42 && data[1] == 0x4D) {
                format = "bmp";
            }
        }
        if (format == "unknown" && data.size() >= 12 && data[8] == 0x57 && data[9] == 0x45 && data[10] == 0x42 && data[11] == 0x50) {
            format = "webp";
        }

        if (format == "unknown") {
            return ToolResult::error_result("INVALID_IMAGE", "无效的图像格式");
        }

        json result = {
            {"format", format},
            {"size", static_cast<int>(file_size)},
            {"mime_type", get_mime_type(format)}
        };

        if (format == "png" && data.size() >= 24) {
            int width = (data[16] << 24) | (data[17] << 16) | (data[18] << 8) | data[19];
            int height = (data[20] << 24) | (data[21] << 16) | (data[22] << 8) | data[23];
            result["width"] = width;
            result["height"] = height;
        }

        if (return_base64) {
            result["base64"] = encode_base64(data);
        }

        return ToolResult::success_result(result);

    } catch (const std::exception& e) {
        return ToolResult::error_result("EXECUTION_FAILED", e.what());
    }
}

} // namespace toolchains
