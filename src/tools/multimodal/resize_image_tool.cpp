#include "tools/multimodal/resize_image_tool.hpp"
#include "utils/shell_command.hpp"
#include "utils/shell_escape.hpp"
#include <filesystem>

namespace toolchains {

std::string ResizeImageTool::name() const {
    return "resize_image";
}

std::string ResizeImageTool::description() const {
    return "Resize, crop, or convert images through ImageMagick";
}

std::string ResizeImageTool::category() const {
    return "multimodal";
}

ToolSchema ResizeImageTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"input", {{"type", "string"}}},
            {"output", {{"type", "string"}}},
            {"width", {{"type", "integer"}}},
            {"height", {{"type", "integer"}}},
            {"operation", {{"type", "string"}, {"enum", json::array({"resize", "crop", "convert"})}, {"default", "resize"}}}
        }},
        {"required", json::array({"input", "output"})}
    };
    return schema;
}

ToolResult ResizeImageTool::execute(const json& params) {
    std::string input = params["input"];
    std::string output = params["output"];
    int width = params.value("width", 0);
    int height = params.value("height", 0);
    std::string operation = params.value("operation", "resize");

    try {
        if (!std::filesystem::exists(input)) {
            return ToolResult::error_result("FILE_NOT_FOUND", "input image does not exist");
        }

        std::string cmd = "magick " + shell_escape(input);
        if (operation == "resize") {
            if (width <= 0 && height <= 0) {
                return ToolResult::error_result("INVALID_PARAMS", "resize requires width and/or height");
            }
            cmd += " -resize ";
            if (width > 0 && height > 0) {
                cmd += std::to_string(width) + "x" + std::to_string(height);
            } else if (width > 0) {
                cmd += std::to_string(width);
            } else {
                cmd += "x" + std::to_string(height);
            }
        } else if (operation == "crop") {
            if (width <= 0 || height <= 0) {
                return ToolResult::error_result("INVALID_PARAMS", "crop requires both width and height");
            }
            cmd += " -crop " + std::to_string(width) + "x" + std::to_string(height) + "+0+0";
        }

        cmd += " " + shell_escape(output);
        shell_command::Result result = shell_command::run(cmd, true);
        if (!result.started) {
            return ToolResult::error_result("IMAGE_PROCESS_FAILED", "failed to start image processing command");
        }
        if (result.exit_code != 0) {
            return ToolResult::error_result("IMAGE_PROCESS_FAILED", result.output.empty() ? "image processing failed" : result.output);
        }

        return ToolResult::success_result({
            {"input", input}, {"output", output}, {"operation", operation}, {"width", width}, {"height", height}});

    } catch (const std::exception& e) {
        return ToolResult::error_result("IMAGE_PROCESS_FAILED", e.what());
    }
}

} // namespace toolchains