#include "tools/task/task_tool.hpp"
#include <fstream>
#include <chrono>
#include <iomanip>
#include <sstream>
#include <algorithm>

namespace toolchains {

TaskManager& TaskManager::instance() {
    static TaskManager instance;
    return instance;
}

TaskManager::TaskManager() {
    load_from_file(".tasks.json");
}

std::string TaskManager::get_timestamp() {
    auto now = std::chrono::system_clock::now();
    auto time = std::chrono::system_clock::to_time_t(now);
    std::stringstream ss;
    ss << std::put_time(std::localtime(&time), "%Y-%m-%d %H:%M:%S");
    return ss.str();
}

int TaskManager::create_task(const std::string& title, const std::string& description) {
    Task task;
    task.id = next_id_++;
    task.title = title;
    task.description = description;
    task.status = "pending";
    task.created_at = get_timestamp();
    task.updated_at = task.created_at;
    tasks_.push_back(task);
    save_to_file(".tasks.json");
    return task.id;
}

bool TaskManager::update_task(int id, const std::string& status) {
    auto it = std::find_if(tasks_.begin(), tasks_.end(), [id](const Task& t) { return t.id == id; });
    if (it != tasks_.end()) {
        it->status = status;
        it->updated_at = get_timestamp();
        save_to_file(".tasks.json");
        return true;
    }
    return false;
}

std::vector<Task> TaskManager::list_tasks() {
    return tasks_;
}

void TaskManager::save_to_file(const std::string& path) {
    json j = json::array();
    for (const auto& task : tasks_) {
        j.push_back({
            {"id", task.id},
            {"title", task.title},
            {"description", task.description},
            {"status", task.status},
            {"created_at", task.created_at},
            {"updated_at", task.updated_at}
        });
    }
    std::ofstream file(path);
    if (file) {
        file << j.dump(2);
    }
}

void TaskManager::load_from_file(const std::string& path) {
    std::ifstream file(path);
    if (!file) return;

    try {
        json j;
        file >> j;
        tasks_.clear();
        for (const auto& item : j) {
            Task task;
            task.id = item["id"];
            task.title = item["title"];
            task.description = item["description"];
            task.status = item["status"];
            task.created_at = item["created_at"];
            task.updated_at = item["updated_at"];
            tasks_.push_back(task);
            if (task.id >= next_id_) {
                next_id_ = task.id + 1;
            }
        }
    } catch (...) {}
}

std::string TaskCreateTool::name() const { return "task_create"; }
std::string TaskCreateTool::description() const { return "创建新任务"; }
std::string TaskCreateTool::category() const { return "task"; }

ToolSchema TaskCreateTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"title", {{"type", "string"}}},
            {"description", {{"type", "string"}, {"default", ""}}}
        }},
        {"required", json::array({"title"})}
    };
    return schema;
}

ToolResult TaskCreateTool::execute(const json& params) {
    std::string title = params["title"];
    std::string description = params.value("description", "");
    int id = TaskManager::instance().create_task(title, description);
    return ToolResult::success_result({{"id", id}});
}

std::string TaskUpdateTool::name() const { return "task_update"; }
std::string TaskUpdateTool::description() const { return "更新任务状态"; }
std::string TaskUpdateTool::category() const { return "task"; }

ToolSchema TaskUpdateTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"id", {{"type", "integer"}}},
            {"status", {{"type", "string"}, {"enum", json::array({"pending", "in_progress", "completed"})}}}
        }},
        {"required", json::array({"id", "status"})}
    };
    return schema;
}

ToolResult TaskUpdateTool::execute(const json& params) {
    int id = params["id"];
    std::string status = params["status"];
    bool success = TaskManager::instance().update_task(id, status);
    if (success) {
        return ToolResult::success_result({{"updated", true}});
    }
    return ToolResult::error_result("NOT_FOUND", "任务不存在");
}

std::string TaskListTool::name() const { return "task_list"; }
std::string TaskListTool::description() const { return "列出所有任务"; }
std::string TaskListTool::category() const { return "task"; }

ToolSchema TaskListTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"status", {{"type", "string"}, {"enum", json::array({"all", "pending", "in_progress", "completed"})}, {"default", "all"}}}
        }}
    };
    return schema;
}

ToolResult TaskListTool::execute(const json& params) {
    std::string filter = params.value("status", "all");
    auto tasks = TaskManager::instance().list_tasks();
    json result = json::array();

    for (const auto& task : tasks) {
        if (filter == "all" || task.status == filter) {
            result.push_back({
                {"id", task.id},
                {"title", task.title},
                {"description", task.description},
                {"status", task.status},
                {"created_at", task.created_at},
                {"updated_at", task.updated_at}
            });
        }
    }

    return ToolResult::success_result({{"tasks", result}, {"count", static_cast<int>(result.size())}});
}

} // namespace toolchains
