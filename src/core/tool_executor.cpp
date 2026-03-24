#include "core/tool_executor.hpp"
#include "tools/meta/stats_tool.hpp"
#include <chrono>

namespace toolchains {

ToolExecutor::ToolExecutor(ToolRegistry& registry)
    : registry_(registry) {}

ToolExecutor::ToolExecutor(ToolRegistry& registry, const ExecutionContext& default_context)
    : registry_(registry), default_context_(default_context) {}

ToolResult ToolExecutor::execute(const std::string& tool_name, const json& params) {
    return execute(tool_name, params, default_context_);
}

ToolResult ToolExecutor::execute(const std::string& tool_name, const json& params, const ExecutionContext& context) {
    auto start = std::chrono::steady_clock::now();

    ITool* tool = registry_.get_tool(tool_name);
    if (!tool) {
        return ToolResult::error_result("TOOL_NOT_FOUND", "Tool not found: " + tool_name);
    }

    json mutable_params = params;
    ExecutionContext mutable_context = context;

    auto validation_errors = get_validation_errors(tool_name, mutable_params);
    if (!validation_errors.empty()) {
        return ToolResult::error_result("INVALID_PARAMS", validation_errors.front());
    }

    run_before_middlewares(tool_name, mutable_params, mutable_context);

    ToolResult result;
    try {
        result = tool->execute(mutable_params);
    } catch (const std::exception& e) {
        result = ToolResult::error_result("EXECUTION_EXCEPTION", e.what());
    } catch (...) {
        result = ToolResult::error_result("EXECUTION_EXCEPTION", "Unknown exception");
    }

    auto end = std::chrono::steady_clock::now();
    result.duration_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();

    record_tool_stats(tool_name, result.success, result.duration_ms);

    run_after_middlewares(tool_name, result, mutable_context);

    return result;
}

std::future<ToolResult> ToolExecutor::execute_async(const std::string& tool_name, const json& params) {
    return std::async(std::launch::async, [this, tool_name, params]() {
        return execute(tool_name, params);
    });
}

std::vector<ToolResult> ToolExecutor::execute_batch(const std::vector<ToolCall>& calls) {
    std::vector<std::future<ToolResult>> futures;

    for (const auto& call : calls) {
        futures.push_back(std::async(std::launch::async, [this, call]() {
            return execute(call.tool_name, call.params);
        }));
    }

    std::vector<ToolResult> results;
    for (auto& future : futures) {
        results.push_back(future.get());
    }

    return results;
}

bool ToolExecutor::validate_params(const std::string& tool_name, const json& params) const {
    return get_validation_errors(tool_name, params).empty();
}

std::vector<std::string> ToolExecutor::get_validation_errors(const std::string& tool_name, const json& params) const {
    std::vector<std::string> errors;

    ITool* tool = registry_.get_tool(tool_name);
    if (!tool) {
        errors.push_back("Tool not found: " + tool_name);
        return errors;
    }

    ToolSchema schema = tool->schema();
    if (!schema.parameters.is_object() || !schema.parameters.contains("required")) {
        return errors;
    }

    for (const auto& required : schema.parameters["required"]) {
        std::string field = required.get<std::string>();
        if (!params.contains(field)) {
            errors.push_back("Missing required parameter: " + field);
        }
    }

    return errors;
}

void ToolExecutor::add_middleware(std::unique_ptr<ToolMiddleware> middleware) {
    middlewares_.push_back(std::move(middleware));
}

void ToolExecutor::run_before_middlewares(const std::string& tool_name, json& params, ExecutionContext& context) {
    for (auto& middleware : middlewares_) {
        middleware->before_execute(tool_name, params, context);
    }
}

void ToolExecutor::run_after_middlewares(const std::string& tool_name, ToolResult& result, const ExecutionContext& context) {
    for (auto& middleware : middlewares_) {
        middleware->after_execute(tool_name, result, context);
    }
}

} // namespace toolchains
