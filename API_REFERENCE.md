# API Reference

## Scope

This document describes the **current public-facing integration contract** of Agent Toolchains.

Authoritative runtime facts:

- The current CLI registers **101** built-in tools
- The canonical build output lives in `build/`
- The most reliable runtime discovery commands are:
  - `tool.exe --list`
  - `tool.exe list_tools`
  - `tool.exe describe_tool name=<tool>`

If this document and the runtime output disagree, trust the runtime output.

## Integration Surfaces

Agent Toolchains currently exposes three useful integration surfaces:

1. C++ in-process integration
2. CLI subprocess integration
3. Model-facing tool schema generation

## C++ In-Process Integration

### Minimal setup

```cpp
#include "core/tool_registry.hpp"
#include "core/tool_executor.hpp"
#include "tools/builtin_tools.hpp"

using namespace toolchains;

ToolRegistry registry;
ToolExecutor executor(registry);
register_builtin_tools(registry, &executor);
```

### Minimal setup with an allowlist

```cpp
#include <unordered_set>

ToolRegistry registry;
ToolExecutor executor(registry);

std::unordered_set<std::string> allowlist = {
    "read_file",
    "list_dir",
    "describe_tool",
    "list_tools"
};

register_builtin_tools_filtered(registry, allowlist, &executor);
```

### Execute a tool

```cpp
json params = {
    {"path", "README.md"}
};

ToolResult result = executor.execute("read_file", params);
if (result.success) {
    std::cout << result.data.dump(2) << std::endl;
} else {
    std::cerr << result.error << std::endl;
}
```

### ToolResult contract

`ToolResult` is defined in [tool_interface.hpp](include/core/tool_interface.hpp#L37).

Fields:

- `success`: whether execution succeeded
- `data`: tool payload on success
- `error`: string in the form `ERROR_CODE: message` on failure
- `duration_ms`: execution time recorded by `ToolExecutor`
- `metadata`: reserved structured metadata field

## Model-Facing Tool Descriptors

### Anthropic format

Use `registry.generate_anthropic_tools()`.

Implementation: [tool_registry.cpp](src/core/tool_registry.cpp#L46)

Output shape:

```json
[
  {
    "name": "read_file",
    "description": "Read file content with support for multiple encodings (UTF-8, GBK, ASCII)",
    "input_schema": { ... }
  }
]
```

### OpenAI tools format

Use `registry.generate_openai_tools()`.

Implementation: [tool_registry.cpp](src/core/tool_registry.cpp#L72)

Output shape:

```json
[
  {
    "type": "function",
    "function": {
      "name": "read_file",
      "description": "Read file content with support for multiple encodings (UTF-8, GBK, ASCII)",
      "parameters": { ... }
    }
  }
]
```

### Legacy OpenAI function descriptors

`registry.generate_openai_functions()` still exists for simpler wrappers that only want `{name, description, parameters}`.

If you are integrating with current OpenAI Responses / Chat tools, prefer `generate_openai_tools()`.

## CLI Integration Contract

CLI entry point: [cli_tool.cpp](examples/cli_tool.cpp#L31)

### Discovery

```bash
build/Release/tool.exe --list
build/Release/tool.exe list_tools
build/Release/tool.exe describe_tool name=read_file
```

### Invocation

```bash
build/Release/tool.exe <tool_name> key1=value1 key2=value2
```

Example:

```bash
build/Release/tool.exe read_file path=README.md
build/Release/tool.exe list_dir path=. recursive=true
build/Release/tool.exe write_file path=demo.txt content="hello"
```

### Argument parsing rules

Each `key=value` argument is parsed as JSON first.

Examples:

- `recursive=true` -> boolean
- `count=3` -> number
- `steps=[{"tool":"get_time","params":{}}]` -> JSON array
- `content=hello` -> string fallback when JSON parsing fails

### CLI success output

On success, stdout contains **only** the tool payload JSON (`ToolResult.data`).

Example:

```json
{
  "time": "2026-03-23T14:59:43Z",
  "timestamp": 1774277983
}
```

### CLI failure output

On failure:

- stderr contains `Error: ERROR_CODE: message`
- exit code is non-zero

Example:

```text
Error: INVALID_PARAMS: Missing required parameter: path
```

Important: the CLI does **not** wrap success output as `{"success": true, ...}`. That older description is obsolete.

## Runtime Discovery Strategy

For external LLM / agent frameworks, prefer dynamic discovery over hardcoded docs:

1. `tool.exe --list` for a human-readable inventory
2. `tool.exe list_tools` for machine-readable inventory
3. `tool.exe describe_tool name=<tool>` for exact schema

This is the fastest way to stay aligned with the current binary.

## Category Snapshot

Current category counts from `tool.exe list_tools`:

- `filesystem`: 18
- `text`: 16
- `system`: 9
- `network`: 4
- `git`: 5
- `task`: 3
- `async`: 3
- `code`: 6
- `multimodal`: 6
- `data`: 3
- `memory`: 3
- `security`: 2
- `cognitive`: 4
- `communication`: 4
- `external`: 4
- `meta`: 4
- `general`: 2
- `utility`: 2
- `database`: 1
- `information`: 1
- `automation`: 1

## Platform Boundaries

- Windows is the primary validated environment in the current close-out pass
- Some tools intentionally return controlled errors when host dependencies are missing
- Examples:
  - `format_code` without `clang-format`
  - `install_package` with unsupported package manager on the current host
  - `docker_exec` without Docker
  - `long_memory` without compatible SQLite

## Recommended Public Docs

For open-source consumers, read these together:

- [README.md](README.md)
- [LLM_AGENT_INTEGRATION.md](docs/LLM_AGENT_INTEGRATION.md)
- [CLI_USAGE.md](docs/CLI_USAGE.md)
- [TOOLS.md](docs/TOOLS.md)
- [TOOL_MATURITY.md](docs/TOOL_MATURITY.md)
- [HOST_DEPENDENCIES.md](docs/HOST_DEPENDENCIES.md)
- [DEPLOYMENT_PROFILES.md](docs/DEPLOYMENT_PROFILES.md)
