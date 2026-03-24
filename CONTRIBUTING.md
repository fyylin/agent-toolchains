# Contributing

## Before You Start

This repository is intended to be usable as a public open-source project.

Before opening a pull request:

- read [README.md](README.md)
- read [DEVELOPMENT.md](DEVELOPMENT.md)
- if your change affects integration behavior, also read [API_REFERENCE.md](API_REFERENCE.md)

## Development Environment

### Windows (MSVC)

```bash
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --parallel
```

### Linux / macOS

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

### Tests

```bash
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

If `GTest` is missing, `ctest` still runs the built-in smoke tests. If you want CMake to fetch `GTest`, configure with `-DAGENT_TOOLCHAINS_FETCH_GTEST=ON`.

## What We Expect in Contributions

### For code changes

- keep behavior aligned between library mode and CLI mode
- preserve UTF-8 correctness, especially on Windows
- prefer controlled errors over silent or fake success
- do not inflate documentation claims beyond verified behavior
- add or update tests when the environment makes that realistic

### For new tools

1. add the tool class and implementation
2. register it in `include/tools/builtin_tools.hpp`
3. add it to `CMakeLists.txt`
4. ensure `schema()` is accurate
5. verify CLI behavior with real execution
6. update public docs only if the new behavior is actually available

## Pull Request Checklist

Before submitting a PR, confirm:

- the project still builds in `build/`
- affected commands were actually executed, not only reviewed statically
- public docs match the new behavior
- no temporary machine-specific paths were added to docs
- no new garbled text or encoding regressions were introduced

## Commit Style

Recommended prefixes:

- `feat:` new functionality
- `fix:` bug fix
- `docs:` documentation-only changes
- `test:` tests or validation changes
- `refactor:` internal restructuring without behavior change
- `perf:` performance improvement
- `chore:` repository maintenance

## Reporting Problems

- bugs and regressions: open an issue with reproduction steps
- security-sensitive issues: follow [SECURITY.md](SECURITY.md)
- usage questions: see [SUPPORT.md](SUPPORT.md)
