#include "tools/code/parse_code_tool.hpp"
#include <fstream>
#include <regex>

namespace toolchains {

std::string ParseCodeTool::name() const {
    return "parse_code";
}

std::string ParseCodeTool::description() const {
    return "代码解析（简化版 AST）";
}

std::string ParseCodeTool::category() const {
    return "code";
}

ToolSchema ParseCodeTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"path", {{"type", "string"}}},
            {"language", {{"type", "string"}, {"enum", json::array({"cpp", "python", "javascript"})}, {"default", "cpp"}}}
        }},
        {"required", json::array({"path"})}
    };
    return schema;
}

ToolResult ParseCodeTool::execute(const json& params) {
    std::string path = params["path"];
    std::string language = params.value("language", "cpp");

    try {
        std::ifstream file(path);
        if (!file) {
            return ToolResult::error_result("FILE_NOT_FOUND", "文件不存在");
        }

        std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
        json result;

        if (language == "cpp") {
            std::regex func_regex(R"(([\w:]+)\s+([\w]+)\s*\([^)]*\))");
            std::regex class_regex(R"(class\s+([\w]+))");

            json functions = json::array();
            json classes = json::array();

            for (std::sregex_iterator it(content.begin(), content.end(), func_regex); it != std::sregex_iterator(); ++it) {
                functions.push_back((*it)[0].str());
            }

            for (std::sregex_iterator it(content.begin(), content.end(), class_regex); it != std::sregex_iterator(); ++it) {
                classes.push_back((*it)[1].str());
            }

            result = {{"functions", functions}, {"classes", classes}};
        }

        return ToolResult::success_result(result);

    } catch (const std::exception& e) {
        return ToolResult::error_result("PARSE_FAILED", e.what());
    }
}

} // namespace toolchains
