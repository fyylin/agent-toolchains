#include "tools/security/permission_ctrl_tool.hpp"

namespace toolchains {

std::map<std::string, std::set<std::string>> PermissionCtrlTool::role_permissions_ = {
    {"admin", {"*"}},
    {"user", {"read_file", "write_file", "list_dir", "execute_shell"}},
    {"readonly", {"read_file", "list_dir", "get_sysinfo"}}
};

std::string PermissionCtrlTool::name() const {
    return "permission_ctrl";
}

std::string PermissionCtrlTool::description() const {
    return "权限控制（基于角色的访问控制）";
}

std::string PermissionCtrlTool::category() const {
    return "security";
}

ToolSchema PermissionCtrlTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"action", {{"type", "string"}, {"enum", json::array({"check", "grant", "revoke", "list"})}}},
            {"role", {{"type", "string"}}},
            {"tool", {{"type", "string"}}}
        }},
        {"required", json::array({"action", "role"})}
    };
    return schema;
}

ToolResult PermissionCtrlTool::execute(const json& params) {
    std::string action = params["action"];
    std::string role = params["role"];

    try {
        if (action == "check") {
            std::string tool = params["tool"];
            auto it = role_permissions_.find(role);

            if (it == role_permissions_.end()) {
                return ToolResult::success_result({{"allowed", false}, {"reason", "角色不存在"}});
            }

            bool allowed = it->second.count("*") > 0 || it->second.count(tool) > 0;
            return ToolResult::success_result({{"role", role}, {"tool", tool}, {"allowed", allowed}});
        }
        else if (action == "grant") {
            std::string tool = params["tool"];
            role_permissions_[role].insert(tool);
            return ToolResult::success_result({{"role", role}, {"tool", tool}, {"granted", true}});
        }
        else if (action == "revoke") {
            std::string tool = params["tool"];
            role_permissions_[role].erase(tool);
            return ToolResult::success_result({{"role", role}, {"tool", tool}, {"revoked", true}});
        }
        else if (action == "list") {
            auto it = role_permissions_.find(role);
            json tools = json::array();

            if (it != role_permissions_.end()) {
                for (const auto& tool : it->second) {
                    tools.push_back(tool);
                }
            }

            return ToolResult::success_result({{"role", role}, {"tools", tools}, {"count", tools.size()}});
        }

        return ToolResult::error_result("INVALID_ACTION", "无效操作");

    } catch (const std::exception& e) {
        return ToolResult::error_result("PERMISSION_ERROR", e.what());
    }
}

} // namespace toolchains
