#include "tools/multimodal/extract_video_frames_tool.hpp"
#include "utils/shell_command.hpp"
#include "utils/shell_escape.hpp"

#include <filesystem>
#include <string>

namespace toolchains {

std::string ExtractVideoFramesTool::name() const {
    return "extract_video_frames";
}

std::string ExtractVideoFramesTool::description() const {
    return "Extract frames from a video with ffmpeg";
}

std::string ExtractVideoFramesTool::category() const {
    return "multimodal";
}

ToolSchema ExtractVideoFramesTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"video", {{"type", "string"}}},
            {"output_dir", {{"type", "string"}}},
            {"fps", {{"type", "number"}, {"default", 1}}}
        }},
        {"required", json::array({"video", "output_dir"})}
    };
    return schema;
}

ToolResult ExtractVideoFramesTool::execute(const json& params) {
    std::string video = params["video"];
    std::string output_dir = params["output_dir"];
    double fps = params.value("fps", 1.0);

    try {
        if (!std::filesystem::exists(video)) {
            return ToolResult::error_result("FILE_NOT_FOUND", "video file does not exist");
        }
        if (fps <= 0.0) {
            return ToolResult::error_result("INVALID_PARAMS", "fps must be greater than 0");
        }

        std::filesystem::create_directories(output_dir);

        std::string output_pattern = (std::filesystem::path(output_dir) / "frame_%04d.png").string();
        std::string cmd = "ffmpeg -y -i " + shell_escape(video) +
                          " -vf fps=" + std::to_string(fps) + " " +
                          shell_escape(output_pattern);
        shell_command::Result result = shell_command::run(cmd, true);
        if (!result.started) {
            return ToolResult::error_result("EXTRACT_FAILED", "failed to start ffmpeg");
        }
        if (result.exit_code != 0) {
            return ToolResult::error_result("EXTRACT_FAILED", result.output.empty() ? "ffmpeg frame extraction failed" : result.output);
        }

        size_t frame_count = 0;
        for (const auto& entry : std::filesystem::directory_iterator(output_dir)) {
            if (entry.is_regular_file()) {
                ++frame_count;
            }
        }

        return ToolResult::success_result({
            {"output_dir", output_dir},
            {"fps", fps},
            {"frame_count", frame_count}
        });

    } catch (const std::exception& e) {
        return ToolResult::error_result("EXTRACT_FAILED", e.what());
    }
}

} // namespace toolchains