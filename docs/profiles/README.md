# Profiles

This folder contains sample machine-readable allowlists for exposing subsets of built-in tools.

These files are **examples**, not enforcement.
They are intended to help integrators avoid exposing the full tool surface by default.

## Files

- `core-safe.json`: conservative read-heavy profile
- `developer-local.json`: stronger local developer workflow profile
- `full-host.json`: expose all currently registered tools
- `maturity-summary.json`: machine-readable tool maturity buckets

## Recommended Use

- start with `core-safe.json`
- add tools only when your workflow actually requires them
- treat `full-host.json` as explicit opt-in, not as the default exposure profile

## Validation

Validate these profile files against the current native registry with:

```bash
build/Release/validate_profiles.exe
```

## Code Example

```cpp
#include "tools/builtin_tools.hpp"
#include <unordered_set>

ToolRegistry registry;
ToolExecutor executor(registry);

std::unordered_set<std::string> allowlist = {
    "read_file",
    "list_dir",
    "describe_tool",
    "list_tools"
};

register_builtin_tools_filtered(registry, allowlist, &executor);
```