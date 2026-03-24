# Windows Encoding Notes

## Problem

Windows consoles often default to GBK (`CP936`), while the C++ source tree is maintained in UTF-8. Without explicit handling, Unicode output can become unreadable.

## Approach

### 1. Set the Console Code Page at Startup

```cpp
#ifdef _WIN32
#include <windows.h>
#endif

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    // ...
}
```

### 2. Enable UTF-8 Compilation Under MSVC

Add this in `CMakeLists.txt`:

```cmake
if(MSVC)
    add_compile_options(/utf-8)
endif()
```

### 3. Save Source Files as UTF-8

- save `.cpp` and `.hpp` files as **UTF-8 without BOM**
- verify editor encoding settings in VS Code / Visual Studio

## Verification

After startup, Unicode text should render correctly, for example:

```text
=== Agent Toolchains Interactive Test ===
1. read_file
2. write_file
```

Instead of mojibake such as:

```text
=== mojibake output example ===
```

## Notes

- every program that emits Unicode text on Windows should set `SetConsoleOutputCP(CP_UTF8)`
- the `/utf-8` MSVC option is global once configured and applies to all targets