#include <iostream>
#include <string>
#include "core/tool_registry.hpp"
#include "core/tool_executor.hpp"
#include "tools/builtin_tools.hpp"

#ifdef _WIN32
#include <windows.h>
#endif

using json = nlohmann::json;

void print_menu(const std::vector<std::string>& tools) {
    std::cout << "
=== Agent Toolchains ???? ===
";
    for (size_t i = 0; i < tools.size(); i++) {
        std::cout << i + 1 << ". " << tools[i] << "
";
    }
    std::cout << "0. ??
";
    std::cout << "????: ";
}

json get_params_for_tool(const std::string& tool_name) {
    json params;

    if (tool_name == "read_file") {
        std::string path;
        std::cout << "????: ";
        std::getline(std::cin, path);
        params["path"] = path;
    } else if (tool_name == "write_file") {
        std::string path, content;
        std::cout << "????: ";
        std::getline(std::cin, path);
        std::cout << "????: ";
        std::getline(std::cin, content);
        params["path"] = path;
        params["content"] = content;
    } else if (tool_name == "list_dir") {
        std::string path;
        std::cout << "????: ";
        std::getline(std::cin, path);
        params["path"] = path;

        std::string recursive;
        std::cout << "??? (y/n): ";
        std::getline(std::cin, recursive);
        params["recursive"] = (recursive == "y" || recursive == "Y");
    } else if (tool_name == "read_image") {
        std::string path;
        std::cout << "????: ";
        std::getline(std::cin, path);
        params["path"] = path;
        params["return_base64"] = false;
    } else if (tool_name == "execute_shell") {
        std::string command;
        std::cout << "??: ";
        std::getline(std::cin, command);
        params["command"] = command;
    } else if (tool_name == "get_env") {
        std::string name;
        std::cout << "?????: ";
        std::getline(std::cin, name);
        params["name"] = name;
    } else if (tool_name == "http_request") {
        std::string url;
        std::cout << "URL: ";
        std::getline(std::cin, url);
        params["url"] = url;
    } else if (tool_name == "delete_path") {
        std::string path;
        std::cout << "??: ";
        std::getline(std::cin, path);
        params["path"] = path;
        std::string recursive;
        std::cout << "????? (y/n): ";
        std::getline(std::cin, recursive);
        params["recursive"] = (recursive == "y" || recursive == "Y");
    } else if (tool_name == "json_parse") {
        std::string text;
        std::cout << "JSON ???: ";
        std::getline(std::cin, text);
        params["text"] = text;
    }

    return params;
}

void print_result(const toolchains::ToolResult& result) {
    std::cout << "
--- ???? ---
";
    std::cout << "??: " << (result.success ? "??" : "??") << "
";
    std::cout << "??: " << result.duration_ms << " ms
";

    if (result.success) {
        std::cout << "??:
" << result.data.dump(2) << "
";
    } else {
        std::cout << "??: " << result.error << "
";
    }
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    toolchains::ToolRegistry registry;
    toolchains::ToolExecutor executor(registry);
    toolchains::register_builtin_tools(registry, &executor);

    auto tools = registry.list_tools();

    while (true) {
        print_menu(tools);

        int choice;
        std::cin >> choice;
        std::cin.ignore();

        if (choice == 0) break;
        if (choice < 1 || choice > static_cast<int>(tools.size())) {
            std::cout << "????
";
            continue;
        }

        std::string tool_name = tools[choice - 1];
        std::cout << "
????: " << tool_name << "
";

        json params = get_params_for_tool(tool_name);
        auto result = executor.execute(tool_name, params);

        print_result(result);
    }

    return 0;
}
