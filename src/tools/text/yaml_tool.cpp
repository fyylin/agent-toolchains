#include "tools/text/yaml_tool.hpp"
#include <fstream>
#include <sstream>

namespace toolchains {

static json parse_yaml_value(const std::string& value) {
    if (value == "true") return true;
    if (value == "false") return false;
    if (value == "null" || value.empty()) return nullptr;

    try {
        if (value.find('.') != std::string::npos) {
            return std::stod(value);
        }
        return std::stoll(value);
    } catch (...) {
        return value;
    }
}

static json parse_yaml_simple(std::istream& stream) {
    json result = json::object();
    std::string line;

    while (std::getline(stream, line)) {
        if (line.empty() || line[0] == '#') continue;

        size_t colon = line.find(':');
        if (colon == std::string::npos) continue;

        std::string key = line.substr(0, colon);
        std::string value = line.substr(colon + 1);

        while (!key.empty() && (key.back() == ' ' || key.back() == '\t')) key.pop_back();
        while (!value.empty() && (value[0] == ' ' || value[0] == '\t')) value.erase(0, 1);

        result[key] = parse_yaml_value(value);
    }

    return result;
}

std::string ReadYamlTool::name() const { return "read_yaml"; }
std::string ReadYamlTool::description() const { return "读取 YAML 文件"; }
std::string ReadYamlTool::category() const { return "text"; }

ToolSchema ReadYamlTool::schema() const {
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

ToolResult ReadYamlTool::execute(const json& params) {
    std::string path = params["path"];

    std::ifstream file(path);
    if (!file) {
        return ToolResult::error_result("FILE_NOT_FOUND", "文件不存在");
    }

    json data = parse_yaml_simple(file);

    return ToolResult::success_result({
        {"path", path},
        {"data", data}
    });
}

std::string WriteYamlTool::name() const { return "write_yaml"; }
std::string WriteYamlTool::description() const { return "写入 YAML 文件"; }
std::string WriteYamlTool::category() const { return "text"; }

ToolSchema WriteYamlTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"path", {{"type", "string"}}},
            {"data", {{"type", "object"}}}
        }},
        {"required", json::array({"path", "data"})}
    };
    return schema;
}

ToolResult WriteYamlTool::execute(const json& params) {
    std::string path = params["path"];
    json data = params["data"];

    std::ofstream file(path);
    if (!file) {
        return ToolResult::error_result("FILE_ERROR", "无法创建文件");
    }

    for (auto it = data.begin(); it != data.end(); ++it) {
        file << it.key() << ": ";

        if (it.value().is_string()) {
            file << it.value().get<std::string>();
        } else {
            file << it.value().dump();
        }

        file << "\n";
    }

    return ToolResult::success_result({
        {"path", path}
    });
}

} // namespace toolchains
