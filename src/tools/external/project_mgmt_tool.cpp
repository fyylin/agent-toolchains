#include "tools/external/project_mgmt_tool.hpp"
#include <fstream>
#include <algorithm>

namespace toolchains {

std::string ProjectMgmtTool::name() const {
    return "project_mgmt";
}

std::string ProjectMgmtTool::description() const {
    return "项目管理（本地 JSON 存储 issues）";
}

std::string ProjectMgmtTool::category() const {
    return "external";
}

ToolSchema ProjectMgmtTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"action", {{"type", "string"}, {"enum", json::array({"search", "create", "update", "comment"})}}},
            {"query", {{"type", "string"}}},
            {"title", {{"type", "string"}}},
            {"description", {{"type", "string"}}},
            {"status", {{"type", "string"}}}
        }},
        {"required", json::array({"action"})}
    };
    return schema;
}

ToolResult ProjectMgmtTool::execute(const json& params) {
    std::string action = params["action"];
    std::string issues_file = "issues.json";

    try {
        json issues = json::array();
        std::ifstream ifs(issues_file, std::ios::binary);
        if (ifs.good()) {
            std::string content((std::istreambuf_iterator<char>(ifs)), std::istreambuf_iterator<char>());
            if (!content.empty()) {
                issues = json::parse(content);
            }
        }

        if (action == "search") {
            std::string query = params.value("query", "");
            json results = json::array();
            for (auto& issue : issues) {
                if (query.empty() || issue["title"].get<std::string>().find(query) != std::string::npos) {
                    results.push_back(issue);
                }
            }
            return ToolResult::success_result({{"issues", results}, {"count", results.size()}});
        }
        else if (action == "create") {
            std::string title = params["title"];
            std::string desc = params.value("description", "");
            json issue = {{"id", "ISSUE-" + std::to_string(issues.size() + 1)}, {"title", title}, {"description", desc}, {"status", "open"}};
            issues.push_back(issue);
            std::ofstream ofs(issues_file, std::ios::binary);
            ofs << issues.dump(2);
            return ToolResult::success_result({{"issue_id", issue["id"]}, {"created", true}});
        }
        return ToolResult::error_result("INVALID_ACTION", "支持: search, create");
    } catch (const std::exception& e) {
        return ToolResult::error_result("PROJECT_MGMT_ERROR", e.what());
    }
}

} // namespace toolchains
