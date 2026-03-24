#include "tools/text/csv_tool.hpp"
#include <fstream>
#include <sstream>

namespace toolchains {

static std::vector<std::string> parse_csv_line(const std::string& line, char delimiter) {
    std::vector<std::string> fields;
    std::string field;
    bool in_quotes = false;

    for (size_t i = 0; i < line.length(); i++) {
        char c = line[i];

        if (c == '"') {
            if (in_quotes && i + 1 < line.length() && line[i + 1] == '"') {
                field += '"';
                i++;
            } else {
                in_quotes = !in_quotes;
            }
        } else if (c == delimiter && !in_quotes) {
            fields.push_back(field);
            field.clear();
        } else {
            field += c;
        }
    }
    fields.push_back(field);
    return fields;
}

std::string ReadCsvTool::name() const { return "read_csv"; }
std::string ReadCsvTool::description() const { return "读取 CSV 文件"; }
std::string ReadCsvTool::category() const { return "text"; }

ToolSchema ReadCsvTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"path", {{"type", "string"}}},
            {"delimiter", {{"type", "string"}, {"default", ","}}},
            {"has_header", {{"type", "boolean"}, {"default", true}}}
        }},
        {"required", json::array({"path"})}
    };
    return schema;
}

ToolResult ReadCsvTool::execute(const json& params) {
    std::string path = params["path"];
    std::string delimiter = params.value("delimiter", ",");
    bool has_header = params.value("has_header", true);

    if (delimiter.empty()) delimiter = ",";
    char delim = delimiter[0];

    std::ifstream file(path);
    if (!file) {
        return ToolResult::error_result("FILE_NOT_FOUND", "文件不存在");
    }

    json result = json::array();
    std::string line;
    std::vector<std::string> headers;

    if (has_header && std::getline(file, line)) {
        headers = parse_csv_line(line, delim);
    }

    while (std::getline(file, line)) {
        auto fields = parse_csv_line(line, delim);

        if (has_header && !headers.empty()) {
            json row = json::object();
            for (size_t i = 0; i < fields.size() && i < headers.size(); i++) {
                row[headers[i]] = fields[i];
            }
            result.push_back(row);
        } else {
            result.push_back(fields);
        }
    }

    return ToolResult::success_result({
        {"path", path},
        {"rows", result.size()},
        {"data", result}
    });
}

std::string WriteCsvTool::name() const { return "write_csv"; }
std::string WriteCsvTool::description() const { return "写入 CSV 文件"; }
std::string WriteCsvTool::category() const { return "text"; }

ToolSchema WriteCsvTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"path", {{"type", "string"}}},
            {"data", {{"type", "array"}}},
            {"delimiter", {{"type", "string"}, {"default", ","}}}
        }},
        {"required", json::array({"path", "data"})}
    };
    return schema;
}

ToolResult WriteCsvTool::execute(const json& params) {
    std::string path = params["path"];
    json data = params["data"];
    std::string delimiter = params.value("delimiter", ",");

    if (delimiter.empty()) delimiter = ",";

    std::ofstream file(path);
    if (!file) {
        return ToolResult::error_result("FILE_ERROR", "无法创建文件");
    }

    for (const auto& row : data) {
        if (row.is_array()) {
            for (size_t i = 0; i < row.size(); i++) {
                if (i > 0) file << delimiter;
                std::string val = row[i].is_string() ? row[i].get<std::string>() : row[i].dump();
                if (val.find(delimiter) != std::string::npos || val.find('"') != std::string::npos) {
                    file << '"';
                    for (char c : val) {
                        if (c == '"') file << "\"\"";
                        else file << c;
                    }
                    file << '"';
                } else {
                    file << val;
                }
            }
            file << "\n";
        }
    }

    return ToolResult::success_result({
        {"path", path},
        {"rows", data.size()}
    });
}

} // namespace toolchains
