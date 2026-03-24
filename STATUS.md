# Agent Toolchains Status

**Date**: 2026-03-24  
**Status Basis**: Current repository contents, validated runtime results, and the primary documentation in this release snapshot  
**Project Phase**: Ongoing quality hardening

## Current Summary

- the default CLI currently exposes **101 tools**
- the canonical build directory is `build`
- the `build` directory has completed Windows / MSVC `Release` compilation
- real execution coverage has been completed for `101/101` registered tools
- large-scale stress validation completed `6` full sweeps plus `8` burst/stateful flows, with the closeout result `Ready for closeout: yes`
- there are currently no known `soft_failure` cases
- `format_code` and `install_package` now return real host-command failures instead of success-shaped JSON on failure
- `background_execute` and `task_stop` were fixed for Windows blocking behavior when long-running tasks capture output
- Windows Unicode arguments, environment variables, and paths were validated with real runs
- if local `GTest` is unavailable, `ctest` still runs smoke tests; if you want automatic fetch, pass `-DAGENT_TOOLCHAINS_FETCH_GTEST=ON`

## Validated Areas

### Build and Minimal Regression

- `cmake -S . -B build -G "Visual Studio 17 2022" -A x64` succeeded
- `cmake --build build --config Release --parallel` succeeded
- `build\Release\tool.exe --list` succeeded and returned `101` registered tools
- `build\Release\tool.exe set_env name=AGENT_TOOLCHAINS_UNICODE value=value-release-build` succeeded
- `ctest --test-dir build -C Release --output-on-failure` succeeded and passed `9/9`

### CLI Runtime Coverage

- primary smoke batch: `64` passed, `0` failed
- second batch: `25` cases, `16` succeeded, `9` controlled errors, `0` soft failures
- third batch: `12` cases, `3` succeeded, `9` controlled errors, `0` soft failures
- fourth batch: `5` cases, `3` succeeded, `2` controlled errors, `0` soft failures
- combined result: all `101/101` registered tools were exercised at least once

### Large-Scale Stress Validation

- the host machine produced local mass-stress summary reports and JSON artifacts
- `6` full sweeps, for a total of `606` tool invocations
- `8` burst/stateful flows all passed
- `0` flaky tools, `0` full-sweep real issues, `0` burst failures
- final summary: `Ready for closeout: yes`

## Issues Found and Fixed in Real Tasks

While using the project toolchain itself to generate an external `snake_game.py` task, this validation round confirmed and fixed two issues:

1. `write_file` could be truncated or quote-broken when long multi-line source code was passed directly through CLI `key=value` shell arguments
2. the `write_binary format=base64` path did not fully match the published schema / documentation and could corrupt output files

After the fix:

- the CLI supports `--params-file`, `--params-stdin`, and file payload forms such as `@text:`, `@json:`, `@hex:`, and `@base64:`
- `write_binary` now correctly supports both `hex` and `base64` in line with the schema
- the same real task chain was revalidated successfully: `snake_game.py` could be written, read, compiled, and imported successfully
- under Windows PowerShell, long Unicode JSON payloads are still best sent through `--params-file` or `@text:path`

## Current Risks

1. environment-bounded tools still depend heavily on host capabilities such as Docker, cloud CLIs, `clang-format`, pandas/matplotlib, ffmpeg, and mail configuration
2. `browser_automation` is still not a full browser automation abstraction
3. `long_memory` should only be treated as available when a compatible SQLite3 environment is detected
4. if older phase notes are preserved elsewhere, they should be explicitly marked historical and not mixed with current status material

## Closeout View

The project has moved well beyond "it builds and lists tools" into a state where the canonical `build` directory compiles, all registered tools have been executed for real at least once, failure paths are more honest, and Unicode support is materially stronger on Windows.

Remaining work is not basic finish-up anymore. It is release-grade validation in environments with the full external dependency set and, when needed, deeper verification of `GTest` unit coverage together with final repository hygiene.

## 2026-03-24 Additional Quality Notes

- core Windows shell-backed tools are now significantly more usable under Unicode paths because the shared execution path no longer depends on a fragile narrow-character `_popen/system` chain
- Windows command escaping now covers `cmd` metacharacters that previously broke regex-style arguments used by tools such as `search_code`
- git-oriented tools now fail loudly on real git errors instead of quietly returning empty output
- `docs_collab` now truly supports `update` and handles UTF-8 document paths more safely
- new GTest regression sources were added, but the current environment could not fetch GoogleTest from GitHub during CMake configure

## 2026-03 Phase Guardrails

This phase is a quality pass, not a scope-expansion pass.

Rules now in effect:

- keep the project focused on becoming a reliable agent tool layer
- improve the current tools before introducing more tool surface area
- treat Windows UTF-8, Unicode paths, quoting, and failure reporting as first-class requirements
- sync documentation before moving from one hardening batch to the next
- prefer grouped, reusable fixes that make multiple tools better at once

Current next-wave focus:

- remaining high-frequency shell-backed tools
- environment-bounded tools that are part of normal developer workflows
- regression coverage for shell behavior and schema stability

## 2026-03-24 High-Frequency Batch 2 Status

- `format_code`, `lint_code`, `docker_exec`, and `api_query` have now been moved onto the shared shell execution path
- `api_query` was validated successfully against a local `file:///...` target
- in the current environment, `clang-format`, `clang-tidy`, and `docker` are not installed, and the corresponding tools now return direct command-not-found failures instead of silent or misleading success
- this batch stayed within the current phase boundary: improve existing high-frequency tools first, do not widen scope

## 2026-03-24 Regression Automation Status

- a non-GTest regression executable has been added for key shell behavior
- the current environment still lacks GoogleTest, but it no longer blocks regression coverage for the most important shell-path and schema cases
- current `ctest --test-dir build -C Release --output-on-failure` result is `6/6` passing tests

## 2026-03-24 Install and Data Tool Status

- `install_package` now supports `dry_run` and a usable `manager=auto` path
- in the current host environment, `install_package manager=auto` resolves to `pip`
- `analyze_dataframe` and `visualize_data` now fail transparently with real Python dependency errors instead of opaque execution failures
- current `ctest --test-dir build -C Release --output-on-failure` result remains `6/6` passing tests after this batch

## 2026-03-24 Local GTest Status

- local GoogleTest source support is now wired into CMake through `AGENT_TOOLCHAINS_GTEST_SOURCE_DIR`
- the repository build can auto-use a compatible local GoogleTest source tree when present
- the full current test suite now passes `9/9` in this environment

## 2026-03-24 Communication and External Tool Status

- `chat`, `email`, `cicd`, and `cloud_deploy` now fail more honestly on missing configuration or host command issues
- `monitoring health` works in the current environment
- `monitoring metrics` now reports the real `wmic` host limitation on the current Windows machine instead of returning misleading values
- current `ctest --test-dir build -C Release --output-on-failure` result remains `9/9`

## 2026-03-24 Monitoring Status

- `monitoring metrics` is now usable on the current Windows machine even though `wmic` is unavailable
- the tool currently falls back to PowerShell/CIM and reports `source=powershell`
- full `ctest --test-dir build -C Release --output-on-failure` remains `9/9`

## 2026-03-24 Multimodal and Regression Status

- repaired the last broken shell-regression source and kept it ASCII-safe with Unicode escape literals so Unicode-path coverage does not depend on editor encoding behavior
- `test_shell_regression_smoke` now covers `install_package dry_run`, ffmpeg-style `%` patterns, non-zero exit propagation, and Unicode working directories
- `extract_video_frames` now reports `frame_count` on success
- the Windows `%` escaping bug was confirmed by a real ffmpeg frame-pattern scenario and fixed in the shared shell escaping path
- `resize_image` was re-validated through the project CLI with a generated ImageMagick sample
- `extract_video_frames` was re-validated through the project CLI with a generated ffmpeg sample and returned `frame_count=2`
- full `ctest --test-dir build -C Release --output-on-failure` remains `9/9`

## 2026-03-24 PowerShell and C++ Workflow Status

- a real C++ scenario exposed that Windows PowerShell native-command stdin is still awkward for direct JSON payloads with Unicode paths
- the CLI now supports `--params-stdin-base64` as an ASCII-safe stdin transport for this case
- `execute_shell` now supports `working_dir` so callers do not need to inline `cd` into every command
- `execute_shell` now returns captured failure output in its error message for non-zero exits
- the shell regression suite now also covers `--params-stdin-base64` through a real PowerShell pipe
- the updated workflow was validated end to end in a Unicode-path scratch workspace
- full repository `ctest --test-dir build -C Release --output-on-failure` remains `9/9`

## 2026-03-24 Complex Dev Workflow Status

- a real multi-step C++ bugfix workflow has now been validated through the project CLI in a Unicode-path scratch directory
- the workflow covered source creation, failing-test diagnosis, symbol search, reference search, precise source edit, target rebuild, test rerun, and binary execution
- `search_code type=function` was found to be too narrow for C/C++ code during this scenario and has been fixed
- `list_dir recursive=true` was found to misreport `total_size` and to apply recursive filtering inconsistently during this scenario and has been fixed
- full repository `ctest --test-dir build -C Release --output-on-failure` remains `9/9`

## 2026-03-24 Multi-Test Workflow Status

- a real multi-test C++ workflow has now been validated through the project CLI in a Unicode-path scratch directory
- `run_tests framework=ctest pattern=...` was found to ignore the pattern during this workflow and has been fixed
- the updated workflow now supports a realistic loop of: failing test -> symbol search -> reference search -> precise edit -> targeted rerun -> full rerun -> CLI verification
- automated regression coverage now includes the CTest pattern path as well
- full repository `ctest --test-dir build -C Release --output-on-failure` remains `9/9`

## 2026-03-24 Cross-Tool Collaboration Status

- a full cross-tool workflow has now been validated through the project CLI in a Unicode-path scratch repository
- `docs_collab` originally had no repository-scoped path parameter during this workflow and has been fixed
- `git_branch create` originally failed on an unborn repository during this workflow and has been fixed
- `git_diff` originally returned an empty result during first-commit workflows with only untracked files and now reports those files explicitly
- `execute_shell` now supports structured `program` + `args`, which removes another common quoting pain point in cross-tool workflows
- full repository `ctest --test-dir build -C Release --output-on-failure` remains `9/9`