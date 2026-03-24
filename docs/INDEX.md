# Documentation Index

## Purpose

This file is the canonical documentation map for public open-source readers.

If you are not sure where to start, start here.

## Primary Entry Points

- [README.md](../README.md): project overview, current validated state, and top-level links
- [QUICK_START.md](QUICK_START.md): fastest build-and-run path
- [BUILD.md](BUILD.md): build and test details
- [API_REFERENCE.md](../API_REFERENCE.md): current public integration contract

## Tool Documentation

- [TOOLS.md](TOOLS.md): high-level tool inventory and category map
- [CLI_USAGE.md](CLI_USAGE.md): practical CLI invocation patterns
- [HOST_DEPENDENCIES.md](HOST_DEPENDENCIES.md): host binaries, services, and optional dependencies
- [TOOL_MATURITY.md](TOOL_MATURITY.md): maturity and deployment guidance
- [DEPLOYMENT_PROFILES.md](DEPLOYMENT_PROFILES.md): recommended tool exposure profiles

## Integration and Development

- [LLM_AGENT_INTEGRATION.md](LLM_AGENT_INTEGRATION.md): model and agent integration guidance
- [ARCHITECTURE.md](ARCHITECTURE.md): compact architecture notes
- [../DEVELOPMENT.md](../DEVELOPMENT.md): development workflow and adding tools
- [../CONTRIBUTING.md](../CONTRIBUTING.md): contributor guidance

## Validation and Release Prep

- [../STATUS.md](../STATUS.md): current repository status snapshot
- [../FINAL_TEST_REPORT.md](../FINAL_TEST_REPORT.md): consolidated validation report
- [CLOSEOUT_CHECKLIST.md](CLOSEOUT_CHECKLIST.md): release-prep checklist
- [../CHANGELOG.md](../CHANGELOG.md): change history

## Historical or Planning Notes

These files are kept for context, but they are not the primary public-facing source of truth:

- [DESIGN.md](DESIGN.md)

## How To Learn One Tool End To End

For a specific tool:

1. Run `build/Release/tool.exe describe_tool name=<tool>`
2. Read [CLI_USAGE.md](CLI_USAGE.md) for invocation style
3. Read [HOST_DEPENDENCIES.md](HOST_DEPENDENCIES.md) for host requirements
4. Read [TOOL_MATURITY.md](TOOL_MATURITY.md) for deployment expectations
5. Use [DEPLOYMENT_PROFILES.md](DEPLOYMENT_PROFILES.md) if you need a curated allowlist
