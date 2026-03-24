#include "tools/multimodal/extract_pdf_text_tool.hpp"
#include "utils/shell_command.hpp"
#include "utils/shell_escape.hpp"

namespace toolchains {

std::string ExtractPdfTextTool::name() const {
    return "extract_pdf_text";
}

std::string ExtractPdfTextTool::description() const {
    return "Extract text from a PDF file";
}

std::string ExtractPdfTextTool::category() const {
    return "multimodal";
}

ToolSchema ExtractPdfTextTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"path", {{"type", "string"}}},
            {"pages", {{"type", "string"}, {"default", "all"}}}
        }},
        {"required", json::array({"path"})}
    };
    return schema;
}

ToolResult ExtractPdfTextTool::execute(const json& params) {
    std::string path = params["path"];
    std::string pages = params.value("pages", "all");

    try {
        std::string cmd = "pdftotext";
        if (pages != "all") {
            cmd += " -f " + shell_escape(pages) + " -l " + shell_escape(pages);
        }
        cmd += " " + shell_escape(path) + " -";

        shell_command::Result result = shell_command::run(cmd, true);
        if (!result.started) {
            return ToolResult::error_result("EXEC_FAILED", "failed to start pdftotext");
        }
        if (result.exit_code != 0) {
            return ToolResult::error_result("PDF_EXTRACT_FAILED", result.output.empty() ? "PDF text extraction failed" : result.output);
        }

        return ToolResult::success_result({
            {"text", result.output},
            {"length", result.output.length()}
        });

    } catch (const std::exception& e) {
        return ToolResult::error_result("PDF_EXTRACT_FAILED", e.what());
    }
}

} // namespace toolchains