#include "tools/data/rag_retrieve_tool.hpp"
#include <fstream>
#include <sstream>
#include <algorithm>

namespace toolchains {

std::string RagRetrieveTool::name() const {
    return "rag_retrieve";
}

std::string RagRetrieveTool::description() const {
    return "RAG 文档检索（简化版）";
}

std::string RagRetrieveTool::category() const {
    return "data";
}

ToolSchema RagRetrieveTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"query", {{"type", "string"}}},
            {"docs_path", {{"type", "string"}}},
            {"top_k", {{"type", "integer"}, {"default", 3}}}
        }},
        {"required", json::array({"query", "docs_path"})}
    };
    return schema;
}

ToolResult RagRetrieveTool::execute(const json& params) {
    std::string query = params["query"];
    std::string docs_path = params["docs_path"];
    int top_k = params.value("top_k", 3);

    try {
        std::ifstream file(docs_path);
        if (!file) {
            return ToolResult::error_result("FILE_NOT_FOUND", "文档不存在");
        }

        std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());

        // 简化检索：按行分割并查找包含查询词的行
        std::istringstream stream(content);
        std::string line;
        json results = json::array();
        int count = 0;

        while (std::getline(stream, line) && count < top_k) {
            if (line.find(query) != std::string::npos) {
                results.push_back({{"text", line}, {"score", 1.0}});
                count++;
            }
        }

        return ToolResult::success_result({
            {"results", results},
            {"query", query},
            {"count", count}
        });

    } catch (const std::exception& e) {
        return ToolResult::error_result("RETRIEVE_FAILED", e.what());
    }
}

} // namespace toolchains
