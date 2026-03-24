# Host Dependency Matrix

## Purpose

Many tools in this repository are intentionally host-dependent.
This document makes those boundaries explicit so adopters can decide what to install, what to expose, and what to leave disabled.

## Dependency Classes

### None or minimal host dependency

These tools mostly depend only on the compiled binary and the standard runtime environment:

- most `filesystem` tools
- most `text` tools
- `task_*`
- `short_memory`
- `kv_store`
- `list_tools`
- `describe_tool`
- `pipeline_execute`

### Standard OS capability dependency

These depend on platform behavior rather than third-party packages:

- `execute_shell`
- `get_env` / `set_env`
- `list_processes` / `kill_process`
- `background_execute` / `task_stop` / `task_output`
- `create_symlink`
- `chmod`

### External CLI dependency

These depend on host binaries being installed and callable:

- `format_code`: `clang-format`, `black`, `prettier`
- `lint_code`: `clang-tidy`, `pylint`, `eslint`
- `build_project`: `cmake`, `make`, `npm`, `cargo`
- `run_tests`: `pytest`, `jest`, `ctest`
- `install_package`: `pip`, `npm`, `apt`, `brew`
- `docker_exec`: Docker CLI / Docker engine
- `cloud_deploy`: `aws`, `az`, `gcloud`
- `cicd`: GitHub CLI / API tooling depending on deployment style

### Native library or optional package dependency

- `long_memory`: compatible `SQLite3`
- `sqlite_query`: compatible `SQLite3`
- `analyze_dataframe`: pandas
- `visualize_data`: matplotlib

### Media / document tool dependency

- `extract_pdf_text`: `pdftotext` or equivalent host command
- `ocr_image`: Tesseract OCR
- `resize_image`: ImageMagick or equivalent host tool
- `extract_video_frames`: ffmpeg
- `transcribe_audio`: Whisper-compatible host command or setup

### Service / credential dependency

- `email`: SMTP / IMAP configuration
- `chat`: webhook or chat endpoint configuration
- `calendar`: local JSON storage today, but still operationally stateful
- `docs_collab`: local Markdown storage today
- `project_mgmt`: local JSON storage today

## Windows Notes

Current validated Windows-specific observations:

- UTF-8 and Chinese CLI argument handling have been explicitly fixed
- `chmod` is intentionally not supported on Windows
- archive tools on Windows currently return controlled `NOT_IMPLEMENTED` results
- missing host tools should now produce controlled errors instead of fake success for several critical wrappers

## Deployment Advice

Do not expose host-dependent tools just because they compile.
Instead:

1. verify the host dependency exists
2. verify the error path is acceptable
3. add the tool only to the profile that actually needs it
4. document that dependency in the integrating system
## Current Validation Addendum

Recent validation-specific observations:

- `install_package` now supports a safe `dry_run` mode that is useful for integration testing and agent planning
- `install_package manager=auto` now resolves to the first supported manager found on the host, but callers should still prefer an explicit manager when package ecosystems are ambiguous
- on the current Windows host, `pip` and `npm` are available, while `pandas`, `matplotlib`, `clang-format`, `clang-tidy`, and `docker` are not available in the tested environment
- the corresponding host-dependent tools now return controlled, direct dependency failures instead of misleading success payloads
## Current Validation Addendum 2

Additional environment observations from the latest validation round:

- `CHAT_WEBHOOK_URL`, `SMTP_*`, and `GITHUB_*` configuration remain mandatory for the communication/external service wrappers
- on the current Windows host, `wmic` is not available, so `monitoring metrics` now returns a direct host-command failure instead of fabricated metric values
- this is the intended direction for host-bounded tools: explicit and honest failure over ambiguous success
## Current Validation Addendum 3

A Windows-specific monitoring improvement has now been validated:

- `monitoring metrics` no longer depends only on `wmic`
- on the current Windows host, it successfully falls back to PowerShell/CIM and returns real metric values
- this is the current preferred behavior for host-bounded wrappers: use a reasonable local fallback when one exists, and only then fail explicitly
## 2026-03-24 Host Validation Note

- current Windows host validation confirmed `magick` is available and `resize_image` works end to end
- current Windows host validation confirmed `ffmpeg` is available and `extract_video_frames` works end to end
- these validations were executed through the project CLI itself rather than by calling the host tools directly from outside the toolchain