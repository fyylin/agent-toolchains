#include "tools/meta/stats_tool.hpp"

namespace toolchains {

void record_tool_stats(const std::string& tool_name, bool success, int64_t duration_ms) {
    StatsTracker::instance().record_execution(tool_name, success, duration_ms);
}

} // namespace toolchains
