# Closeout Checklist

## Goal

Use this checklist before declaring the current snapshot ready for final open-source handoff or release packaging.

## Current Snapshot

- Build directory is standardized to `build`
- Windows / MSVC `Release` build succeeds
- `ctest --test-dir build -C Release --output-on-failure` currently passes `9/9`
- Mass stress validation passed:
  - `6` full sweeps
  - `606` full tool invocations
  - `8` burst/stateful flows
  - `0` flaky tools
  - `0` full-sweep real issues
  - `0` burst failures
- Mass stress report and JSON artifacts exist in the host-local validation workspace

## Must Keep True

- `build/Release/tool.exe --list` still reports `101` tools
- Chinese paths, Chinese arguments, and UTF-8 text remain usable on Windows
- shell-backed tools fail honestly when host dependencies are missing
- controlled-failure tools are not marketed as universally available production capabilities
- no new language runtime is introduced into the repository implementation path

## Release Readiness Checklist

### Code and Build

- [ ] Re-run `cmake --build build --config Release --parallel`
- [ ] Re-run `ctest --test-dir build -C Release --output-on-failure`
- [ ] Confirm `build/Release/tool.exe --list` works and output encoding is readable
- [ ] Confirm `tool.exe --list` still reports `101` registered tools

### Real Validation

- [ ] Re-run the full stress harness if core tool execution paths changed
- [ ] Re-run the mass stress harness if stateful tools or CLI transport changed
- [ ] Re-check one Chinese-path real scenario end to end
- [ ] Re-check one multi-step developer workflow scenario end to end

### Documentation

- [ ] README reflects the latest tested counts and current boundaries
- [ ] STATUS reflects the latest closeout conclusion
- [ ] FINAL_TEST_REPORT reflects the latest `ctest` and mass-stress results
- [ ] CHANGELOG includes the last hardening batch
- [ ] docs do not claim unsupported production guarantees

### Open-Source Hygiene

- [ ] Remove or relocate any host-specific scratch paths that should not be treated as public docs
- [ ] Decide whether optional vendored third-party source snapshots should stay out of version control
- [ ] Confirm no secrets, tokens, or local machine credentials are present
- [ ] Confirm license, contributing, security, and support docs are still accurate
- [ ] Confirm any historical or superseded documents are clearly separated from current guidance

### Optional Before Public Tagging

- [ ] Re-run validation on a second Windows machine or clean VM
- [ ] Re-run validation on at least one non-Windows host if cross-platform claims will be emphasized
- [ ] Add or refresh a release note summarizing validated capabilities and known boundaries

## Not a Closeout Blocker by Itself

- environment-bounded tools returning honest controlled failures
- optional `GTest` fetch path not being exercised in every local run
- historical or superseded documents keeping old milestone language, as long as they are clearly marked historical
