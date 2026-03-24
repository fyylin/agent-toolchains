#pragma once

#include "core/tool_interface.hpp"
#include "core/tool_registry.hpp"
#include <chrono>
#include <map>
#include <mutex>

namespace toolchains {

class StatsTracker {
public:
    static StatsTracker& instance() {
        static StatsTracker tracker;
        return tracker;
    }

    void record_execution(const std::string& tool_name, bool success, int64_t duration_ms) {
        std::lock_guard<std::mutex> lock(mutex_);
        auto& stats = stats_[tool_name];
        stats.total_calls++;
        if (success) {
            stats.success_calls++;
        } else {
            stats.failed_calls++;
        }
        stats.total_duration_ms += duration_ms;
    }

    json get_stats(const std::string& tool_name = "") const {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!tool_name.empty()) {
            auto it = stats_.find(tool_name);
            if (it == stats_.end()) {
                return json::object();
            }
            return format_stats(tool_name, it->second);
        }

        json all_stats = json::array();
        for (const auto& [name, stat] : stats_) {
            all_stats.push_back(format_stats(name, stat));
        }
        return all_stats;
    }

private:
    struct ToolStats {
        int64_t total_calls = 0;
        int64_t success_calls = 0;
        int64_t failed_calls = 0;
        int64_t total_duration_ms = 0;
    };

    json format_stats(const std::string& name, const ToolStats& stats) const {
        return {
            {"tool", name},
            {"total_calls", stats.total_calls},
            {"success_calls", stats.success_calls},
            {"failed_calls", stats.failed_calls},
            {"avg_duration_ms", stats.total_calls > 0 ? stats.total_duration_ms / stats.total_calls : 0}
        };
    }

    mutable std::mutex mutex_;
    std::map<std::string, ToolStats> stats_;
};

class StatsTool : public ITool {
public:
    std::string name() const override { return "tool_stats"; }
    std::string description() const override { return "查看工具调用统计"; }
    std::string category() const override { return "meta"; }

    ToolSchema schema() const override {
        ToolSchema schema;
        schema.parameters = {
            {"type", "object"},
            {"properties", {
                {"tool", {{"type", "string"}, {"description", "工具名，留空表示全部"}, {"default", ""}}}
            }}
        };
        return schema;
    }

    ToolResult execute(const json& params) override {
        std::string tool_name = params.value("tool", "");
        auto stats = StatsTracker::instance().get_stats(tool_name);
        return ToolResult::success_result({{"stats", stats}});
    }
};

} // namespace toolchains

namespace toolchains {
void record_tool_stats(const std::string& tool_name, bool success, int64_t duration_ms);
}
