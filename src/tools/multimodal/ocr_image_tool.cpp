#include "tools/multimodal/ocr_image_tool.hpp"
#include "utils/shell_command.hpp"
#include "utils/shell_escape.hpp"

namespace toolchains {

std::string OcrImageTool::name() const {
    return "ocr_image";
}

std::string OcrImageTool::description() const {
    return "Run OCR on an image with Tesseract";
}

std::string OcrImageTool::category() const {
    return "multimodal";
}

ToolSchema OcrImageTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"path", {{"type", "string"}}},
            {"language", {{"type", "string"}, {"default", "eng"}}}
        }},
        {"required", json::array({"path"})}
    };
    return schema;
}

ToolResult OcrImageTool::execute(const json& params) {
    std::string path = params["path"];
    std::string language = params.value("language", "eng");

    try {
        std::string cmd = "tesseract " + shell_escape(path) + " stdout -l " + shell_escape(language);
        shell_command::Result result = shell_command::run(cmd, true);
        if (!result.started) {
            return ToolResult::error_result("EXEC_FAILED", "failed to start tesseract");
        }
        if (result.exit_code != 0) {
            return ToolResult::error_result("OCR_FAILED", result.output.empty() ? "OCR failed" : result.output);
        }

        return ToolResult::success_result({
            {"text", result.output},
            {"length", result.output.length()}
        });

    } catch (const std::exception& e) {
        return ToolResult::error_result("OCR_FAILED", e.what());
    }
}

} // namespace toolchains