# Architecture Notes

## Core Objects

- `ITool`: the unified interface implemented by each tool
- `ToolRegistry`: registration and lookup for tools
- `ToolExecutor`: parameter validation, execution, exception handling, and statistics
- `cli_tool`: a thin command-line wrapper over the tool layer

## Design Priorities

### Unified Contract

Whether a tool performs file operations, system commands, or HTTP requests, it exposes the same metadata model and execution entry point.

### Agent-Facing Describability

A tool should not only run correctly. It also needs to be understandable and callable by a model, which makes `schema()` a first-class part of the design.

### Incremental Hardening

The repository is best viewed as an evolving capability substrate. The interfaces are now relatively clear; the remaining challenge is uneven maturity across different tool classes.

## Current Boundaries

- baseline tools are more mature than tools that depend on external host software
- `long_memory` is still constrained by SQLite3 availability
- `browser_automation` is still not a full automation engine
- Windows Unicode CLI behavior is part of the architecture hardening scope