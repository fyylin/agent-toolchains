#pragma once

#include "core/tool_registry.hpp"
#include "tools/filesystem/read_file_tool.hpp"
#include "tools/filesystem/write_file_tool.hpp"
#include "tools/filesystem/list_dir_tool.hpp"
#include "tools/system/get_sysinfo_tool.hpp"
#include "tools/system/execute_shell_tool.hpp"
#include "tools/system/env_tool.hpp"
#include "tools/multimodal/read_image_tool.hpp"
#include "tools/network/http_request_tool.hpp"
#include "tools/filesystem/delete_tool.hpp"
#include "tools/filesystem/copy_tool.hpp"
#include "tools/filesystem/move_tool.hpp"
#include "tools/filesystem/find_tool.hpp"
#include "tools/system/time_tool.hpp"
#include "tools/system/process_tool.hpp"
#include "tools/system/process_mgmt_tool.hpp"
#include "tools/text/json_tool.hpp"
#include "tools/text/regex_tool.hpp"
#include "tools/meta/describe_tool.hpp"
#include "tools/meta/list_tools.hpp"
#include "tools/meta/pipeline_tool.hpp"
#include "tools/meta/stats_tool.hpp"
#include "tools/filesystem/edit_file_tool.hpp"
#include "tools/filesystem/glob_tool.hpp"
#include "tools/filesystem/grep_tool.hpp"
#include "tools/task/task_tool.hpp"
#include "tools/git/git_tool.hpp"
#include "tools/async/background_tool.hpp"
#include "tools/network/web_tool.hpp"
#include "tools/filesystem/binary_tool.hpp"
#include "tools/filesystem/archive_tool.hpp"
#include "tools/text/json_tool.hpp"
#include "tools/text/crypto_tool.hpp"
#include "tools/text/csv_tool.hpp"
#include "tools/text/yaml_tool.hpp"
#include "tools/text/xml_tool.hpp"
#include "tools/text/regex_tool.hpp"
#include "tools/text/diff_tool.hpp"
#include "tools/filesystem/advanced_tool.hpp"
#include "tools/code/format_code_tool.hpp"
#include "tools/database/sqlite_query_tool.hpp"
#include "tools/git/git_branch_tool.hpp"
#include "tools/text/apply_patch_tool.hpp"
#include "tools/system/run_tests_tool.hpp"
#include "tools/multimodal/extract_pdf_text_tool.hpp"
#include "tools/multimodal/ocr_image_tool.hpp"
#include "tools/code/lint_code_tool.hpp"
#include "tools/code/build_project_tool.hpp"
#include "tools/multimodal/resize_image_tool.hpp"
#include "tools/system/install_package_tool.hpp"
#include "tools/network/api_query_tool.hpp"
#include "tools/system/docker_exec_tool.hpp"
#include "tools/code/search_code_tool.hpp"
#include "tools/code/find_references_tool.hpp"
#include "tools/data/analyze_dataframe_tool.hpp"
#include "tools/data/visualize_data_tool.hpp"
#include "tools/multimodal/extract_video_frames_tool.hpp"
#include "tools/code/parse_code_tool.hpp"
#include "tools/multimodal/transcribe_audio_tool.hpp"
#include "tools/data/rag_retrieve_tool.hpp"
#include "tools/memory/short_memory_tool.hpp"
#include "tools/memory/kv_store_tool.hpp"
#include "tools/security/audit_log_tool.hpp"
#include "tools/security/permission_ctrl_tool.hpp"
#include "tools/cognitive/planner_tool.hpp"
#include "tools/cognitive/critic_tool.hpp"
#include "tools/cognitive/reflector_tool.hpp"
#include "tools/cognitive/router_tool.hpp"
#include "tools/communication/email_tool.hpp"
#include "tools/communication/calendar_tool.hpp"
#include "tools/communication/chat_tool.hpp"
#include "tools/communication/docs_collab_tool.hpp"
#include "tools/external/cloud_deploy_tool.hpp"
#include "tools/external/project_mgmt_tool.hpp"
#include "tools/external/monitoring_tool.hpp"
#include "tools/external/cicd_tool.hpp"
#include "tools/information/paper_search_tool.hpp"
#include "tools/utility/uuid_tool.hpp"
#include "tools/utility/timestamp_tool.hpp"
#include "tools/memory/long_memory_tool.hpp"
#include "tools/automation/browser_automation_tool.hpp"
#include <unordered_set>
#include <utility>

namespace toolchains {

inline bool builtin_tool_allowed(const std::unordered_set<std::string>& allowlist, const std::string& name) {
    return allowlist.empty() || allowlist.find(name) != allowlist.end();
}

template <typename Tool, typename... Args>
inline void register_builtin_tool_if_allowed(
    ToolRegistry& registry,
    const std::unordered_set<std::string>& allowlist,
    Args&&... args) {
    auto tool = std::make_unique<Tool>(std::forward<Args>(args)...);
    if (!builtin_tool_allowed(allowlist, tool->name())) {
        return;
    }
    registry.register_tool(std::move(tool));
}

inline void register_builtin_tools_filtered(
    ToolRegistry& registry,
    const std::unordered_set<std::string>& allowlist,
    ToolExecutor* executor = nullptr) {
    register_builtin_tool_if_allowed<ReadFileTool>(registry, allowlist);
    register_builtin_tool_if_allowed<WriteFileTool>(registry, allowlist);
    register_builtin_tool_if_allowed<ListDirTool>(registry, allowlist);
    register_builtin_tool_if_allowed<DeleteTool>(registry, allowlist);
    register_builtin_tool_if_allowed<CopyTool>(registry, allowlist);
    register_builtin_tool_if_allowed<MoveTool>(registry, allowlist);
    register_builtin_tool_if_allowed<FindTool>(registry, allowlist);
    register_builtin_tool_if_allowed<GetSysinfoTool>(registry, allowlist);
    register_builtin_tool_if_allowed<ExecuteShellTool>(registry, allowlist);
    register_builtin_tool_if_allowed<EnvTool>(registry, allowlist);
    register_builtin_tool_if_allowed<TimeTool>(registry, allowlist);
    register_builtin_tool_if_allowed<ProcessTool>(registry, allowlist);
    register_builtin_tool_if_allowed<ReadImageTool>(registry, allowlist);
    register_builtin_tool_if_allowed<HttpRequestTool>(registry, allowlist);
    register_builtin_tool_if_allowed<RegexMatchTool>(registry, allowlist);
    register_builtin_tool_if_allowed<RegexReplaceTool>(registry, allowlist);
    register_builtin_tool_if_allowed<TextDiffTool>(registry, allowlist);
    register_builtin_tool_if_allowed<DescribeTool>(registry, allowlist, &registry);
    register_builtin_tool_if_allowed<ListToolsTool>(registry, allowlist, &registry);
    register_builtin_tool_if_allowed<StatsTool>(registry, allowlist);
    register_builtin_tool_if_allowed<EditFileTool>(registry, allowlist);
    register_builtin_tool_if_allowed<GlobTool>(registry, allowlist);
    register_builtin_tool_if_allowed<GrepTool>(registry, allowlist);
    register_builtin_tool_if_allowed<TaskCreateTool>(registry, allowlist);
    register_builtin_tool_if_allowed<TaskUpdateTool>(registry, allowlist);
    register_builtin_tool_if_allowed<TaskListTool>(registry, allowlist);
    register_builtin_tool_if_allowed<GitStatusTool>(registry, allowlist);
    register_builtin_tool_if_allowed<GitDiffTool>(registry, allowlist);
    register_builtin_tool_if_allowed<GitCommitTool>(registry, allowlist);
    register_builtin_tool_if_allowed<GitLogTool>(registry, allowlist);
    register_builtin_tool_if_allowed<BackgroundExecuteTool>(registry, allowlist);
    register_builtin_tool_if_allowed<TaskStopTool>(registry, allowlist);
    register_builtin_tool_if_allowed<TaskOutputTool>(registry, allowlist);
    register_builtin_tool_if_allowed<WebSearchTool>(registry, allowlist);
    register_builtin_tool_if_allowed<WebFetchTool>(registry, allowlist);
    register_builtin_tool_if_allowed<ReadBinaryTool>(registry, allowlist);
    register_builtin_tool_if_allowed<WriteBinaryTool>(registry, allowlist);
    register_builtin_tool_if_allowed<HexDumpTool>(registry, allowlist);
    register_builtin_tool_if_allowed<FileInfoTool>(registry, allowlist);
    register_builtin_tool_if_allowed<QueryJsonTool>(registry, allowlist);
    register_builtin_tool_if_allowed<EditJsonTool>(registry, allowlist);
    register_builtin_tool_if_allowed<ValidateJsonTool>(registry, allowlist);
    register_builtin_tool_if_allowed<HashFileTool>(registry, allowlist);
    register_builtin_tool_if_allowed<Base64EncodeTool>(registry, allowlist);
    register_builtin_tool_if_allowed<Base64DecodeTool>(registry, allowlist);
    register_builtin_tool_if_allowed<ReadCsvTool>(registry, allowlist);
    register_builtin_tool_if_allowed<WriteCsvTool>(registry, allowlist);
    register_builtin_tool_if_allowed<ReadYamlTool>(registry, allowlist);
    register_builtin_tool_if_allowed<WriteYamlTool>(registry, allowlist);
    register_builtin_tool_if_allowed<ReadXmlTool>(registry, allowlist);
    register_builtin_tool_if_allowed<WriteXmlTool>(registry, allowlist);
    register_builtin_tool_if_allowed<WatchFileTool>(registry, allowlist);
    register_builtin_tool_if_allowed<SymlinkTool>(registry, allowlist);
    register_builtin_tool_if_allowed<ChmodTool>(registry, allowlist);
    register_builtin_tool_if_allowed<CreateArchiveTool>(registry, allowlist);
    register_builtin_tool_if_allowed<ExtractArchiveTool>(registry, allowlist);
    register_builtin_tool_if_allowed<KillProcessTool>(registry, allowlist);
    register_builtin_tool_if_allowed<SetEnvTool>(registry, allowlist);
    register_builtin_tool_if_allowed<FormatCodeTool>(registry, allowlist);
    register_builtin_tool_if_allowed<SqliteQueryTool>(registry, allowlist);
    register_builtin_tool_if_allowed<GitBranchTool>(registry, allowlist);
    register_builtin_tool_if_allowed<ApplyPatchTool>(registry, allowlist);
    register_builtin_tool_if_allowed<RunTestsTool>(registry, allowlist);
    register_builtin_tool_if_allowed<ExtractPdfTextTool>(registry, allowlist);
    register_builtin_tool_if_allowed<OcrImageTool>(registry, allowlist);
    register_builtin_tool_if_allowed<LintCodeTool>(registry, allowlist);
    register_builtin_tool_if_allowed<BuildProjectTool>(registry, allowlist);
    register_builtin_tool_if_allowed<ResizeImageTool>(registry, allowlist);
    register_builtin_tool_if_allowed<InstallPackageTool>(registry, allowlist);
    register_builtin_tool_if_allowed<ApiQueryTool>(registry, allowlist);
    register_builtin_tool_if_allowed<DockerExecTool>(registry, allowlist);
    register_builtin_tool_if_allowed<SearchCodeTool>(registry, allowlist);
    register_builtin_tool_if_allowed<FindReferencesTool>(registry, allowlist);
    register_builtin_tool_if_allowed<AnalyzeDataframeTool>(registry, allowlist);
    register_builtin_tool_if_allowed<VisualizeDataTool>(registry, allowlist);
    register_builtin_tool_if_allowed<ExtractVideoFramesTool>(registry, allowlist);
    register_builtin_tool_if_allowed<ParseCodeTool>(registry, allowlist);
    register_builtin_tool_if_allowed<TranscribeAudioTool>(registry, allowlist);
    register_builtin_tool_if_allowed<RagRetrieveTool>(registry, allowlist);
    register_builtin_tool_if_allowed<ShortMemoryTool>(registry, allowlist);
    register_builtin_tool_if_allowed<KvStoreTool>(registry, allowlist);
    register_builtin_tool_if_allowed<AuditLogTool>(registry, allowlist);
    register_builtin_tool_if_allowed<PermissionCtrlTool>(registry, allowlist);
    register_builtin_tool_if_allowed<PlannerTool>(registry, allowlist);
    register_builtin_tool_if_allowed<CriticTool>(registry, allowlist);
    register_builtin_tool_if_allowed<ReflectorTool>(registry, allowlist);
    register_builtin_tool_if_allowed<RouterTool>(registry, allowlist);
    register_builtin_tool_if_allowed<EmailTool>(registry, allowlist);
    register_builtin_tool_if_allowed<CalendarTool>(registry, allowlist);
    register_builtin_tool_if_allowed<ChatTool>(registry, allowlist);
    register_builtin_tool_if_allowed<DocsCollabTool>(registry, allowlist);
    register_builtin_tool_if_allowed<CloudDeployTool>(registry, allowlist);
    register_builtin_tool_if_allowed<ProjectMgmtTool>(registry, allowlist);
    register_builtin_tool_if_allowed<MonitoringTool>(registry, allowlist);
    register_builtin_tool_if_allowed<CiCdTool>(registry, allowlist);
    register_builtin_tool_if_allowed<PaperSearchTool>(registry, allowlist);
    register_builtin_tool_if_allowed<UuidTool>(registry, allowlist);
    register_builtin_tool_if_allowed<TimestampTool>(registry, allowlist);
    register_builtin_tool_if_allowed<LongMemoryTool>(registry, allowlist);
    register_builtin_tool_if_allowed<BrowserAutomationTool>(registry, allowlist);

    if (executor) {
        register_builtin_tool_if_allowed<PipelineTool>(registry, allowlist, executor);
    }
}

inline void register_builtin_tools(ToolRegistry& registry, ToolExecutor* executor = nullptr) {
    register_builtin_tools_filtered(registry, {}, executor);
}

} // namespace toolchains
