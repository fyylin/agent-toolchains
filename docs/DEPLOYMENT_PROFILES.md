# Deployment Profiles

## Purpose

This document provides **recommended exposure profiles** for real agent deployments.
These profiles are samples, not enforcement.

The repository now also includes matching machine-readable JSON profiles in [docs/profiles](profiles).

## Profiles

### `core-safe`

Use when:

- you want a conservative default profile
- the agent should primarily read, inspect, search, reason, and keep lightweight state
- you do not want broad mutation or package/process risk by default

Characteristics:

- mostly read-oriented tools
- minimal host-side mutation
- suitable starting point for many assistant-style agents

Profile file:

- [core-safe.json](profiles/core-safe.json)

### `developer-local`

Use when:

- the agent runs on a developer-controlled local machine
- file editing, git workflows, local build/test commands, and background tasks are expected
- some higher-risk capabilities are acceptable under supervision

Characteristics:

- includes file mutation and code workflow tools
- includes local background task and memory tools
- still does not expose every host-bounded capability by default

Profile file:

- [developer-local.json](profiles/developer-local.json)

### `full-host`

Use when:

- you intentionally want all registered tools
- you fully control the machine and understand the host dependency surface
- you are willing to accept environment-bounded behavior and higher operational risk

Profile file:

- [full-host.json](profiles/full-host.json)

## Code Integration

The project now supports allowlist-based builtin registration directly.

Example:

```cpp
#include "tools/builtin_tools.hpp"
#include <unordered_set>

std::unordered_set<std::string> allowlist = {
    "read_file",
    "list_dir",
    "describe_tool",
    "list_tools"
};

ToolRegistry registry;
ToolExecutor executor(registry);
register_builtin_tools_filtered(registry, allowlist, &executor);
```

This gives integrators a much cleaner path than registering all builtins and then trying to subtract risk later.

## Validation

Before shipping a profile change, validate it against the current native registry:

```bash
build/Release/validate_profiles.exe
```

This checks:

- unknown tool names
- duplicate tool entries
- `profile` field / filename mismatches
- whether `full-host.json` still matches the full runtime registry

## Recommendation

Start with `core-safe`, add only what your actual workflow requires, and treat `full-host` as an explicit opt-in profile rather than a default.