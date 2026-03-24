#include "tools/text/xml_tool.hpp"
#include <fstream>
#include <sstream>

namespace toolchains {

static json parse_xml_simple(const std::string& content) {
    json result = json::object();
    size_t pos = 0;

    while (pos < content.length()) {
        size_t tag_start = content.find('<', pos);
        if (tag_start == std::string::npos) break;

        size_t tag_end = content.find('>', tag_start);
        if (tag_end == std::string::npos) break;

        std::string tag = content.substr(tag_start + 1, tag_end - tag_start - 1);
        if (tag[0] == '/' || tag[0] == '?' || tag[0] == '!') {
            pos = tag_end + 1;
            continue;
        }

        size_t space = tag.find(' ');
        std::string tag_name = (space != std::string::npos) ? tag.substr(0, space) : tag;

        size_t close_start = content.find("</" + tag_name, tag_end);
        if (close_start == std::string::npos) {
            pos = tag_end + 1;
            continue;
        }

        std::string value = content.substr(tag_end + 1, close_start - tag_end - 1);
        result[tag_name] = value;

        pos = content.find('>', close_start) + 1;
    }

    return result;
}

std::string ReadXmlTool::name() const { return "read_xml"; }
std::string ReadXmlTool::description() const { return "读取 XML 文件"; }
std::string ReadXmlTool::category() const { return "text"; }

ToolSchema ReadXmlTool::schema() const {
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

ToolResult ReadXmlTool::execute(const json& params) {
    std::string path = params["path"];

    std::ifstream file(path);
    if (!file) {
        return ToolResult::error_result("FILE_NOT_FOUND", "文件不存在");
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string content = buffer.str();

    json data = parse_xml_simple(content);

    return ToolResult::success_result({
        {"path", path},
        {"data", data}
    });
}

std::string WriteXmlTool::name() const { return "write_xml"; }
std::string WriteXmlTool::description() const { return "写入 XML 文件"; }
std::string WriteXmlTool::category() const { return "text"; }

ToolSchema WriteXmlTool::schema() const {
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

ToolResult WriteXmlTool::execute(const json& params) {
    std::string path = params["path"];
    json data = params["data"];

    std::ofstream file(path);
    if (!file) {
        return ToolResult::error_result("FILE_ERROR", "无法创建文件");
    }

    file << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<root>\n";

    for (auto it = data.begin(); it != data.end(); ++it) {
        file << "  <" << it.key() << ">";
        if (it.value().is_string()) {
            file << it.value().get<std::string>();
        } else {
            file << it.value().dump();
        }
        file << "</" << it.key() << ">\n";
    }

    file << "</root>\n";

    return ToolResult::success_result({
        {"path", path}
    });
}

} // namespace toolchains
