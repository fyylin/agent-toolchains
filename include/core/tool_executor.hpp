#pragma once

#include "tool_interface.hpp"
#include "tool_registry.hpp"
#include <vector>
#include <functional>

namespace toolchains {

// 执行上下文
struct ExecutionContext {
    std::string trace_id;
    std::string user_id;
    json permissions;
    int64_t timeout_ms = 30000;
    size_t max_memory_mb = 512;
    json metadata;
};

// 工具调用
struct ToolCall {
    std::string tool_name;
    json params;
};

// 工具中间件
class ToolMiddleware {
public:
    virtual ~ToolMiddleware() = default;

    virtual void before_execute(
        const std::string& tool_name,
        json& params,
        ExecutionContext& context
    ) = 0;

    virtual void after_execute(
        const std::string& tool_name,
        ToolResult& result,
        const ExecutionContext& context
    ) = 0;
};

// 工具执行器
class ToolExecutor {
public:
    explicit ToolExecutor(ToolRegistry& registry);
    ToolExecutor(ToolRegistry& registry, const ExecutionContext& default_context);

    // 同步执行
    ToolResult execute(const std::string& tool_name, const json& params);
    ToolResult execute(const std::string& tool_name, const json& params, const ExecutionContext& context);

    // 异步执行
    std::future<ToolResult> execute_async(const std::string& tool_name, const json& params);

    // 批量执行
    std::vector<ToolResult> execute_batch(const std::vector<ToolCall>& calls);

    // 参数验证
    bool validate_params(const std::string& tool_name, const json& params) const;
    std::vector<std::string> get_validation_errors(const std::string& tool_name, const json& params) const;

    // 中间件
    void add_middleware(std::unique_ptr<ToolMiddleware> middleware);

private:
    ToolRegistry& registry_;
    ExecutionContext default_context_;
    std::vector<std::unique_ptr<ToolMiddleware>> middlewares_;

    void run_before_middlewares(const std::string& tool_name, json& params, ExecutionContext& context);
    void run_after_middlewares(const std::string& tool_name, ToolResult& result, const ExecutionContext& context);
};

} // namespace toolchains
