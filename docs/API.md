# API Guide

## What this file is for

Use this file as the **quick developer-facing API overview**.

For the full current contract, see [API_REFERENCE.md](../API_REFERENCE.md).

## Core Types

### `ITool`

Each tool exposes:

- `name()`
- `description()`
- `category()`
- `schema()`
- `execute(params)`

Definition: [tool_interface.hpp](../include/core/tool_interface.hpp#L60)

### `ToolRegistry`

Responsibilities:

- register tools
- query tools by name
- list registered tools
- generate model-facing tool descriptors

Definition: [tool_registry.hpp](../include/core/tool_registry.hpp#L10)

### `ToolExecutor`

Responsibilities:

- required-parameter validation
- actual tool execution
- exception wrapping
- duration recording
- tool stats recording

Implementation: [tool_executor.cpp](../src/core/tool_executor.cpp#L13)

## Minimal C++ Example

```cpp
#include "core/tool_registry.hpp"
#include "core/tool_executor.hpp"
#include "tools/builtin_tools.hpp"

using namespace toolchains;

ToolRegistry registry;
ToolExecutor executor(registry);
register_builtin_tools(registry, &executor);

ToolResult result = executor.execute("get_time", {});
```

## Model Descriptor Helpers

### Anthropic

```cpp
json tools = registry.generate_anthropic_tools();
```

### OpenAI tools

```cpp
json tools = registry.generate_openai_tools();
```

### Legacy OpenAI function descriptors

```cpp
json functions = registry.generate_openai_functions();
```

Prefer `generate_openai_tools()` for current OpenAI tool-calling integrations.

## Runtime Discovery

Even in library mode, these concepts are important:

- `list_tools()` tells you what is currently registered
- `get_tool_description(name)` gives you the schema snapshot for one tool
- CLI `describe_tool` mirrors the same public contract

## Execution Result Semantics

- success path: `ToolResult.success == true`, payload in `ToolResult.data`
- failure path: `ToolResult.success == false`, error string in `ToolResult.error`
- errors are stored as `ERROR_CODE: message`

## Recommended Companion Docs

- [API_REFERENCE.md](../API_REFERENCE.md)
- [LLM_AGENT_INTEGRATION.md](LLM_AGENT_INTEGRATION.md)
- [CLI_USAGE.md](CLI_USAGE.md)
