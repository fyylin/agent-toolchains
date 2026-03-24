#include "tools/text/diff_tool.hpp"
#include <sstream>
#include <vector>
#include <algorithm>

namespace toolchains {

std::string TextDiffTool::name() const { return "text_diff"; }
std::string TextDiffTool::description() const { return "文本差异对比"; }
std::string TextDiffTool::category() const { return "text"; }

ToolSchema TextDiffTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"text1", {{"type", "string"}}},
            {"text2", {{"type", "string"}}},
            {"context_lines", {{"type", "integer"}, {"default", 3}}}
        }},
        {"required", json::array({"text1", "text2"})}
    };
    return schema;
}

ToolResult TextDiffTool::execute(const json& params) {
    std::string text1 = params["text1"];
    std::string text2 = params["text2"];
    int context = params.value("context_lines", 3);

    auto split_lines = [](const std::string& text) {
        std::vector<std::string> lines;
        std::istringstream stream(text);
        std::string line;
        while (std::getline(stream, line)) {
            lines.push_back(line);
        }
        return lines;
    };

    auto lines1 = split_lines(text1);
    auto lines2 = split_lines(text2);

    std::ostringstream diff;
    diff << "--- text1\n+++ text2\n";

    size_t i = 0, j = 0;
    while (i < lines1.size() || j < lines2.size()) {
        if (i < lines1.size() && j < lines2.size() && lines1[i] == lines2[j]) {
            i++; j++;
        } else {
            diff << "@@ -" << (i+1) << " +" << (j+1) << " @@\n";
            while (i < lines1.size() && (j >= lines2.size() || lines1[i] != lines2[j])) {
                diff << "- " << lines1[i++] << "\n";
            }
            while (j < lines2.size() && (i >= lines1.size() || lines1[i] != lines2[j])) {
                diff << "+ " << lines2[j++] << "\n";
            }
        }
    }

    return ToolResult::success_result({{"diff", diff.str()}});
}

} // namespace toolchains
