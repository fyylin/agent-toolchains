# Tool Maturity Matrix

## Purpose

This document separates two questions that are often mixed together:

1. Is a tool implementation mature enough to trust as part of the current project?
2. Should that tool be exposed to a real agent by default?

Those are not the same thing.
A tool can be technically mature but still be high-risk to expose widely.

## Maturity Levels

### `production-ready`

Meaning:

- validated in the current close-out pass
- behavior is relatively stable and contract-driven
- no known soft-failure behavior in the current validation set
- suitable as part of a serious local agent stack if you still apply your own allowlist and policy layer

Representative examples:

- `read_file`, `write_file`, `edit_file`, `list_dir`
- `query_json`, `edit_json`, `validate_json`
- `get_env`, `set_env`, `get_sysinfo`, `execute_shell`
- `short_memory`, `kv_store`, `background_execute`, `task_output`, `task_stop`
- `search_code`, `find_references`, `parse_code`
- `list_tools`, `describe_tool`, `pipeline_execute`

### `experimental`

Meaning:

- implementation exists and can be useful
- behavior is less battle-tested or less representative of a broad production environment
- often good enough for local workflows or prototyping, but not something to over-promise publicly

Representative examples:

- `create_symlink`
- `watch_file`
- `calendar`, `docs_collab`, `project_mgmt`
- `permission_ctrl`, `audit_log`
- `planner`, `critic`, `reflector`, `router`

### `environment-bounded`

Meaning:

- usefulness depends heavily on host capabilities, third-party binaries, or optional libraries
- these tools may still be valuable, but they should be documented and deployed as conditional capabilities

Representative examples:

- `format_code`, `lint_code`, `build_project`, `run_tests`
- `install_package`, `docker_exec`
- `extract_pdf_text`, `ocr_image`, `resize_image`, `extract_video_frames`, `transcribe_audio`
- `analyze_dataframe`, `visualize_data`
- `long_memory`, `browser_automation`
- `email`, `chat`, `cloud_deploy`, `cicd`

## Current Counts

Based on the current repository classification:

- `production-ready`: 67
- `experimental`: 9
- `environment-bounded`: 25

## Important Interpretation Notes

- `production-ready` does not mean “safe to expose without review”
- `environment-bounded` does not mean “bad” or “broken”
- this matrix is a deployment aid, not a marketing table

## Recommended Use

- use [profiles/core-safe.json](profiles/core-safe.json) for conservative agent exposure
- use [profiles/developer-local.json](profiles/developer-local.json) for stronger local developer workflows
- use [profiles/full-host.json](profiles/full-host.json) only when you control the machine and understand the host dependencies

## Machine-Readable Companion

A machine-readable summary is also available:

- [maturity-summary.json](profiles/maturity-summary.json)
## Current Hardening Policy

During the current iteration, tool maturity upgrades should follow these rules:

- do not mark a tool as more mature just because it compiles
- prefer real scenario validation over inventory-style counting
- if a class of tools shares the same shell or encoding weakness, fix the shared layer first
- if a tool depends on host binaries or external services, keep that dependency explicit in docs and validation notes
- when a tool contract changes, update both usage docs and status docs in the same iteration
## 2026-03-24 Validation Note

- `resize_image` and `extract_video_frames` were both validated successfully on the current Windows host
- they still remain `environment-bounded` because their usefulness depends on host binaries (`magick`, `ffmpeg`), not because the current implementation is known-broken
- the current multimodal validation also confirmed the shared Windows shell escaping fix for ffmpeg-style `%` output patterns