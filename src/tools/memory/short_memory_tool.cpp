#include "tools/memory/short_memory_tool.hpp"
#include <filesystem>
#include <fstream>

namespace toolchains {

std::map<std::string, std::pair<json, std::chrono::system_clock::time_point>> ShortMemoryTool::memory_;
std::mutex ShortMemoryTool::mutex_;

namespace {

std::filesystem::path memory_file_path() {
    return ".short_memory.json";
}

int64_t to_epoch_seconds(const std::chrono::system_clock::time_point& tp) {
    return std::chrono::duration_cast<std::chrono::seconds>(tp.time_since_epoch()).count();
}

std::chrono::system_clock::time_point from_epoch_seconds(int64_t value) {
    return std::chrono::system_clock::time_point(std::chrono::seconds(value));
}

void load_memory(std::map<std::string, std::pair<json, std::chrono::system_clock::time_point>>& memory) {
    memory.clear();

    std::ifstream file(memory_file_path(), std::ios::binary);
    if (!file) {
        return;
    }

    try {
        json data;
        file >> data;
        if (!data.is_object()) {
            return;
        }

        auto now = std::chrono::system_clock::now();
        for (auto it = data.begin(); it != data.end(); ++it) {
            const json& item = it.value();
            if (!item.is_object() || !item.contains("value") || !item.contains("expires_at")) {
                continue;
            }

            auto expires_at = from_epoch_seconds(item["expires_at"].get<int64_t>());
            if (expires_at > now) {
                memory[it.key()] = {item["value"], expires_at};
            }
        }
    } catch (...) {
        memory.clear();
    }
}

void save_memory(const std::map<std::string, std::pair<json, std::chrono::system_clock::time_point>>& memory) {
    json data = json::object();
    for (const auto& [key, entry] : memory) {
        data[key] = {
            {"value", entry.first},
            {"expires_at", to_epoch_seconds(entry.second)}
        };
    }

    std::ofstream file(memory_file_path(), std::ios::binary);
    if (file) {
        file << data.dump(2);
    }
}

bool prune_expired(std::map<std::string, std::pair<json, std::chrono::system_clock::time_point>>& memory) {
    bool changed = false;
    auto now = std::chrono::system_clock::now();
    for (auto it = memory.begin(); it != memory.end();) {
        if (it->second.second <= now) {
            it = memory.erase(it);
            changed = true;
        } else {
            ++it;
        }
    }
    return changed;
}

} // namespace

std::string ShortMemoryTool::name() const {
    return "short_memory";
}

std::string ShortMemoryTool::description() const {
    return "短期记忆存储（任务上下文、中间结果）";
}

std::string ShortMemoryTool::category() const {
    return "memory";
}

ToolSchema ShortMemoryTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"action", {{"type", "string"}, {"enum", json::array({"set", "get", "delete", "list", "clear"})}}},
            {"key", {{"type", "string"}}},
            {"value", {{"type", "object"}}},
            {"ttl", {{"type", "integer"}, {"default", 3600}}}
        }},
        {"required", json::array({"action"})}
    };
    return schema;
}

ToolResult ShortMemoryTool::execute(const json& params) {
    std::lock_guard<std::mutex> lock(mutex_);
    load_memory(memory_);
    bool changed = prune_expired(memory_);

    std::string action = params["action"];

    try {
        if (action == "set") {
            std::string key = params["key"];
            json value = params["value"];
            int ttl = params.value("ttl", 3600);

            auto expire_time = std::chrono::system_clock::now() + std::chrono::seconds(ttl);
            memory_[key] = {value, expire_time};
            save_memory(memory_);

            return ToolResult::success_result({{"key", key}, {"stored", true}});
        }
        if (action == "get") {
            std::string key = params["key"];
            auto it = memory_.find(key);

            if (it == memory_.end()) {
                if (changed) {
                    save_memory(memory_);
                }
                return ToolResult::error_result("KEY_NOT_FOUND", "键不存在");
            }

            return ToolResult::success_result({{"key", key}, {"value", it->second.first}});
        }
        if (action == "delete") {
            std::string key = params["key"];
            memory_.erase(key);
            save_memory(memory_);
            return ToolResult::success_result({{"key", key}, {"deleted", true}});
        }
        if (action == "list") {
            json keys = json::array();
            for (const auto& [key, _] : memory_) {
                keys.push_back(key);
            }
            if (changed) {
                save_memory(memory_);
            }
            return ToolResult::success_result({{"keys", keys}, {"count", keys.size()}});
        }
        if (action == "clear") {
            memory_.clear();
            save_memory(memory_);
            return ToolResult::success_result({{"cleared", true}});
        }

        return ToolResult::error_result("INVALID_ACTION", "无效操作");

    } catch (const std::exception& e) {
        return ToolResult::error_result("MEMORY_ERROR", e.what());
    }
}

} // namespace toolchains
