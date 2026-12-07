#pragma once

#include <sqlite3.h>
#include <filesystem>
#include <memory>
#include <optional>
#include "ShortenedUrl.hpp"
#include <crow/common.h>

namespace kurl_shortener
{
class SqliteManager
{
    struct SqliteDeleter
    {
        void operator()(sqlite3* db);
    };

    std::unique_ptr<sqlite3, SqliteDeleter> m_db;
    sqlite3_stmt* m_find_by_url_prepared_stmt;
    sqlite3_stmt* m_find_by_key_prepared_stmt;
    sqlite3_stmt* m_delete_by_key_prepared_stmt;
    sqlite3_stmt* m_insert_obj_prepared_stmt;

    void create_table();
    void create_index_long_url();

public:
    explicit SqliteManager(const std::filesystem::path& db_path, int flags);
    ~SqliteManager();
    [[nodiscard]] crow::status find_by_url(const std::string& url, ShortenedUrl& obj);
    [[nodiscard]] crow::status find_by_key(const std::string& url_key, ShortenedUrl& obj);
    [[nodiscard]] crow::status delete_by_key(const std::string& url_key);
    [[nodiscard]] crow::status insert_obj(const std::string& url_key, const std::string& url, const std::string& shortened_url);
};
}   // namespace kurl_shortener
