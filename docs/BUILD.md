# Build Guide

## Official Build Directory

The repository now uses **`build/`** as the canonical build output directory.

Do not rely on older temporary build directory names from earlier internal iterations.

## Requirements

### Required

- CMake 3.15+
- C++17 compiler
- bundled `nlohmann/json` from `third_party/`

### Optional host dependencies

These are only needed for specific tools or tests:

- `SQLite3`
- `GTest`
- `clang-format`
- `black`
- `prettier`
- `pdftotext`
- `tesseract`
- Docker
- ffmpeg
- pandas / matplotlib

## Windows (MSVC)

```bash
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --parallel
```

Primary binaries:

- `build/Release/tool.exe`
- `build/Release/basic_usage.exe`
- `build/Release/profiled_usage.exe`
- `build/Release/validate_profiles.exe`

## Linux / macOS

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

## Tests

```bash
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

If `GTest` is not available, `ctest` still runs the built-in smoke tests. If you want CMake to fetch `GTest`, configure with `-DAGENT_TOOLCHAINS_FETCH_GTEST=ON`.

## Quick Verification

```bash
build/Release/tool.exe --list
build/Release/tool.exe get_time
build/Release/tool.exe describe_tool name=read_file
```

## Important Environment Note

A successful core build does **not** imply every tool will be usable on the current host.
Some tools intentionally depend on host capabilities and may return controlled errors when those capabilities are absent.
