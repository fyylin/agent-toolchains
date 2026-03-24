#include "tools/memory/kv_store_tool.hpp"
#include <filesystem>
#include <fstream>

namespace toolchains {

std::map<std::string, std::map<std::string, std::string>> KvStoreTool::namespaces_;
std::mutex KvStoreTool::mutex_;

namespace {

std::filesystem::path kv_store_file_path() {
    return ".kv_store.json";
}

void load_store(std::map<std::string, std::map<std::string, std::string>>& namespaces) {
    namespaces.clear();

    std::ifstream file(kv_store_file_path(), std::ios::binary);
    if (!file) {
        return;
    }

    try {
        json data;
        file >> data;
        if (!data.is_object()) {
            return;
        }

        for (auto ns_it = data.begin(); ns_it != data.end(); ++ns_it) {
            if (!ns_it.value().is_object()) {
                continue;
            }
            auto& ns = namespaces[ns_it.key()];
            for (auto kv_it = ns_it.value().begin(); kv_it != ns_it.value().end(); ++kv_it) {
                if (kv_it.value().is_string()) {
                    ns[kv_it.key()] = kv_it.value().get<std::string>();
                } else {
                    ns[kv_it.key()] = kv_it.value().dump();
                }
            }
        }
    } catch (...) {
        namespaces.clear();
    }
}

void save_store(const std::map<std::string, std::map<std::string, std::string>>& namespaces) {
    json data = json::object();
    for (const auto& [ns_name, kvs] : namespaces) {
        json ns = json::object();
        for (const auto& [key, value] : kvs) {
            ns[key] = value;
        }
        data[ns_name] = ns;
    }

    std::ofstream file(kv_store_file_path(), std::ios::binary);
    if (file) {
        file << data.dump(2);
    }
}

} // namespace

std::string KvStoreTool::name() const {
    return "kv_store";
}

std::string KvStoreTool::description() const {
    return "键值存储（命名空间隔离）";
}

std::string KvStoreTool::category() const {
    return "memory";
}

ToolSchema KvStoreTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"action", {{"type", "string"}, {"enum", json::array({"set", "get", "delete", "exists", "keys"})}}},
            {"namespace", {{"type", "string"}, {"default", "default"}}},
            {"key", {{"type", "string"}}},
            {"value", {{"type", "string"}}}
        }},
        {"required", json::array({"action"})}
    };
    return schema;
}

ToolResult KvStoreTool::execute(const json& params) {
    std::lock_guard<std::mutex> lock(mutex_);
    load_store(namespaces_);

    std::string action = params["action"];
    std::string ns = params.value("namespace", "default");

    try {
        if (action == "set") {
            std::string key = params["key"];
            std::string value = params["value"];
            namespaces_[ns][key] = value;
            save_store(namespaces_);
            return ToolResult::success_result({{"namespace", ns}, {"key", key}, {"stored", true}});
        }
        if (action == "get") {
            std::string key = params["key"];
            auto& store = namespaces_[ns];
            auto it = store.find(key);

            if (it == store.end()) {
                return ToolResult::error_result("KEY_NOT_FOUND", "键不存在");
            }

            return ToolResult::success_result({{"namespace", ns}, {"key", key}, {"value", it->second}});
        }
        if (action == "delete") {
            std::string key = params["key"];
            namespaces_[ns].erase(key);
            save_store(namespaces_);
            return ToolResult::success_result({{"namespace", ns}, {"key", key}, {"deleted", true}});
        }
        if (action == "exists") {
            std::string key = params["key"];
            bool exists = namespaces_[ns].count(key) > 0;
            return ToolResult::success_result({{"namespace", ns}, {"key", key}, {"exists", exists}});
        }
        if (action == "keys") {
            json keys = json::array();
            for (const auto& kv : namespaces_[ns]) {
                keys.push_back(kv.first);
            }
            return ToolResult::success_result({{"namespace", ns}, {"keys", keys}, {"count", keys.size()}});
        }

        return ToolResult::error_result("INVALID_ACTION", "无效操作");

    } catch (const std::exception& e) {
        return ToolResult::error_result("KV_ERROR", e.what());
    }
}

} // namespace toolchains
