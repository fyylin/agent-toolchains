#pragma once

#include "core/tool_interface.hpp"
#include <string>
#include <vector>

namespace toolchains {

struct Task {
    int id;
    std::string title;
    std::string description;
    std::string status; // pending, in_progress, completed
    std::string created_at;
    std::string updated_at;
};

class TaskManager {
public:
    static TaskManager& instance();

    int create_task(const std::string& title, const std::string& description);
    bool update_task(int id, const std::string& status);
    std::vector<Task> list_tasks();
    void save_to_file(const std::string& path);
    void load_from_file(const std::string& path);

private:
    TaskManager();
    std::vector<Task> tasks_;
    int next_id_ = 1;
    std::string get_timestamp();
};

class TaskCreateTool : public ITool {
public:
    std::string name() const override;
    std::string description() const override;
    std::string category() const override;
    ToolSchema schema() const override;
    ToolResult execute(const json& params) override;
};

class TaskUpdateTool : public ITool {
public:
    std::string name() const override;
    std::string description() const override;
    std::string category() const override;
    ToolSchema schema() const override;
    ToolResult execute(const json& params) override;
};

class TaskListTool : public ITool {
public:
    std::string name() const override;
    std::string description() const override;
    std::string category() const override;
    ToolSchema schema() const override;
    ToolResult execute(const json& params) override;
};

} // namespace toolchains
