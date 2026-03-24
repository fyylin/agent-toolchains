#include "tools/multimodal/transcribe_audio_tool.hpp"
#include "utils/shell_command.hpp"
#include "utils/shell_escape.hpp"
#include <filesystem>

namespace toolchains {

std::string TranscribeAudioTool::name() const {
    return "transcribe_audio";
}

std::string TranscribeAudioTool::description() const {
    return "Transcribe audio with Whisper";
}

std::string TranscribeAudioTool::category() const {
    return "multimodal";
}

ToolSchema TranscribeAudioTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"audio_path", {{"type", "string"}}},
            {"model", {{"type", "string"}, {"default", "base"}}}
        }},
        {"required", json::array({"audio_path"})}
    };
    return schema;
}

ToolResult TranscribeAudioTool::execute(const json& params) {
    std::string audio_path = params["audio_path"];
    std::string model = params.value("model", "base");

    try {
        if (!std::filesystem::exists(audio_path)) {
            return ToolResult::error_result("FILE_NOT_FOUND", "audio file does not exist");
        }

        std::string cmd = "whisper " + shell_escape(audio_path) + " --model " + shell_escape(model) + " --output_format txt";
        shell_command::Result result = shell_command::run(cmd, true);
        if (!result.started) {
            return ToolResult::error_result("EXEC_FAILED", "failed to start Whisper");
        }
        if (result.exit_code != 0) {
            return ToolResult::error_result("TRANSCRIBE_FAILED", result.output.empty() ? "audio transcription failed" : result.output);
        }

        return ToolResult::success_result({
            {"text", result.output},
            {"audio_path", audio_path}
        });

    } catch (const std::exception& e) {
        return ToolResult::error_result("TRANSCRIBE_FAILED", e.what());
    }
}

} // namespace toolchains