#include "tools/async/background_tool.hpp"
#include "utils/encoding.hpp"
#include <cctype>
#include <filesystem>
#include <fstream>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#else
#include <fcntl.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace toolchains {

namespace {

namespace fs = std::filesystem;

fs::path tasks_dir_path() {
    return ".background_tasks";
}

fs::path registry_file_path() {
    return tasks_dir_path() / "registry.json";
}

#ifdef _WIN32
std::string trim_ascii(std::string value) {
    size_t begin = 0;
    while (begin < value.size() && std::isspace(static_cast<unsigned char>(value[begin])) != 0) {
        ++begin;
    }

    size_t end = value.size();
    while (end > begin && std::isspace(static_cast<unsigned char>(value[end - 1])) != 0) {
        --end;
    }
    return value.substr(begin, end - begin);
}

bool starts_with_icase(const std::string& value, const std::string& prefix) {
    if (value.size() < prefix.size()) {
        return false;
    }
    for (size_t i = 0; i < prefix.size(); ++i) {
        if (std::tolower(static_cast<unsigned char>(value[i])) !=
            std::tolower(static_cast<unsigned char>(prefix[i]))) {
            return false;
        }
    }
    return true;
}

std::string normalize_windows_shell_command(const std::string& raw_command) {
    std::string command = trim_ascii(raw_command);
    std::string remaining = command;

    if (starts_with_icase(remaining, "cmd.exe")) {
        remaining = trim_ascii(remaining.substr(7));
    } else if (starts_with_icase(remaining, "cmd")) {
        remaining = trim_ascii(remaining.substr(3));
    } else {
        return command;
    }

    if (starts_with_icase(remaining, "/s")) {
        remaining = trim_ascii(remaining.substr(2));
    }
    if (starts_with_icase(remaining, "/c")) {
        remaining = trim_ascii(remaining.substr(2));
    }

    return remaining.empty() ? command : remaining;
}
#endif

bool launch_process(const std::string& command, const fs::path& output_file, uint64_t& pid_out) {
#ifdef _WIN32
    fs::create_directories(tasks_dir_path());

    SECURITY_ATTRIBUTES sa{};
    sa.nLength = sizeof(sa);
    sa.bInheritHandle = TRUE;

    HANDLE input = CreateFileW(
        L"NUL",
        GENERIC_READ,
        FILE_SHARE_READ | FILE_SHARE_WRITE,
        &sa,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        nullptr
    );
    if (input == INVALID_HANDLE_VALUE) {
        return false;
    }

    HANDLE output = CreateFileW(
        output_file.wstring().c_str(),
        GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE,
        &sa,
        CREATE_ALWAYS,
        FILE_ATTRIBUTE_NORMAL,
        nullptr
    );
    if (output == INVALID_HANDLE_VALUE) {
        CloseHandle(input);
        return false;
    }

    STARTUPINFOEXW si{};
    si.StartupInfo.cb = sizeof(si);
    si.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
    si.StartupInfo.hStdInput = input;
    si.StartupInfo.hStdOutput = output;
    si.StartupInfo.hStdError = output;

    SIZE_T attr_list_size = 0;
    InitializeProcThreadAttributeList(nullptr, 1, 0, &attr_list_size);
    std::vector<char> attr_buffer(attr_list_size);
    si.lpAttributeList = reinterpret_cast<PPROC_THREAD_ATTRIBUTE_LIST>(attr_buffer.data());
    if (!InitializeProcThreadAttributeList(si.lpAttributeList, 1, 0, &attr_list_size)) {
        CloseHandle(output);
        CloseHandle(input);
        return false;
    }

    HANDLE inherit_handles[] = {input, output};
    if (!UpdateProcThreadAttribute(
            si.lpAttributeList,
            0,
            PROC_THREAD_ATTRIBUTE_HANDLE_LIST,
            inherit_handles,
            sizeof(inherit_handles),
            nullptr,
            nullptr)) {
        DeleteProcThreadAttributeList(si.lpAttributeList);
        CloseHandle(output);
        CloseHandle(input);
        return false;
    }

    PROCESS_INFORMATION pi{};
    const std::string normalized_command = normalize_windows_shell_command(command);
    std::wstring cmd_line = L"cmd.exe /C " + encoding::utf8_to_wide(normalized_command);
    std::vector<wchar_t> buffer(cmd_line.begin(), cmd_line.end());
    buffer.push_back(L'\0');

    BOOL ok = CreateProcessW(
        nullptr,
        buffer.data(),
        nullptr,
        nullptr,
        TRUE,
        EXTENDED_STARTUPINFO_PRESENT | CREATE_NO_WINDOW | DETACHED_PROCESS,
        nullptr,
        nullptr,
        &si.StartupInfo,
        &pi
    );

    DeleteProcThreadAttributeList(si.lpAttributeList);
    CloseHandle(output);
    CloseHandle(input);

    if (!ok) {
        return false;
    }

    pid_out = static_cast<uint64_t>(pi.dwProcessId);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return true;
#else
    fs::create_directories(tasks_dir_path());
    pid_t pid = fork();
    if (pid < 0) {
        return false;
    }

    if (pid == 0) {
        int fd = open(output_file.c_str(), O_CREAT | O_WRONLY | O_TRUNC, 0644);
        if (fd < 0) {
            _exit(127);
        }
        dup2(fd, STDOUT_FILENO);
        dup2(fd, STDERR_FILENO);
        close(fd);
        execl("/bin/sh", "sh", "-lc", command.c_str(), static_cast<char*>(nullptr));
        _exit(127);
    }

    pid_out = static_cast<uint64_t>(pid);
    return true;
#endif
}

std::string read_output_file(const std::string& output_file) {
    std::ifstream file(output_file, std::ios::binary);
    if (!file) {
        return "";
    }
    return std::string((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
}

} // namespace

BackgroundTaskManager& BackgroundTaskManager::instance() {
    static BackgroundTaskManager instance;
    return instance;
}

void BackgroundTaskManager::load_registry_locked() {
    tasks_.clear();
    next_id_ = 1;

    std::ifstream file(registry_file_path(), std::ios::binary);
    if (!file) {
        return;
    }

    try {
        json data;
        file >> data;
        next_id_ = data.value("next_id", 1);

        if (!data.contains("tasks") || !data["tasks"].is_array()) {
            return;
        }

        for (const auto& item : data["tasks"]) {
            BackgroundTask task;
            task.id = item.value("id", 0);
            task.command = item.value("command", "");
            task.output_file = item.value("output_file", "");
            task.pid = item.value("pid", 0ULL);
            task.running = item.value("running", false);
            task.completed = item.value("completed", false);
            task.exit_code = item.value("exit_code", 0);
            if (task.id > 0) {
                tasks_[task.id] = task;
            }
        }
    } catch (...) {
        tasks_.clear();
        next_id_ = 1;
    }
}

void BackgroundTaskManager::save_registry_locked() const {
    fs::create_directories(tasks_dir_path());

    json tasks = json::array();
    for (const auto& [id, task] : tasks_) {
        tasks.push_back({
            {"id", id},
            {"command", task.command},
            {"output_file", task.output_file},
            {"pid", task.pid},
            {"running", task.running},
            {"completed", task.completed},
            {"exit_code", task.exit_code}
        });
    }

    json data = {
        {"next_id", next_id_},
        {"tasks", tasks}
    };

    std::ofstream file(registry_file_path(), std::ios::binary);
    if (file) {
        file << data.dump(2);
    }
}

void BackgroundTaskManager::refresh_task_locked(BackgroundTask& task) {
    if (task.completed || task.pid == 0) {
        return;
    }

#ifdef _WIN32
    HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_TERMINATE, FALSE, static_cast<DWORD>(task.pid));
    if (!process) {
        task.running = false;
        task.completed = true;
        return;
    }

    DWORD exit_code = STILL_ACTIVE;
    if (GetExitCodeProcess(process, &exit_code)) {
        if (exit_code == STILL_ACTIVE) {
            task.running = true;
        } else {
            task.running = false;
            task.completed = true;
            task.exit_code = static_cast<int>(exit_code);
        }
    }
    CloseHandle(process);
#else
    int status = 0;
    pid_t result = waitpid(static_cast<pid_t>(task.pid), &status, WNOHANG);
    if (result == 0) {
        task.running = true;
    } else if (result == static_cast<pid_t>(task.pid)) {
        task.running = false;
        task.completed = true;
        if (WIFEXITED(status)) {
            task.exit_code = WEXITSTATUS(status);
        } else if (WIFSIGNALED(status)) {
            task.exit_code = 128 + WTERMSIG(status);
        }
    }
#endif
}

int BackgroundTaskManager::start_task(const std::string& command) {
    std::lock_guard<std::mutex> lock(mutex_);
    load_registry_locked();

    BackgroundTask task;
    task.id = next_id_++;
    task.command = command;
    task.output_file = (tasks_dir_path() / ("task_" + std::to_string(task.id) + ".log")).string();
    task.running = true;

    uint64_t pid = 0;
    if (!launch_process(command, task.output_file, pid)) {
        return -1;
    }

    task.pid = pid;
    tasks_[task.id] = task;
    save_registry_locked();
    return task.id;
}

bool BackgroundTaskManager::stop_task(int id) {
    std::lock_guard<std::mutex> lock(mutex_);
    load_registry_locked();

    auto it = tasks_.find(id);
    if (it == tasks_.end()) {
        return false;
    }

    refresh_task_locked(it->second);
    if (!it->second.running) {
        save_registry_locked();
        return false;
    }

#ifdef _WIN32
    HANDLE process = OpenProcess(PROCESS_TERMINATE, FALSE, static_cast<DWORD>(it->second.pid));
    if (!process) {
        return false;
    }
    bool stopped = TerminateProcess(process, 1) != 0;
    CloseHandle(process);
#else
    bool stopped = kill(static_cast<pid_t>(it->second.pid), SIGTERM) == 0;
#endif

    if (!stopped) {
        return false;
    }

    it->second.running = false;
    it->second.completed = true;
    it->second.exit_code = 1;
    save_registry_locked();
    return true;
}

BackgroundTask* BackgroundTaskManager::get_task(int id) {
    std::lock_guard<std::mutex> lock(mutex_);
    load_registry_locked();

    auto it = tasks_.find(id);
    if (it == tasks_.end()) {
        return nullptr;
    }

    refresh_task_locked(it->second);
    save_registry_locked();
    return &it->second;
}

std::vector<int> BackgroundTaskManager::list_tasks() {
    std::lock_guard<std::mutex> lock(mutex_);
    load_registry_locked();

    std::vector<int> ids;
    for (auto& [id, task] : tasks_) {
        refresh_task_locked(task);
        ids.push_back(id);
    }
    save_registry_locked();
    return ids;
}

std::string BackgroundExecuteTool::name() const { return "background_execute"; }
std::string BackgroundExecuteTool::description() const { return "后台执行命令"; }
std::string BackgroundExecuteTool::category() const { return "async"; }

ToolSchema BackgroundExecuteTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"command", {{"type", "string"}}}
        }},
        {"required", json::array({"command"})}
    };
    return schema;
}

ToolResult BackgroundExecuteTool::execute(const json& params) {
    std::string command = params["command"];
    int task_id = BackgroundTaskManager::instance().start_task(command);
    if (task_id < 0) {
        return ToolResult::error_result("START_FAILED", "后台任务启动失败");
    }
    return ToolResult::success_result({{"task_id", task_id}});
}

std::string TaskStopTool::name() const { return "task_stop"; }
std::string TaskStopTool::description() const { return "停止后台任务"; }
std::string TaskStopTool::category() const { return "async"; }

ToolSchema TaskStopTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"task_id", {{"type", "integer"}}}
        }},
        {"required", json::array({"task_id"})}
    };
    return schema;
}

ToolResult TaskStopTool::execute(const json& params) {
    int task_id = params["task_id"];
    bool stopped = BackgroundTaskManager::instance().stop_task(task_id);
    if (stopped) {
        return ToolResult::success_result({{"stopped", true}});
    }
    return ToolResult::error_result("NOT_FOUND", "任务不存在或已完成");
}

std::string TaskOutputTool::name() const { return "task_output"; }
std::string TaskOutputTool::description() const { return "获取后台任务输出"; }
std::string TaskOutputTool::category() const { return "async"; }

ToolSchema TaskOutputTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"task_id", {{"type", "integer"}}}
        }},
        {"required", json::array({"task_id"})}
    };
    return schema;
}

ToolResult TaskOutputTool::execute(const json& params) {
    int task_id = params["task_id"];
    auto* task = BackgroundTaskManager::instance().get_task(task_id);
    if (!task) {
        return ToolResult::error_result("NOT_FOUND", "任务不存在");
    }

    return ToolResult::success_result({
        {"output", read_output_file(task->output_file)},
        {"running", task->running},
        {"completed", task->completed},
        {"exit_code", task->exit_code}
    });
}

} // namespace toolchains
