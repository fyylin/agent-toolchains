#include "tools/text/regex_tool.hpp"
#include <regex>

namespace toolchains {

std::string RegexReplaceTool::name() const { return "regex_replace"; }
std::string RegexReplaceTool::description() const { return "正则表达式替换"; }
std::string RegexReplaceTool::category() const { return "text"; }

ToolSchema RegexReplaceTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"text", {{"type", "string"}}},
            {"pattern", {{"type", "string"}}},
            {"replacement", {{"type", "string"}}},
            {"global", {{"type", "boolean"}, {"default", true}}},
            {"case_insensitive", {{"type", "boolean"}, {"default", false}}}
        }},
        {"required", json::array({"text", "pattern", "replacement"})}
    };
    return schema;
}

ToolResult RegexReplaceTool::execute(const json& params) {
    std::string text = params["text"];
    std::string pattern = params["pattern"];
    std::string replacement = params["replacement"];
    bool global = params.value("global", true);
    bool case_insensitive = params.value("case_insensitive", false);

    try {
        std::regex::flag_type flags = std::regex::ECMAScript;
        if (case_insensitive) flags |= std::regex::icase;

        std::regex re(pattern, flags);
        std::string result;

        if (global) {
            result = std::regex_replace(text, re, replacement);
        } else {
            result = std::regex_replace(text, re, replacement, std::regex_constants::format_first_only);
        }

        return ToolResult::success_result({{"result", result}});
    } catch (const std::regex_error& e) {
        return ToolResult::error_result("REGEX_ERROR", e.what());
    }
}

ToolSchema RegexMatchTool::schema() const {
    return {{{{"type", "object"}, {"properties", {{{"text", {{"type", "string"}}}, {"pattern", {{"type", "string"}}}}}}, {"required", json::array({"text", "pattern"})}}}};
}

ToolResult RegexMatchTool::execute(const json& params) {
    std::string text = params["text"];
    std::string pattern = params["pattern"];

    try {
        std::regex re(pattern);
        json matches = json::array();
        auto begin = std::sregex_iterator(text.begin(), text.end(), re);
        auto end = std::sregex_iterator();

        for (auto it = begin; it != end; ++it) {
            json m = {{"match", it->str()}, {"position", it->position()}};
            json groups = json::array();
            for (size_t i = 1; i < it->size(); ++i) groups.push_back((*it)[i].str());
            if (!groups.empty()) m["groups"] = groups;
            matches.push_back(m);
        }

        return ToolResult::success_result({{"matches", matches}, {"count", matches.size()}});
    } catch (const std::regex_error& e) {
        return ToolResult::error_result("REGEX_ERROR", e.what());
    }
}

} // namespace toolchains
