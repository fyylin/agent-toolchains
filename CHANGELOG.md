# Changelog

All notable changes to this project should be documented in this file.

## [Unreleased] - 2026-03-24

### Added

- native C++ example target `profiled_usage` for profile-driven integration walkthroughs
- native C++ validation target `validate_profiles` for checking `docs/profiles/*.json` against the current builtin registry
- always-available CTest smoke tests for `tool`, `basic_usage`, `profiled_usage`, and profile validation
- safer CLI payload transport via `--params-file`, `--params-stdin`, and file-backed inline sources such as `@text:` / `@base64:`

### Changed

- `BUILD_TESTING=ON` now keeps `ctest` useful even when local `GTest` is unavailable
- CMake now exposes `AGENT_TOOLCHAINS_FETCH_GTEST` as an opt-in FetchContent fallback instead of forcing system-preinstalled `GTest`
- public docs now point to native C++ integration examples instead of mixing in extra in-repo language examples
- `write_binary` now actually honors both advertised formats: `hex` and `base64`
- real snake-game generation scenario is now validated through the project toolchain itself
- `background_execute` now normalizes Windows `cmd /c ...` and `cmd.exe /c ...` inputs so agent callers do not hit double-wrapped shell behavior
- the mass-stress harness now uses direct UTF-8 process pipes instead of `cmd.exe` redirection wrappers for burst/stateful flows
## [v1.0.0] - 2026-03-23

### Added

- `ToolRegistry::generate_openai_tools()` for direct OpenAI `tools`-format descriptor generation
- dedicated public-facing integration docs for CLI and LLM / agent usage
- standard open-source repository docs: contributing, security, support, and code of conduct

### Changed

- official build directory normalized to `build`
- top-level and `docs/` content rewritten to match the actual current runtime state
- README updated to position the project as an Agent tool-layer foundation rather than a tool-count milestone

### Fixed

- Windows UTF-8 / Chinese handling in CLI entry and several runtime paths
- `short_memory`, `kv_store`, and background-task state across separate CLI invocations
- `background_execute` / `task_stop` blocking behavior on Windows when output is captured
- `format_code` and `install_package` now return real errors when external commands fail
- `list_processes` now converts Windows process names to UTF-8 instead of lossy narrow conversion

### Verified

- official `build` directory configured and compiled on Windows / MSVC
- `101/101` registered tools exercised at least once across the final validation batches
- current known validated Windows CLI build has no known soft-failure cases

## Pre-release Baseline - 2026-03-22

### Initial baseline

- core registry / executor / CLI structure
- initial built-in tool set across filesystem, system, network, text, git, code, and task categories

## 2026-03-24 Additional Updates

- added a shared Windows Unicode-safe shell execution path for `execute_shell`, `run_tests`, and `build_project`
- added optional `config` support to `run_tests` and `build_project` for multi-config CMake/CTest workflows
- validated a multi-file `Budget Tracker` scenario under `<unicode-test-workspace>` using the project toolchain itself
- confirmed Chinese paths, Chinese command arguments, and UTF-8 file content round-trip correctly in the validated scenario
## 2026-03-24 Tool Usability Hardening

- hardened Windows shell escaping so regex-heavy commands such as `search_code` no longer break on `cmd` metacharacters like `|` and `()`
- simplified the Windows wide-character shell execution path to avoid nested `cmd /c` quoting bugs
- migrated additional tools onto the shared shell execution helper: `search_code`, `find_references`, `git_status`, `git_diff`, `git_commit`, `git_log`, `git_branch`, `web_fetch`, `http_request`, `docs_collab`
- tightened git tool error handling so command failures now surface as tool errors instead of silent empty output
- completed the missing `docs_collab update` action and added UTF-8-safe filesystem path handling for document ids and titles
- validated git and docs workflows in Chinese-path scratch directories using the built project toolchain itself
- added GTest-based regression sources for shell-related behavior; automatic fetch remains blocked in the current environment because GitHub access failed during CMake FetchContent
## 2026-03-24 High-Frequency Tool Hardening Batch 2

- moved `format_code`, `lint_code`, `docker_exec`, and `api_query` onto the shared shell execution path
- aligned these tools with the same Windows Unicode and quoting behavior used by the already-hardened shell-backed tools
- confirmed `api_query` can successfully read a local `file:///...` target through `curl`
- confirmed `format_code`, `lint_code`, and `docker_exec` now surface honest command-not-found failures when the host environment lacks `clang-format`, `clang-tidy`, or `docker`
- kept this batch scoped to high-frequency developer workflow tools instead of expanding the tool surface
## 2026-03-24 Regression Coverage Without GTest

- added `tests/test_shell_regression_smoke.cpp`, a lightweight non-GTest regression executable
- wired `test_shell_regression_smoke` into `ctest` so the current environment can validate key shell behavior automatically even when GTest is unavailable
- current `ctest --test-dir build -C Release --output-on-failure` result is now `6/6` passing tests in this environment
## 2026-03-24 Install and Data Tool Hardening

- added `dry_run` support to `install_package`
- made `install_package manager=auto` select the first supported package manager available on the host instead of failing immediately
- moved `install_package`, `analyze_dataframe`, and `visualize_data` onto the shared shell execution path
- validated `install_package` dry-run output for both auto-selected `pip` and explicit global `npm`
- confirmed `analyze_dataframe` and `visualize_data` now return direct Python dependency failures when `pandas`/`matplotlib` are missing
## 2026-03-24 Local GTest Integration

- added `AGENT_TOOLCHAINS_GTEST_SOURCE_DIR` so CMake can use a local GoogleTest source tree without network access
- configured the repository to automatically use `external/googletest-main` when present
- validated the full current test suite with local GoogleTest enabled
- current `ctest --test-dir build -C Release --output-on-failure` result is now `9/9` passing tests
## 2026-03-24 Communication and External Tool Hardening

- moved `chat`, `email`, `cicd`, and `cloud_deploy` onto the shared shell execution path
- tightened their configuration-missing and command-failure behavior so they now return direct tool errors instead of silent success booleans
- improved `monitoring` so `health` remains lightweight while `metrics` now reports real host-command failures instead of producing misleading placeholder numbers
- validated config-missing behavior for `chat`, `email`, and `cicd`
- validated invalid-provider handling for `cloud_deploy`
- validated `monitoring health` success and `monitoring metrics` honest host-command failure on the current Windows machine
## 2026-03-24 Monitoring Windows Fallback

- added a PowerShell/CIM fallback for `monitoring metrics` when `wmic` is not available
- validated `monitoring action=metrics` successfully on the current Windows machine with `source=powershell`
- full test suite remains `9/9` passing after the monitoring improvement
## 2026-03-24 Multimodal Validation and Shell Regression Repair

- repaired the final damaged `extract_video_frames` source and kept the success payload explicit with `frame_count`
- rewrote `tests/test_shell_regression_smoke.cpp` cleanly so regression coverage no longer depends on fragile source-file encoding for Chinese literals
- confirmed the Windows `%` escaping fix with a real ffmpeg `frame_%04d.png` extraction scenario
- re-validated `resize_image` end to end with a generated ImageMagick sample
- re-validated `extract_video_frames` end to end with a generated ffmpeg sample and verified `frame_count=2`
- full `ctest --test-dir build -C Release --output-on-failure` remains `9/9`
## 2026-03-24 PowerShell Stdin and Execute Shell Ergonomics

- added `--params-stdin-base64` for ASCII-safe stdin transport across Windows shell encoding boundaries
- improved CLI stdin normalization on Windows for UTF-8 BOM, UTF-16, and ANSI-like pipe input
- added `working_dir` support to `execute_shell`
- `execute_shell` now includes captured output in failure messages when a command exits non-zero
- validated a real end-to-end C++ scenario under `D:\CodexHome\scratch\agent_toolchains_cpp_unicode_scenario_v2`
- full `ctest --test-dir build -C Release --output-on-failure` remains `9/9`
## 2026-03-24 Complex C++ Development Workflow Hardening

- validated a more complex real C++ bugfix workflow through the project CLI under a Chinese-path scratch directory
- fixed `search_code type=function` so it now finds C/C++ function-style symbols instead of only keyword-prefixed definitions
- fixed `list_dir recursive=true` so `total_size`, `pattern`, and `include_hidden` now behave consistently during recursive traversal
- added regression coverage for C++ `search_code` function matching
- added regression coverage for recursive `list_dir` filtering and size accounting
- full `ctest --test-dir build -C Release --output-on-failure` remains `9/9`
## 2026-03-24 Multi-Test CTest Workflow Hardening

- fixed `run_tests framework=ctest pattern=...` so it now maps to `ctest -R <pattern>` instead of ignoring the filter
- added regression coverage for targeted CTest reruns in `test_shell_regression_smoke`
- validated a more complex multi-target C++ workflow under `D:\CodexHome\scratch\agent_toolchains_sprint_board_unicode_v1`
- the validated workflow included targeted reruns, precise source edits, full reruns, and CLI output verification under a Chinese path
- full `ctest --test-dir build -C Release --output-on-failure` remains `9/9`
## 2026-03-24 Cross-Tool Collaboration Hardening

- added repository-scoped `path` support to `docs_collab`
- fixed `git_branch action=create` on unborn repositories by creating and checking out an orphan branch when no commit exists yet
- improved `git_diff` so unstaged inspection now reports untracked files in first-commit workflows
- added structured `program` + `args` support to `execute_shell`
- added regression coverage for `docs_collab` path scoping, unborn-repo branch creation, untracked `git_diff`, and structured `execute_shell`
- validated a full cross-tool collaboration workflow under `D:\CodexHome\scratch\agent_toolchains_collab_flow_unicode_v3`
- full `ctest --test-dir build -C Release --output-on-failure` remains `9/9`
