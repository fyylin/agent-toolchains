# Development Guide

## Quick Start

```bash
# Clone the repository
git clone <repo-url>
cd agent-toolchains

# Configure and build
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --parallel

# Run the CLI
./build/Release/tool.exe --list
```

## Project Structure

```text
agent-toolchains/
├── include/
│   ├── core/           # Core framework
│   │   ├── tool_interface.hpp    # Tool interface definition
│   │   ├── tool_registry.hpp     # Tool registry
│   │   └── tool_executor.hpp     # Tool executor
│   └── tools/          # Tool header implementations
│       ├── filesystem/ # File operations
│       ├── text/       # Text processing
│       ├── system/     # System control
│       ├── network/    # Networking
│       ├── code/       # Code-oriented tools
│       ├── cognitive/  # Reasoning support
│       └── ...
├── src/
│   ├── core/           # Core implementation
│   └── tools/          # Tool implementations
├── examples/
│   ├── cli_tool.cpp          # CLI entry point
│   ├── basic_usage.cpp       # Basic usage example
│   ├── profiled_usage.cpp    # Native C++ integration with profiles
│   ├── validate_profiles.cpp # Profile validation tool
│   ├── profile_support.hpp   # Profile loading and repository location helpers
│   └── utf8_entry.hpp        # Windows UTF-8 console / argument helpers
└── tests/                    # GTest and regression test sources
```

## Adding a New Tool

### 1. Create the Header

`include/tools/<category>/<name>_tool.hpp`:

```cpp
#pragma once
#include "core/tool_interface.hpp"

namespace toolchains {

class MyTool : public ITool {
public:
    std::string name() const override;
    std::string description() const override;
    std::string category() const override;
    ToolSchema schema() const override;
    ToolResult execute(const json& params) override;
};

} // namespace toolchains
```

### 2. Implement the Tool

`src/tools/<category>/<name>_tool.cpp`:

```cpp
#include "tools/<category>/<name>_tool.hpp"

namespace toolchains {

std::string MyTool::name() const {
    return "my_tool";
}

std::string MyTool::description() const {
    return "Tool description";
}

std::string MyTool::category() const {
    return "category";
}

ToolSchema MyTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"param1", {{"type", "string"}}},
            {"param2", {{"type", "integer"}}}
        }},
        {"required", json::array({"param1"})}
    };
    return schema;
}

ToolResult MyTool::execute(const json& params) {
    try {
        std::string param1 = params["param1"];
        return ToolResult::success_result({{"result", "success"}});
    } catch (const std::exception& e) {
        return ToolResult::error_result("ERROR_CODE", e.what());
    }
}

} // namespace toolchains
```

### 3. Register the Tool

Add it in `include/tools/builtin_tools.hpp`:

```cpp
#include "tools/<category>/<name>_tool.hpp"

inline void register_builtin_tools(ToolRegistry& registry) {
    // ...
    registry.register_tool(std::make_unique<MyTool>());
}
```

### 4. Update `CMakeLists.txt`

```cmake
add_library(toolchains_tools
    # ...
    src/tools/<category>/<name>_tool.cpp
)
```

### 5. Build and Verify

```bash
cmake --build build --config Release --parallel
./build/Release/tool.exe my_tool param1=value
```

## Tool Interface Reference

### `ITool`

```cpp
class ITool {
public:
    virtual std::string name() const = 0;
    virtual std::string description() const = 0;
    virtual std::string category() const = 0;
    virtual ToolSchema schema() const = 0;
    virtual ToolResult execute(const json& params) = 0;
};
```

### `ToolResult`

```cpp
ToolResult::success_result({{"key", "value"}});
ToolResult::error_result("ERROR_CODE", "Error message");
```

### JSON Schema

Define schemas with `nlohmann/json`:

```cpp
schema.parameters = {
    {"type", "object"},
    {"properties", {
        {"name", {{"type", "string"}, {"description", "Parameter description"}}},
        {"count", {{"type", "integer"}, {"minimum", 0}}},
        {"enabled", {{"type", "boolean"}}}
    }},
    {"required", json::array({"name"})}
};
```

## Tool Categories

| Category | Purpose | Examples |
|------|------|------|
| filesystem | File operations | `read_file`, `write_file` |
| text | Text processing | `regex_match`, `text_diff` |
| system | System control | `execute_shell`, `get_sysinfo` |
| network | Networking | `http_request`, `web_search` |
| code | Code-oriented tools | `parse_code`, `format_code` |
| cognitive | Reasoning support | `planner`, `critic` |
| memory | Memory management | `short_memory`, `long_memory` |
| security | Security / governance | `audit_log`, `permission_ctrl` |

## Platform Notes

### Windows

- use a wide-character entry path for Unicode command-line arguments
- use `_popen` / `_wpopen` and `_pclose` where needed
- environment variables and selected path conversions have been upgraded to UTF-8 / wide-character-safe implementations

### Linux / macOS

- use POSIX APIs
- rely on host commands such as `top` and `free` where applicable

## Test

```bash
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

If local `GTest` is unavailable, `ctest` still runs smoke tests. To make CMake fetch `GTest` directly, pass `-DAGENT_TOOLCHAINS_FETCH_GTEST=ON`.

## Debugging

```bash
# Example for single-config generators
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug

# Enable Address Sanitizer
cmake -S . -B build -DENABLE_ASAN=ON
```

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md).