# Quick Start

## Requirements

- CMake 3.15+
- a C++17 compiler
- optional: `SQLite3`
- optional: `GTest`
- optional: host dependencies such as Playwright, Docker, `curl`, or cloud-platform CLIs

## Build on Windows

```bash
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --parallel
```

## Build on Linux / macOS

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

## List Tools

```bash
build/Release/tool.exe --list
```

## Inspect a Tool Definition

```bash
build/Release/tool.exe describe_tool name=http_request
```

## Run a Few Basic Commands

```bash
build/Release/tool.exe get_time
build/Release/tool.exe get_env name=PATH
build/Release/tool.exe read_file path=README.md
build/Release/tool.exe execute_shell command="echo hello"
```

## Test Notes

```bash
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

If local `GTest` is unavailable, `ctest` still runs the built-in smoke tests. If you want CMake to fetch `GTest` directly, reconfigure with `-DAGENT_TOOLCHAINS_FETCH_GTEST=ON`.