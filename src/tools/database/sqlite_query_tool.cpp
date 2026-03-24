#include "tools/database/sqlite_query_tool.hpp"
#ifdef HAS_SQLITE3
#include <sqlite3.h>
#endif
#include <vector>

namespace toolchains {

std::string SqliteQueryTool::name() const {
    return "sqlite_query";
}

std::string SqliteQueryTool::description() const {
    return "SQLite 数据库查询";
}

std::string SqliteQueryTool::category() const {
    return "database";
}

ToolSchema SqliteQueryTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"db", {{"type", "string"}}},
            {"sql", {{"type", "string"}}}
        }},
        {"required", json::array({"db", "sql"})}
    };
    return schema;
}

ToolResult SqliteQueryTool::execute(const json& params) {
#ifdef HAS_SQLITE3
    std::string db_path = params["db"];
    std::string sql = params["sql"];

    sqlite3* db;
    if (sqlite3_open(db_path.c_str(), &db) != SQLITE_OK) {
        return ToolResult::error_result("DB_OPEN_FAILED", sqlite3_errmsg(db));
    }

    json rows = json::array();
    char* err_msg = nullptr;

    auto callback = [](void* data, int argc, char** argv, char** col_names) -> int {
        json* rows_ptr = static_cast<json*>(data);
        json row;
        for (int i = 0; i < argc; i++) {
            row[col_names[i]] = argv[i] ? argv[i] : "NULL";
        }
        rows_ptr->push_back(row);
        return 0;
    };

    if (sqlite3_exec(db, sql.c_str(), callback, &rows, &err_msg) != SQLITE_OK) {
        std::string error = err_msg;
        sqlite3_free(err_msg);
        sqlite3_close(db);
        return ToolResult::error_result("SQL_ERROR", error);
    }

    sqlite3_close(db);

    return ToolResult::success_result({
        {"rows", rows},
        {"count", rows.size()}
    });
#else
    return ToolResult::error_result("SQLITE_DISABLED", "SQLite support not available (install via vcpkg)");
#endif
}

} // namespace toolchains
