# Security Policy

## Supported State

The current maintained public state is the latest `v2.x` line represented by the repository head and its documented `build/` workflow.

Because this project includes many environment-bounded tools, security reports should distinguish between:

- actual vulnerabilities in the codebase
- expected behavior when external host tools are missing or misconfigured
- intentionally exposed high-capability tools such as shell, file, process, or network primitives

## Reporting a Vulnerability

Please do **not** open a public issue first for a serious security problem.

Instead, report privately to the maintainers with:

- affected version or commit
- operating system and build environment
- reproduction steps
- expected impact
- whether the issue requires host misconfiguration or works in a default setup

If you do not yet have a private reporting address for this repository, open a minimal public issue asking for a private contact path without disclosing exploit details.

## What Counts as Security-Relevant Here

Examples:

- uncontrolled command injection beyond the intended tool contract
- path traversal that escapes expected file boundaries without user intent
- privilege boundary bypass inside the tool layer
- sensitive data leakage through logging or tool metadata
- broken input validation that makes model-driven execution unsafe in unintended ways

## What Usually Does Not Count

Examples:

- a dangerous tool doing what it explicitly claims to do
- controlled errors caused by missing Docker / SQLite / `clang-format` / cloud CLIs
- model misuse caused by exposing too many tools to an agent without an allowlist

## Deployment Guidance

If you are embedding this project into a real agent system:

- expose only the subset of tools you actually need
- treat `execute_shell`, file mutation tools, process tools, and network tools as high-risk capabilities
- put your own policy / allowlist layer above the raw tool registry
- log tool calls and review error paths in your host application
