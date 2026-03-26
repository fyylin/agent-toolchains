cmake_minimum_required(VERSION 3.15)
project(agent-toolchains VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(BUILD_TESTING "Build tests" ON)
option(BUILD_EXAMPLES "Build examples" ON)
option(BUILD_SHARED_LIBS "Build shared libraries" OFF)
option(ENABLE_PLUGINS "Enable plugin support" ON)
option(ENABLE_ASAN "Enable Address Sanitizer" OFF)
option(ENABLE_TSAN "Enable Thread Sanitizer" OFF)
option(ENABLE_UBSAN "Enable Undefined Behavior Sanitizer" OFF)
option(AGENT_TOOLCHAINS_FETCH_GTEST "Fetch GoogleTest with CMake when it is not available locally" OFF)
set(AGENT_TOOLCHAINS_GTEST_SOURCE_DIR "${CMAKE_SOURCE_DIR}/external/googletest-main" CACHE PATH "Local GoogleTest source directory")

if(MSVC)
    add_compile_options(/W4 /utf-8)
    add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

if(ENABLE_ASAN)
    add_compile_options(-fsanitize=address)
    add_link_options(-fsanitize=address)
endif()

if(ENABLE_TSAN)
    add_compile_options(-fsanitize=thread)
    add_link_options(-fsanitize=thread)
endif()

if(ENABLE_UBSAN)
    add_compile_options(-fsanitize=undefined)
    add_link_options(-fsanitize=undefined)
endif()

include_directories(${CMAKE_SOURCE_DIR}/include)
include_directories(${CMAKE_SOURCE_DIR}/third_party)

add_library(toolchains_core
    src/core/tool_registry.cpp
    src/core/tool_executor.cpp
    src/utils/encoding.cpp
)

target_include_directories(toolchains_core PUBLIC
    $<BUILD_INTERFACE:${CMAKE_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

if(WIN32)
    target_link_libraries(toolchains_core PRIVATE shlwapi)
elseif(UNIX)
    find_package(OpenSSL REQUIRED)
    find_package(LibArchive REQUIRED)
    target_link_libraries(toolchains_core PRIVATE OpenSSL::SSL OpenSSL::Crypto pthread dl)
endif()

add_library(toolchains_tools
    src/tools/filesystem/read_file_tool.cpp
    src/tools/filesystem/write_file_tool.cpp
    src/tools/filesystem/list_dir_tool.cpp
    src/tools/filesystem/copy_tool.cpp
    src/tools/filesystem/move_tool.cpp
    src/tools/filesystem/find_tool.cpp
    src/tools/filesystem/edit_file_tool.cpp
    src/tools/filesystem/glob_tool.cpp
    src/tools/filesystem/grep_tool.cpp
    src/tools/task/task_tool.cpp
    src/tools/git/git_tool.cpp
    src/tools/async/background_tool.cpp
    src/tools/network/web_tool.cpp
    src/tools/filesystem/binary_tool.cpp
    src/tools/filesystem/archive_tool.cpp
    src/tools/filesystem/advanced_tool.cpp
    src/tools/text/json_tool.cpp
    src/tools/system/get_sysinfo_tool.cpp
    src/tools/system/process_tool.cpp
    src/tools/system/process_mgmt_tool.cpp
    src/tools/multimodal/read_image_tool.cpp
    src/tools/text/regex_tool.cpp
    src/tools/text/diff_tool.cpp
    src/tools/text/crypto_tool.cpp
    src/tools/text/csv_tool.cpp
    src/tools/text/yaml_tool.cpp
    src/tools/text/xml_tool.cpp
    src/tools/meta/describe_tool.cpp
    src/tools/meta/list_tools.cpp
    src/tools/meta/pipeline_tool.cpp
    src/tools/meta/stats_tool.cpp
    src/tools/code/format_code_tool.cpp
    src/tools/database/sqlite_query_tool.cpp
    src/tools/git/git_branch_tool.cpp
    src/tools/text/apply_patch_tool.cpp
    src/tools/system/run_tests_tool.cpp
    src/tools/multimodal/extract_pdf_text_tool.cpp
    src/tools/multimodal/ocr_image_tool.cpp
    src/tools/code/lint_code_tool.cpp
    src/tools/code/build_project_tool.cpp
    src/tools/multimodal/resize_image_tool.cpp
    src/tools/system/install_package_tool.cpp
    src/tools/network/api_query_tool.cpp
    src/tools/system/docker_exec_tool.cpp
    src/tools/code/search_code_tool.cpp
    src/tools/code/find_references_tool.cpp
    src/tools/data/analyze_dataframe_tool.cpp
    src/tools/data/visualize_data_tool.cpp
    src/tools/multimodal/extract_video_frames_tool.cpp
    src/tools/code/parse_code_tool.cpp
    src/tools/multimodal/transcribe_audio_tool.cpp
    src/tools/data/rag_retrieve_tool.cpp
    src/tools/memory/short_memory_tool.cpp
    src/tools/memory/kv_store_tool.cpp
    src/tools/security/audit_log_tool.cpp
    src/tools/security/permission_ctrl_tool.cpp
    src/tools/cognitive/planner_tool.cpp
    src/tools/cognitive/critic_tool.cpp
    src/tools/cognitive/reflector_tool.cpp
    src/tools/cognitive/router_tool.cpp
    src/tools/communication/email_tool.cpp
    src/tools/communication/calendar_tool.cpp
    src/tools/communication/chat_tool.cpp
    src/tools/communication/docs_collab_tool.cpp
    src/tools/external/cloud_deploy_tool.cpp
    src/tools/external/project_mgmt_tool.cpp
    src/tools/external/monitoring_tool.cpp
    src/tools/external/cicd_tool.cpp
    src/tools/information/paper_search_tool.cpp
    src/tools/utility/uuid_tool.cpp
    src/tools/utility/timestamp_tool.cpp
    src/tools/memory/long_memory_tool.cpp
    src/tools/automation/browser_automation_tool.cpp
)

target_link_libraries(toolchains_tools PUBLIC toolchains_core)
if(NOT WIN32)
    target_link_libraries(toolchains_tools PRIVATE LibArchive::LibArchive)
endif()

if(MSVC)
    set(CMAKE_IGNORE_PATH "D:/APP/msys2" "D:/APP/msys2/ucrt64")
    find_package(SQLite3 QUIET)
    if(SQLite3_FOUND)
        get_target_property(SQLITE_INCLUDE SQLite::SQLite3 INTERFACE_INCLUDE_DIRECTORIES)
        if(SQLITE_INCLUDE MATCHES "msys2")
            message(WARNING "Found MSYS2 SQLite (incompatible with MSVC). SQLite support disabled.")
        else()
            target_link_libraries(toolchains_tools PRIVATE SQLite::SQLite3)
            target_compile_definitions(toolchains_tools PRIVATE HAS_SQLITE3)
            message(STATUS "SQLite3 enabled")
        endif()
    else()
        message(WARNING "SQLite3 not found. long_memory remains disabled.")
    endif()
else()
    find_package(SQLite3 QUIET)
    if(SQLite3_FOUND)
        target_link_libraries(toolchains_tools PRIVATE SQLite::SQLite3)
        target_compile_definitions(toolchains_tools PRIVATE HAS_SQLITE3)
        message(STATUS "SQLite3 enabled")
    else()
        message(WARNING "SQLite3 not found. long_memory remains disabled.")
    endif()
endif()

if(BUILD_EXAMPLES)
    add_executable(basic_usage examples/basic_usage.cpp)
    target_link_libraries(basic_usage PRIVATE toolchains_core toolchains_tools)

    add_executable(tool examples/cli_tool.cpp)
    target_link_libraries(tool PRIVATE toolchains_core toolchains_tools)

    add_executable(profiled_usage examples/profiled_usage.cpp)
    target_link_libraries(profiled_usage PRIVATE toolchains_core toolchains_tools)

    add_executable(validate_profiles examples/validate_profiles.cpp)
    target_link_libraries(validate_profiles PRIVATE toolchains_core toolchains_tools)
endif()

if(BUILD_TESTING)
    enable_testing()

    if(BUILD_EXAMPLES)
        add_test(NAME smoke_tool_list COMMAND $<TARGET_FILE:tool> --list)
        add_test(NAME smoke_tool_get_time COMMAND $<TARGET_FILE:tool> get_time)
        add_test(NAME smoke_basic_usage COMMAND $<TARGET_FILE:basic_usage>)
        add_test(NAME smoke_profiled_usage COMMAND $<TARGET_FILE:profiled_usage>)
        add_test(NAME smoke_validate_profiles COMMAND $<TARGET_FILE:validate_profiles>)

        set_tests_properties(
            smoke_tool_list
            smoke_tool_get_time
            smoke_basic_usage
            smoke_profiled_usage
            smoke_validate_profiles
            PROPERTIES
            WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
        )
    endif()

    add_executable(test_shell_regression_smoke tests/test_shell_regression_smoke.cpp)
    target_link_libraries(test_shell_regression_smoke PRIVATE toolchains_core toolchains_tools)
    add_test(NAME test_shell_regression_smoke COMMAND test_shell_regression_smoke)

    find_package(GTest QUIET)

    if(NOT GTest_FOUND AND EXISTS "${AGENT_TOOLCHAINS_GTEST_SOURCE_DIR}/CMakeLists.txt")
        set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
        add_subdirectory("${AGENT_TOOLCHAINS_GTEST_SOURCE_DIR}" "${CMAKE_BINARY_DIR}/external/googletest-main" EXCLUDE_FROM_ALL)
        if(TARGET GTest::gtest_main)
            set(GTest_FOUND TRUE)
        endif()
    endif()

    if(NOT GTest_FOUND AND AGENT_TOOLCHAINS_FETCH_GTEST)
        include(FetchContent)
        set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
        FetchContent_Declare(
            googletest
            GIT_REPOSITORY https://github.com/google/googletest.git
            GIT_TAG v1.15.2
        )
        FetchContent_MakeAvailable(googletest)

        if(TARGET GTest::gtest_main)
            set(GTest_FOUND TRUE)
        endif()
    endif()

    if(GTest_FOUND)
        add_executable(test_registry tests/test_registry.cpp)
        target_link_libraries(test_registry PRIVATE toolchains_core toolchains_tools GTest::gtest_main)
        add_test(NAME test_registry COMMAND test_registry)

        add_executable(test_executor tests/test_executor.cpp)
        target_link_libraries(test_executor PRIVATE toolchains_core toolchains_tools GTest::gtest_main)
        add_test(NAME test_executor COMMAND test_executor)

        add_executable(test_shell_tools tests/test_shell_tools.cpp)
        target_link_libraries(test_shell_tools PRIVATE toolchains_core toolchains_tools GTest::gtest_main)
        add_test(NAME test_shell_tools COMMAND test_shell_tools)
    else()
        message(WARNING "GTest not found. GTest-based unit tests will be skipped, but smoke tests remain available. Set -DAGENT_TOOLCHAINS_FETCH_GTEST=ON to let CMake fetch GoogleTest.")
    endif()
endif()

install(TARGETS toolchains_core toolchains_tools
    EXPORT agent-toolchains-targets
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
    RUNTIME DESTINATION bin
)

install(DIRECTORY include/ DESTINATION include)
install(DIRECTORY tools/ DESTINATION share/agent-toolchains/tools)

install(EXPORT agent-toolchains-targets
    FILE agent-toolchains-targets.cmake
    NAMESPACE AgentToolchains::
    DESTINATION lib/cmake/agent-toolchains
)
