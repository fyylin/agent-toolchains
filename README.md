# Agent Toolchains

**Version**: v1.0.0  
**Last Updated**: 2026-03-24  
**Status**: Open-source release prep is complete; the current phase continues quality iteration for integration and verifiability.

Agent Toolchains is a C++17 AI agent toolchain framework. It turns agent-callable capabilities into a unified set of tools that are registrable, describable, executable, and verifiable, with both library and CLI entry points.

The default CLI currently exposes **101 tools** across filesystem, system control, networking, code assistance, data processing, memory, reasoning support, and project collaboration.

## Project Goal

The goal of this project is not to accumulate a large tool count. The goal is to provide a stable capability substrate for agents:

- upper-layer models can change without rewriting the tool layer
- the same tool surface can be used from the CLI or from an agent runtime / orchestrator
- schema-defined tools are more reliable than natural-language shell steering
- permission control, auditing, routing, memory, and task orchestration can all attach to the same layer

## What Has Been Confirmed

- the canonical build directory is `build`
- Windows / MSVC configuration and `Release` compilation were completed in `build`
- `build/Release/tool.exe --list` successfully reports `101` tools
- Chinese arguments, Chinese paths, and Unicode environment variable names / values were validated on the Windows CLI
- `short_memory`, `kv_store`, `background_execute`, and `task_output` were validated across separate CLI invocations
- tools such as `format_code`, `install_package`, `docker_exec`, and `run_tests` now return real host-command failures instead of pretending success
- one full runtime validation pass was completed across all registered tools, with no known `soft_failure`

## Current Boundaries

- `long_memory` still depends on a compatible `SQLite3` environment and remains disabled by default in the current Windows/MSVC setup
- `browser_automation` is still a relatively thin automation wrapper and should not be described as a full browser automation platform
- environment-bounded tools still depend on host capabilities such as Docker, `clang-format`, cloud CLIs, mail configuration, pandas/matplotlib, and ffmpeg
- if local `GTest` is unavailable, the GoogleTest targets are skipped, but `ctest` still runs the built-in smoke tests; if you want CMake to fetch `GTest` directly, pass `-DAGENT_TOOLCHAINS_FETCH_GTEST=ON`
- if you keep historical planning material outside this release snapshot, do not treat it as current project status documentation

## Build Quickly

### Windows (MSVC)

```bash
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --parallel
```

### Linux / macOS

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

## Run the CLI

```bash
build/Release/tool.exe --list
build/Release/tool.exe get_time
build/Release/tool.exe get_env name=PATH
build/Release/tool.exe execute_shell command="echo hello"
build/Release/tool.exe write_file path=demo.py content=@text:demo.py
build/Release/tool.exe write_file --params-file write_file_params.json
```

## Model and Agent Integration

The project is already in a usable state for model integration. The recommended integration patterns are below.

### In-Process C++ Integration

- use `ToolRegistry + ToolExecutor`
- use `generate_anthropic_tools()` to generate Anthropic tool descriptors
- use `generate_openai_tools()` to generate OpenAI `tools` descriptors
- execute tool calls through `executor.execute(name, params)`
- if you do not want to expose all 101 tools to a model, use `register_builtin_tools_filtered(...)` to register only an allowlisted subset

### CLI Subprocess Integration

- treat `build/Release/tool.exe` as an external tool process
- use `--list` and `describe_tool` for discovery
- invoke concrete tools with `key=value` parameters or structured parameter input

See the following for integration details:

- [Documentation Index](docs/INDEX.md)
- [API Reference](API_REFERENCE.md)
- [LLM / Agent Integration](docs/LLM_AGENT_INTEGRATION.md)
- [CLI Usage](docs/CLI_USAGE.md)
- [profiled_usage.cpp](examples/profiled_usage.cpp)
- [validate_profiles.cpp](examples/validate_profiles.cpp)

Notes:

- `profiled_usage.cpp` shows how to load an allowlist from a profile, generate model tool descriptors, and execute a real tool call
- `validate_profiles.cpp` validates profile files against the current registry and detects unknown tools, duplicates, and drift from `full-host`

## Test

To enable tests in the canonical `build` directory:

```bash
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

In the validated Windows/MSVC environment, configuration and compilation succeeded, `ctest --test-dir build -C Release --output-on-failure` passed `9/9`, and the mass stress run completed `6` full sweeps (`606` tool invocations) plus `8` burst/stateful flows with `0` flaky tools, `0` real issues, and `0` burst failures. If you want to re-enable a remote `GTest` fetch path, reconfigure with `-DAGENT_TOOLCHAINS_FETCH_GTEST=ON`.

## Unicode and Encoding Policy

- repository text files use `UTF-8`
- `.editorconfig` locks encoding and line-ending policy
- the Windows CLI uses a wide-character entry path, so Unicode paths and arguments do not depend on the legacy ANSI code page
- the Windows CLI switches the console to UTF-8 output at startup
- Windows-side environment-variable access, process names, and selected external-command paths were updated to use wide-character / UTF-8-safe conversions

## Documentation Index

- [Documentation Index](docs/INDEX.md)
- [Quick Start](docs/QUICK_START.md)
- [API Reference](API_REFERENCE.md)
- [LLM / Agent Integration](docs/LLM_AGENT_INTEGRATION.md)
- [CLI Usage](docs/CLI_USAGE.md)
- [Tools Overview](docs/TOOLS.md)
- [Tool Maturity Matrix](docs/TOOL_MATURITY.md)
- [Host Dependency Matrix](docs/HOST_DEPENDENCIES.md)
- [Deployment Profiles](docs/DEPLOYMENT_PROFILES.md)
- [Closeout Checklist](docs/CLOSEOUT_CHECKLIST.md)
- [Development Guide](DEVELOPMENT.md)
- [Contributing Guide](CONTRIBUTING.md)
- [Security Policy](SECURITY.md)
- [Support](SUPPORT.md)

## Repository Layout

- `include/`: core interfaces and tool headers
- `src/`: primary implementation
- `examples/`: CLI and integration examples
- `tests/`: unit and regression test sources
- `docs/`: current documentation
- `third_party/`: third-party dependencies and adapters

## 2026-03 Current Focus

Current iteration goal:

- make the existing tool layer more usable and predictable for real agent/runtime integration
- improve Windows UTF-8 and Unicode-path behavior
- reduce shell-backed tool fragility
- strengthen failure contracts and validation

Current iteration boundaries:

- do not expand the project by adding more tool categories just to increase tool count
- prefer hardening high-frequency tools over adding new features
- prefer shared infrastructure fixes over one-off patches
- document every significant behavior change before widening the implementation scope

Current priority order:

1. shared execution, quoting, and encoding reliability
2. high-frequency developer tools such as `execute_shell`, `run_tests`, `build_project`, `search_code`, `find_references`, and `git_*`
3. validation and documentation
4. lower-frequency environment-bounded tools

## Current Validation Note

In the current Windows/MSVC environment:

- `ctest --test-dir build -C Release --output-on-failure` currently passes `9/9`
- coverage includes smoke tests, the non-GTest shell-regression executable, and the GoogleTest unit targets
- `test_shell_regression_smoke` checks schema stability for `run_tests` / `build_project`, `install_package dry_run`, ffmpeg-style `%` escaping, non-zero exit propagation, and Unicode working-directory behavior
- `resize_image` was re-validated end to end with a locally generated ImageMagick sample
- `extract_video_frames` was re-validated end to end with a locally generated ffmpeg sample and now reports `frame_count`

## Local GTest Support

The project supports a local GoogleTest source tree via:

- `-DAGENT_TOOLCHAINS_GTEST_SOURCE_DIR=<path>`

If a compatible local GoogleTest source tree is available, the repository configuration can pick it up before attempting any network fetch.

Current validated result in this repository:

- a compatible local GoogleTest source tree was supplied during validation
- `ctest --test-dir build -C Release --output-on-failure` now passes `9/9`

## 2026-03-24 PowerShell and C++ Scenario Update

- `tool.exe` now supports `--params-stdin-base64` for shell-safe stdin transport when plain JSON stdin is unreliable under Windows PowerShell
- `execute_shell` now supports `working_dir`, which removes a common source of Windows quoting friction
- `execute_shell` failure messages now include captured command output when available
- a real end-to-end C++ scenario was validated under a Unicode-path scratch workspace
- that scenario used the project toolchain itself to write files, configure CMake, build targets, run `ctest`, and execute the built binary under a Unicode path

## 2026-03-24 Complex Dev Workflow Update

- a more complex real C++ bugfix workflow was validated under a Unicode-path scratch directory
- the workflow used the project toolchain itself for `write_file`, `search_code`, `find_references`, `read_file`, `edit_file`, `build_project`, `run_tests`, and `execute_shell`
- the scenario started from a failing test, used project tools to locate and patch the defect, then rebuilt and passed tests
- this scenario exposed and led to two additional tool fixes:
  - `search_code type=function` now matches C/C++ function-style symbols
  - `list_dir recursive=true` now reports correct `total_size` and respects recursive filtering rules

## 2026-03-24 Multi-Test C++ Workflow Update

- a more complex multi-target C++ project was validated through the toolchain under a Unicode-path scratch workspace
- the workflow used `write_file`, `search_code`, `find_references`, `read_file`, `edit_file`, `build_project`, `run_tests`, and `execute_shell`
- the scenario started from a failing targeted test, used tool-assisted diagnosis and repair, then reran only the affected CTest target before rerunning the full suite
- this workflow exposed and led to a fix for `run_tests pattern` under `framework=ctest`

## 2026-03-24 Cross-Tool Collaboration Update

- a real cross-tool workflow was validated under a Unicode-path scratch workspace
- the workflow covered repository initialization, branch creation, document creation/update/search, build/test, commit, log inspection, and final CLI execution
- this workflow exposed and led to several ergonomics fixes:
  - `docs_collab` now supports a repository-scoped `path`
  - `git_branch create` now works on unborn repositories
  - `git_diff` now reports untracked files during first-commit workflows
  - `execute_shell` now supports structured `program` + `args`