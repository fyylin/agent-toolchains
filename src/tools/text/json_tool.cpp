#include "tools/text/json_tool.hpp"
#include <fstream>
#include <sstream>

namespace toolchains {

static json query_json_path(const json& data, const std::string& path) {
    if (path.empty() || path == "$") return data;

    json current = data;
    std::string p = path;
    if (p[0] == '$') p = p.substr(1);
    if (!p.empty() && p[0] == '.') p = p.substr(1);

    size_t pos = 0;
    while (pos < p.length()) {
        if (p[pos] == '.') {
            pos++;
            continue;
        }

        size_t next = p.find_first_of(".[", pos);
        if (next == std::string::npos) next = p.length();

        std::string key = p.substr(pos, next - pos);
        if (!key.empty()) {
            if (current.is_object() && current.find(key) != current.end()) {
                current = current[key];
            } else {
                return json();
            }
        }

        if (next < p.length() && p[next] == '[') {
            size_t close = p.find(']', next);
            if (close == std::string::npos) break;

            std::string index_str = p.substr(next + 1, close - next - 1);
            try {
                int index = std::stoi(index_str);
                if (current.is_array() && index >= 0 && index < (int)current.size()) {
                    current = current[index];
                } else {
                    return json();
                }
            } catch (...) {
                return json();
            }
            next = close + 1;
        }

        pos = next;
    }

    return current;
}

static void set_json_path(json& data, const std::string& path, const json& value) {
    if (path.empty() || path == "$") {
        data = value;
        return;
    }

    std::string p = path;
    if (p[0] == '$') p = p.substr(1);
    if (!p.empty() && p[0] == '.') p = p.substr(1);

    json* current = &data;
    size_t pos = 0;

    while (pos < p.length()) {
        if (p[pos] == '.') {
            pos++;
            continue;
        }

        size_t next = p.find_first_of(".[", pos);
        if (next == std::string::npos) next = p.length();

        std::string key = p.substr(pos, next - pos);

        if (next >= p.length()) {
            (*current)[key] = value;
            return;
        }

        if (!current->contains(key)) {
            (*current)[key] = json::object();
        }
        current = &(*current)[key];

        if (next < p.length() && p[next] == '[') {
            size_t close = p.find(']', next);
            if (close == std::string::npos) break;

            std::string index_str = p.substr(next + 1, close - next - 1);
            try {
                int index = std::stoi(index_str);
                if (index < 0) break;

                if (!current->is_array()) {
                    *current = json::array();
                }

                while ((int)current->size() <= index) {
                    current->push_back(json::object());
                }

                current = &(*current)[index];
            } catch (...) {
                break;
            }
            next = close + 1;
        }

        pos = next;
    }
}

std::string QueryJsonTool::name() const { return "query_json"; }
std::string QueryJsonTool::description() const { return "查询 JSON 文件"; }
std::string QueryJsonTool::category() const { return "text"; }

ToolSchema QueryJsonTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"path", {{"type", "string"}}},
            {"query", {{"type", "string"}, {"default", "$"}}}
        }},
        {"required", json::array({"path"})}
    };
    return schema;
}

ToolResult QueryJsonTool::execute(const json& params) {
    std::string path = params["path"];
    std::string query = params.value("query", "$");

    std::ifstream file(path);
    if (!file) {
        return ToolResult::error_result("FILE_NOT_FOUND", "文件不存在");
    }

    json data;
    try {
        file >> data;
    } catch (const std::exception& e) {
        return ToolResult::error_result("PARSE_ERROR", std::string("JSON 解析失败: ") + e.what());
    }

    json result = query_json_path(data, query);
    return ToolResult::success_result({
        {"path", path},
        {"query", query},
        {"result", result}
    });
}

std::string EditJsonTool::name() const { return "edit_json"; }
std::string EditJsonTool::description() const { return "编辑 JSON 文件"; }
std::string EditJsonTool::category() const { return "text"; }

ToolSchema EditJsonTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"path", {{"type", "string"}}},
            {"query", {{"type", "string"}}},
            {"value", {}}
        }},
        {"required", json::array({"path", "query", "value"})}
    };
    return schema;
}

ToolResult EditJsonTool::execute(const json& params) {
    std::string path = params["path"];
    std::string query = params["query"];
    json value = params["value"];

    std::ifstream file(path);
    if (!file) {
        return ToolResult::error_result("FILE_NOT_FOUND", "文件不存在");
    }

    json data;
    try {
        file >> data;
    } catch (const std::exception& e) {
        return ToolResult::error_result("PARSE_ERROR", std::string("JSON 解析失败: ") + e.what());
    }
    file.close();

    set_json_path(data, query, value);

    std::ofstream out(path);
    out << data.dump(2);

    return ToolResult::success_result({
        {"path", path},
        {"query", query},
        {"updated", true}
    });
}

std::string ValidateJsonTool::name() const { return "validate_json"; }
std::string ValidateJsonTool::description() const { return "验证 JSON 格式"; }
std::string ValidateJsonTool::category() const { return "text"; }

ToolSchema ValidateJsonTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"path", {{"type", "string"}}}
        }},
        {"required", json::array({"path"})}
    };
    return schema;
}

ToolResult ValidateJsonTool::execute(const json& params) {
    std::string path = params["path"];

    std::ifstream file(path);
    if (!file) {
        return ToolResult::error_result("FILE_NOT_FOUND", "文件不存在");
    }

    json data;
    try {
        file >> data;
        return ToolResult::success_result({
            {"path", path},
            {"valid", true},
            {"type", data.type_name()}
        });
    } catch (const std::exception& e) {
        return ToolResult::success_result({
            {"path", path},
            {"valid", false},
            {"error", e.what()}
        });
    }
}

} // namespace toolchains
