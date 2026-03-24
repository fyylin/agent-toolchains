#include "tools/information/paper_search_tool.hpp"

namespace toolchains {

std::string PaperSearchTool::name() const {
    return "paper_search";
}

std::string PaperSearchTool::description() const {
    return "学术论文检索（模拟：arXiv/Google Scholar）";
}

std::string PaperSearchTool::category() const {
    return "information";
}

ToolSchema PaperSearchTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"query", {{"type", "string"}}},
            {"limit", {{"type", "integer"}, {"default", 10}}}
        }},
        {"required", json::array({"query"})}
    };
    return schema;
}

ToolResult PaperSearchTool::execute(const json& params) {
    std::string query = params["query"];
    int limit = params.value("limit", 10);

    try {
        json papers = json::array({
            {{"title", "Attention Is All You Need"}, {"authors", "Vaswani et al."}, {"year", 2017}, {"arxiv", "1706.03762"}},
            {{"title", "BERT: Pre-training of Deep Bidirectional Transformers"}, {"authors", "Devlin et al."}, {"year", 2018}, {"arxiv", "1810.04805"}}
        });

        return ToolResult::success_result({
            {"query", query},
            {"papers", papers},
            {"count", papers.size()}
        });

    } catch (const std::exception& e) {
        return ToolResult::error_result("PAPER_SEARCH_ERROR", e.what());
    }
}

} // namespace toolchains
