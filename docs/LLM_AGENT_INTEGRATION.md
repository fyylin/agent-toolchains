# LLM / Agent Integration

## Current Status

Agent Toolchains is already usable as a model-facing tool layer.

What is ready now:

- `ToolRegistry` can generate Anthropic tool descriptors
- `ToolRegistry` can generate current OpenAI `tools` descriptors
- `ToolExecutor` provides a single execution entry point
- The CLI can be used as a subprocess tool adapter
- `describe_tool` and `list_tools` provide runtime-discoverable schemas

What is intentionally not bundled:

- No SDK wrapper for OpenAI / Anthropic HTTP APIs
- No built-in conversation loop orchestration
- No automatic permission model beyond the current tool-layer primitives

## Recommended Integration Modes

### 1. In-process C++ integration

Use this when your agent runtime is also C++.

```cpp
ToolRegistry registry;
ToolExecutor executor(registry);
register_builtin_tools(registry, &executor);

json anthropic_tools = registry.generate_anthropic_tools();
json openai_tools = registry.generate_openai_tools();
```

If you do not want to expose the full tool surface, prefer filtered registration:

```cpp
std::unordered_set<std::string> allowlist = {
    "read_file",
    "list_dir",
    "describe_tool",
    "list_tools"
};

ToolRegistry registry;
ToolExecutor executor(registry);
register_builtin_tools_filtered(registry, allowlist, &executor);
```

Then execute tool calls with:

```cpp
ToolResult result = executor.execute(tool_name, params);
```

### 2. CLI subprocess integration

Use this when your orchestrator is another external process or when you want to start from the project's native CLI surface first.

Discovery:

```bash
build/Release/tool.exe --list
build/Release/tool.exe list_tools
build/Release/tool.exe describe_tool name=read_file
```

Execution:

```bash
build/Release/tool.exe read_file path=README.md
build/Release/tool.exe list_dir path=. recursive=true
```

This mode is often the fastest way to integrate the project into an existing agent stack.

Recommended public profile starting points:

- conservative: [core-safe.json](profiles/core-safe.json)
- local developer workflow: [developer-local.json](profiles/developer-local.json)
- full host exposure: [full-host.json](profiles/full-host.json)

## OpenAI Integration

### Schema generation

```cpp
json openai_tools = registry.generate_openai_tools();
```

The generated shape matches the common OpenAI `tools` format:

```json
[
  {
    "type": "function",
    "function": {
      "name": "read_file",
      "description": "...",
      "parameters": { ... }
    }
  }
]
```

### Execution loop sketch

```cpp
for (const auto& call : model_tool_calls) {
    std::string name = call["function"]["name"];
    json args = json::parse(call["function"]["arguments"].get<std::string>());

    ToolResult result = executor.execute(name, args);

    // Return result.data or result.error back to your model loop.
}
```

## Anthropic Integration

### Schema generation

```cpp
json anthropic_tools = registry.generate_anthropic_tools();
```

The generated shape matches Anthropic-style tool declarations:

```json
[
  {
    "name": "read_file",
    "description": "...",
    "input_schema": { ... }
  }
]
```

### Execution loop sketch

```cpp
for (const auto& tool_use : response["content"]) {
    if (tool_use["type"] != "tool_use") {
        continue;
    }

    std::string name = tool_use["name"];
    json input = tool_use["input"];
    ToolResult result = executor.execute(name, input);

    // Return result.data or result.error to the next model turn.
}
```

## CLI Subprocess Patterns

### Native C++ example executable

The repository now ships a native profile-driven example target: [profiled_usage.cpp](../examples/profiled_usage.cpp).

What it demonstrates:

- loading `docs/profiles/core-safe.json` by default
- registering only that allowlisted subset with `register_builtin_tools_filtered(...)`
- generating Anthropic and OpenAI tool descriptors from the filtered registry
- executing a real `read_file` call against the repository README

Quick runs:

```bash
build/Release/profiled_usage.exe
build/Release/profiled_usage.exe docs/profiles/developer-local.json
```

The matching native profile validator is [validate_profiles.cpp](../examples/validate_profiles.cpp):

```bash
build/Release/validate_profiles.exe
```

### Why CLI mode is useful

- No need to link C++ into your agent process
- Runtime schema discovery is already built in
- Windows UTF-8 / Chinese argument handling has already been fixed in the CLI entry point

## What to Trust at Runtime

When integrating an external agent, trust the binary more than static docs:

1. `tool.exe list_tools`
2. `tool.exe describe_tool name=<tool>`
3. actual process exit code
4. actual stdout / stderr

This matters because the binary is authoritative for:

- current tool count
- current schema
- platform-specific controlled errors
- current success / failure contract

## Important Contract Notes

- On CLI success, stdout is the raw tool payload JSON
- On CLI failure, stderr is `Error: ERROR_CODE: message`
- The CLI does not wrap success payloads as `{"success": true, ...}`
- Some tools are intentionally environment-bounded and may return controlled errors instead of working on every machine

## Recommended Open-Source Entry Path

If you are publishing or consuming this project publicly, the fastest ramp-up sequence is:

1. Read [README.md](../README.md)
2. Build the project into `build/`
3. Run `build/Release/tool.exe --list`
4. Use `describe_tool` on the subset you actually need
5. Start from `core-safe` or another explicit allowlist profile instead of exposing all tools
6. Integrate via CLI subprocess first
7. Move to in-process C++ integration only if you need lower overhead or tighter control
