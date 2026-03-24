# CLI Usage

## Command Forms

### Human-readable inventory

```bash
build/Release/tool.exe --list
```

### Machine-readable inventory

```bash
build/Release/tool.exe list_tools
```

### Schema for one tool

```bash
build/Release/tool.exe describe_tool name=read_file
```

### Execute one tool with inline parameters

```bash
build/Release/tool.exe <tool_name> key1=value1 key2=value2
```

### Execute one tool with a JSON params file

```bash
build/Release/tool.exe <tool_name> --params-file params.json
```

### Execute one tool with JSON params from stdin

```bash
build/Release/tool.exe <tool_name> --params-stdin
```

## Examples

```bash
build/Release/tool.exe read_file path=README.md
build/Release/tool.exe list_dir path=. recursive=true
build/Release/tool.exe write_file path=demo.txt content="hello"
build/Release/tool.exe write_file path=demo.py content=@text:snippet.py
build/Release/tool.exe write_binary path=copy.bin format=base64 data=@base64:payload.bin
```

## Parameter Parsing Rules

The CLI applies parameters in this order:

1. `--params-file`
2. `--params-stdin`
3. inline `key=value` arguments

Later sources override earlier ones.

For inline `key=value` arguments, the CLI tries to parse each `value` as JSON first.

Examples:

- `recursive=true` -> boolean
- `count=3` -> number
- `data={"x":1}` -> object
- `steps=[{"tool":"get_time","params":{}}]` -> array
- `content=hello` -> string fallback when JSON parsing fails

## File-Backed Parameter Sources

Inline parameter values also support file-backed payload loading:

- `@text:path` / `@utf8:path`: read a UTF-8 text file as a string
- `@json:path`: read and parse a JSON file
- `@hex:path`: read a file and encode it as hex
- `@base64:path`: read a file and encode it as base64
- `@@literal`: escape a leading `@`

Examples:

```bash
build/Release/tool.exe write_file path=script.py content=@text:script_template.py
build/Release/tool.exe query_json path=config.json query=@json:query.json
build/Release/tool.exe write_binary path=payload.bin format=hex data=@hex:payload.bin
```

## Success Contract

On success:

- exit code is `0`
- stdout is the raw tool payload JSON
- stderr is empty

Example:

```json
{
  "name": "AGENT_TOOLCHAINS_UNICODE",
  "value": "value-release-build"
}
```

## Failure Contract

On failure:

- exit code is non-zero
- stderr is `Error: ERROR_CODE: message`
- stdout is usually empty

Example:

```text
Error: INVALID_PARAMS: Missing required parameter: path
```

## Discovery-First Workflow

For external scripts or agent runtimes, use this sequence:

1. `tool.exe list_tools`
2. `tool.exe describe_tool name=<tool>`
3. execute the tool with validated arguments

This is more reliable than hardcoding stale docs.

## Windows Notes

- the CLI entry point uses wide-character arguments
- console output is configured for UTF-8
- Unicode arguments, Unicode paths, and Unicode environment variable names are supported in the current validated Windows build
- for long multiline payloads on Windows shell, prefer `--params-file` or file-backed sources such as `@text:path`
- `--params-stdin` is best when your agent runtime controls stdin bytes directly and can send UTF-8 JSON explicitly

## Related Docs

- [API_REFERENCE.md](../API_REFERENCE.md)
- [LLM_AGENT_INTEGRATION.md](LLM_AGENT_INTEGRATION.md)

## Windows Unicode and Multi-Config Examples

```bash
build/Release/tool.exe execute_shell command="cd /d <workspace-with-unicode-path> && python -m tracker.cli summary --path expenses.json"
build/Release/tool.exe run_tests framework=ctest path=build config=Release
build/Release/tool.exe build_project path=. build_system=cmake config=Release target=tool
```

Notes:

- `execute_shell`, `run_tests`, and `build_project` are now validated on Windows with Unicode paths.
- `run_tests` and `build_project` accept an optional `config` parameter for multi-config generators such as Visual Studio.
- A real multi-file scenario was validated under a Unicode-path external workspace, including Unicode CLI arguments and UTF-8 file content.

## 2026-03-24 Stdin and Working Directory Update

New CLI behavior validated in the current Windows environment:

- `--params-stdin-base64` is now supported for ASCII-safe stdin transport
- this path is useful when a caller must cross Windows PowerShell native-command pipe encoding boundaries
- `execute_shell` now accepts an optional `working_dir` parameter
- `execute_shell` now includes captured output in failure messages when a command exits non-zero

Practical recommendation order for Windows callers:

1. `--params-file`
2. `--params-stdin-base64`
3. `--params-stdin` when the runtime controls UTF-8 bytes directly
4. inline `key=value` only for short payloads

Validated example:

```bash
build/Release/tool.exe execute_shell command="text_stats_cli.exe ..\\..\\sample.txt" working_dir=<workspace-with-unicode-path>\\build\\Release
```

## 2026-03-24 Development Workflow Example

A validated development-style workflow in the current Windows environment now looks like this:

1. `write_file` to create or replace source files
2. `search_code` to find candidate functions or classes
3. `find_references` to inspect where a symbol is used
4. `read_file` to inspect the current implementation
5. `edit_file` for a precise replacement
6. `build_project` to rebuild only the affected target
7. `run_tests` to confirm the regression is fixed
8. `execute_shell` with `working_dir` to run the built binary

Notes:

- `search_code type=function` is now usable for C and C++ function-style symbols instead of only Python/JS-style keywords
- `list_dir recursive=true` now reports accurate `total_size` and applies `pattern` / `include_hidden` consistently while still traversing nested directories

## 2026-03-24 Targeted CTest Workflow

The current `run_tests` behavior on Windows now supports targeted CTest reruns through the existing `pattern` parameter.

Example:

```bash
build/Release/tool.exe run_tests framework=ctest path=<workspace-build-dir> config=Release pattern=board_ready
```

Notes:

- for `framework=ctest`, `pattern` now maps to `ctest -R <pattern>`
- this makes iterative fix-and-rerun loops much smoother in multi-test C++ projects
- the behavior is covered by automated regression in `test_shell_regression_smoke`

## 2026-03-24 Cross-Tool Collaboration Workflow

The current Windows validation now covers a full `docs_collab + git + build/test + execute_shell` workflow.

Practical notes:

- `docs_collab` now accepts `path` so documents can be created and searched inside the target repository instead of the caller's current process directory
- `git_branch action=create` now works on an unborn repository by creating and checking out an orphan branch
- `git_diff` now reports untracked files when normal diff output is empty, which is important during first-commit workflows
- `execute_shell` now supports structured `program` + `args` input when manual quoting would be awkward

Example:

```bash
build/Release/tool.exe execute_shell program=note_stats_cli.exe args='["..\\..\\docs\\Sprint Notes.md"]' working_dir=<workspace-with-unicode-path>\\build\\Release
```