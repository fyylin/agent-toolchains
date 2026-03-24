# Tools Overview

## Authoritative Source

The authoritative runtime inventory is the binary itself:

```bash
build/Release/tool.exe --list
build/Release/tool.exe list_tools
build/Release/tool.exe describe_tool name=<tool>
```

Use this file as a high-level map, not as the single source of truth for every parameter.

## Current Snapshot

As of the current validated build, the CLI registers **101** built-in tools.

### Category counts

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

## High-Value Tool Groups

### Filesystem

Representative tools:

- `read_file`
- `write_file`
- `list_dir`
- `find_files`
- `grep_content`
- `edit_file`
- `copy_file`
- `move_file`

### System

Representative tools:

- `get_sysinfo`
- `execute_shell`
- `get_env`
- `set_env`
- `list_processes`
- `kill_process`
- `run_tests`
- `install_package`
- `docker_exec`

### Code

Representative tools:

- `search_code`
- `find_references`
- `parse_code`
- `format_code`
- `lint_code`
- `build_project`

### Memory / Async / Cognitive

Representative tools:

- `short_memory`
- `kv_store`
- `long_memory`
- `background_execute`
- `task_output`
- `task_stop`
- `planner`
- `critic`
- `reflector`
- `router`

### Communication / External

Representative tools:

- `email`
- `calendar`
- `chat`
- `docs_collab`
- `cloud_deploy`
- `project_mgmt`
- `monitoring`
- `cicd`

## Practical Usage Advice

- For model integration, do not hardcode tool schemas from this document
- Discover current schemas at runtime with `describe_tool`
- Treat some tools as environment-bounded rather than universally available
- Prefer a smaller allowlist of tools for production agents instead of exposing all 101 at once

## How To Understand One Tool

For any specific tool, use this order:

1. `build/Release/tool.exe describe_tool name=<tool>` for the exact current schema
2. [CLI_USAGE.md](CLI_USAGE.md) for invocation patterns and payload transport
3. [HOST_DEPENDENCIES.md](HOST_DEPENDENCIES.md) for required host binaries or services
4. [TOOL_MATURITY.md](TOOL_MATURITY.md) for deployment expectations
5. [DEPLOYMENT_PROFILES.md](DEPLOYMENT_PROFILES.md) if you are exposing tools to an agent

This keeps per-tool understanding grounded in the current binary instead of stale prose.

## Environment-Bounded Examples

These tools may return controlled errors if the host is missing required capabilities:

- `format_code`
- `install_package`
- `docker_exec`
- `browser_automation`
- `long_memory`
- `analyze_dataframe`
- `visualize_data`
- `extract_video_frames`

## Recommended Follow-Up Docs

- [API_REFERENCE.md](../API_REFERENCE.md)
- [CLI_USAGE.md](CLI_USAGE.md)
- [LLM_AGENT_INTEGRATION.md](LLM_AGENT_INTEGRATION.md)
