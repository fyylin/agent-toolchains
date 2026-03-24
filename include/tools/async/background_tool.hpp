#pragma once

#include "core/tool_interface.hpp"
#include <map>
#include <mutex>
#include <vector>

namespace toolchains {

struct BackgroundTask {
    int id = 0;
    std::string command;
    std::string output_file;
    uint64_t pid = 0;
    bool running = false;
    bool completed = false;
    int exit_code = 0;
};

class BackgroundTaskManager {
public:
    static BackgroundTaskManager& instance();
    int start_task(const std::string& command);
    bool stop_task(int id);
    BackgroundTask* get_task(int id);
    std::vector<int> list_tasks();

private:
    BackgroundTaskManager() = default;
    void load_registry_locked();
    void save_registry_locked() const;
    void refresh_task_locked(BackgroundTask& task);

    std::map<int, BackgroundTask> tasks_;
    std::mutex mutex_;
    int next_id_ = 1;
};

class BackgroundExecuteTool : public ITool {
public:
    std::string name() const override;
    std::string description() const override;
    std::string category() const override;
    ToolSchema schema() const override;
    ToolResult execute(const json& params) override;
};

class TaskStopTool : public ITool {
public:
    std::string name() const override;
    std::string description() const override;
    std::string category() const override;
    ToolSchema schema() const override;
    ToolResult execute(const json& params) override;
};

class TaskOutputTool : public ITool {
public:
    std::string name() const override;
    std::string description() const override;
    std::string category() const override;
    ToolSchema schema() const override;
    ToolResult execute(const json& params) override;
};

} // namespace toolchains
