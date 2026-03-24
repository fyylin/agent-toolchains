#include "tools/communication/calendar_tool.hpp"
#include <fstream>
#include <algorithm>

namespace toolchains {

std::string CalendarTool::name() const {
    return "calendar";
}

std::string CalendarTool::description() const {
    return "日历管理（本地 JSON 存储）";
}

std::string CalendarTool::category() const {
    return "communication";
}

ToolSchema CalendarTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"action", {{"type", "string"}, {"enum", json::array({"list", "create", "update", "delete"})}}},
            {"date", {{"type", "string"}}},
            {"title", {{"type", "string"}}},
            {"time", {{"type", "string"}}}
        }},
        {"required", json::array({"action"})}
    };
    return schema;
}

ToolResult CalendarTool::execute(const json& params) {
    std::string action = params["action"];
    std::string cal_file = "calendar.json";

    try {
        json events = json::array();
        std::ifstream ifs(cal_file, std::ios::binary);
        if (ifs.good()) {
            std::string content((std::istreambuf_iterator<char>(ifs)), std::istreambuf_iterator<char>());
            if (!content.empty()) {
                events = json::parse(content);
            }
        }

        if (action == "list") {
            std::string date = params.value("date", "");
            json filtered = json::array();
            for (auto& e : events) {
                if (date.empty() || e["date"] == date) {
                    filtered.push_back(e);
                }
            }
            return ToolResult::success_result({{"events", filtered}, {"count", filtered.size()}});
        }
        else if (action == "create") {
            std::string title = params["title"];
            std::string date = params.value("date", "");
            std::string time = params.value("time", "");
            json evt = {{"id", std::to_string(events.size() + 1)}, {"title", title}, {"date", date}, {"time", time}};
            events.push_back(evt);
            std::ofstream ofs(cal_file, std::ios::binary);
            ofs << events.dump(2);
            return ToolResult::success_result({{"event_id", evt["id"]}, {"created", true}});
        }
        else if (action == "delete") {
            std::string id = params.value("id", "");
            events.erase(std::remove_if(events.begin(), events.end(), [&](json& e) { return e["id"] == id; }), events.end());
            std::ofstream ofs(cal_file, std::ios::binary);
            ofs << events.dump(2);
            return ToolResult::success_result({{"deleted", true}});
        }
        return ToolResult::error_result("INVALID_ACTION", "支持: list, create, delete");
    } catch (const std::exception& e) {
        return ToolResult::error_result("CALENDAR_ERROR", e.what());
    }
}

} // namespace toolchains
