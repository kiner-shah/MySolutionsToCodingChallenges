#include "SqliteManager.hpp"
#include <iostream>
#include <string>
#include <crow/logging.h>

namespace kurl_shortener
{
void SqliteManager::SqliteDeleter::operator()(sqlite3* db)
{
    if (db != nullptr)
    {
        int result = sqlite3_close(db);
        if (result != SQLITE_OK)
        {
            CROW_LOG_CRITICAL << sqlite3_errmsg(db);
        }
    }
}

void SqliteManager::create_table()
{
    const std::string query = "CREATE TABLE IF NOT EXISTS ShortenedUrls (URL_KEY CHAR(10) PRIMARY KEY, LONG_URL VARCHAR(120), SHORT_URL VARCHAR(80));";
    sqlite3_stmt* prepared_statement = nullptr;
    int result = sqlite3_prepare_v2(m_db.get(), query.c_str(), static_cast<int>(query.length()), &prepared_statement, nullptr);
    if (result != SQLITE_OK)
    {
        const char* error_message = sqlite3_errmsg(m_db.get());
        CROW_LOG_ERROR << "Failed to prepare statement to create table: " << error_message;
        throw std::runtime_error(error_message);
    }
    result = sqlite3_step(prepared_statement);
    if (result != SQLITE_DONE)
    {
        const char* error_message = sqlite3_errmsg(m_db.get());
        CROW_LOG_ERROR << "Failed to execute statement to create table: " << error_message;
        throw std::runtime_error(error_message);
    }
    result = sqlite3_finalize(prepared_statement);
    if (result != SQLITE_OK)
    {
        const char* error_message = sqlite3_errmsg(m_db.get());
        CROW_LOG_ERROR << "Failed to finalize prepared statement to create table: " << error_message;
        throw std::runtime_error(error_message);
    }
}

void SqliteManager::create_index_long_url()
{
    const std::string query = "CREATE INDEX IF NOT EXISTS LongUrlsIndex ON ShortenedUrls(LONG_URL);";
    sqlite3_stmt* prepared_statement = nullptr;
    int result = sqlite3_prepare_v2(m_db.get(), query.c_str(), static_cast<int>(query.length()), &prepared_statement, nullptr);
    if (result != SQLITE_OK)
    {
        const char* error_message = sqlite3_errmsg(m_db.get());
        CROW_LOG_ERROR << "Failed to prepare statement to create index: " << error_message;
        throw std::runtime_error(error_message);
    }
    result = sqlite3_step(prepared_statement);
    if (result != SQLITE_DONE)
    {
        const char* error_message = sqlite3_errmsg(m_db.get());
        CROW_LOG_ERROR << "Failed to execute statement to create index: " << error_message;
        throw std::runtime_error(error_message);
    }
    result = sqlite3_finalize(prepared_statement);
    if (result != SQLITE_OK)
    {
        const char* error_message = sqlite3_errmsg(m_db.get());
        CROW_LOG_ERROR << "Failed to finalize prepared statement to create index: " << error_message;
        throw std::runtime_error(error_message);
    }
}

crow::status SqliteManager::find_by_url(const std::string &url, ShortenedUrl& obj)
{
    auto reset = [this]()
    {
        int reset_result = sqlite3_reset(m_find_by_url_prepared_stmt);
        if (reset_result != SQLITE_OK)
        {
            CROW_LOG_ERROR << "Failed to reset find-by-url prepared statement: " << sqlite3_errmsg(m_db.get());
            return crow::status::INTERNAL_SERVER_ERROR;
        }
        int clear_bindings_result = sqlite3_clear_bindings(m_find_by_url_prepared_stmt);
        if (clear_bindings_result != SQLITE_OK)
        {
            CROW_LOG_ERROR << "Failed to clear bindings for find-by-url prepared statement: " << sqlite3_errmsg(m_db.get());
            return crow::status::INTERNAL_SERVER_ERROR;
        }
        return crow::status::OK;
    };

    int result = sqlite3_bind_text(m_find_by_url_prepared_stmt, 1, url.c_str(), static_cast<int>(url.length()), SQLITE_TRANSIENT);
    if (result != SQLITE_OK)
    {
        const char* error_message = sqlite3_errmsg(m_db.get());
        CROW_LOG_ERROR << "Failed to bind to find-by-url prepared statement: " << error_message;
        reset();
        return crow::status::INTERNAL_SERVER_ERROR;
    }
    int count = 0;
    while (true)
    {
        result = sqlite3_step(m_find_by_url_prepared_stmt);
        if (result != SQLITE_ROW)
        {
            break;
        }
        const auto* url_key = sqlite3_column_text(m_find_by_url_prepared_stmt, 0);
        obj.url_key = url_key ? reinterpret_cast<const char*>(url_key) : "";

        const auto* long_url = sqlite3_column_text(m_find_by_url_prepared_stmt, 1);
        obj.long_url = long_url ? reinterpret_cast<const char*>(long_url) : "";

        const auto* short_url = sqlite3_column_text(m_find_by_url_prepared_stmt, 2);
        obj.short_url = short_url ? reinterpret_cast<const char*>(short_url) : "";
        count++;
    }
    if (result != SQLITE_DONE)
    {
        CROW_LOG_ERROR << "Unexpected error: " << sqlite3_errmsg(m_db.get());
        reset();
        return crow::status::INTERNAL_SERVER_ERROR;
    }
    if (count == 0)
    {
        CROW_LOG_ERROR << "URL not found: " << url;
        reset();
        return crow::status::NOT_FOUND;
    }
    else if (count > 1)
    {
        CROW_LOG_ERROR << "Unexpected multiple entries for a single URL: " << url;
        reset();
        return crow::status::INTERNAL_SERVER_ERROR;
    }
    return reset();
}

crow::status SqliteManager::find_by_key(const std::string &url_key, ShortenedUrl& obj)
{
    auto reset = [this]()
    {
        int reset_result = sqlite3_reset(m_find_by_key_prepared_stmt);
        if (reset_result != SQLITE_OK)
        {
            CROW_LOG_ERROR << "Failed to reset find-by-key prepared statement: " << sqlite3_errmsg(m_db.get());
            return crow::status::INTERNAL_SERVER_ERROR;
        }
        int clear_bindings_result = sqlite3_clear_bindings(m_find_by_key_prepared_stmt);
        if (clear_bindings_result != SQLITE_OK)
        {
            CROW_LOG_ERROR << "Failed to clear bindings for find-by-key prepared statement: " << sqlite3_errmsg(m_db.get());
            return crow::status::INTERNAL_SERVER_ERROR;
        }
        return crow::status::OK;
    };

    int result = sqlite3_bind_text(m_find_by_key_prepared_stmt, 1, url_key.c_str(), static_cast<int>(url_key.length()), SQLITE_TRANSIENT);
    if (result != SQLITE_OK)
    {
        const char* error_message = sqlite3_errmsg(m_db.get());
        CROW_LOG_ERROR << "Failed to bind to find-by-key prepared statement: " << error_message;
        reset();
        return crow::status::INTERNAL_SERVER_ERROR;
    }
    int count = 0;
    while (true)
    {
        result = sqlite3_step(m_find_by_key_prepared_stmt);
        if (result != SQLITE_ROW)
        {
            break;
        }
        const auto* key = sqlite3_column_text(m_find_by_key_prepared_stmt, 0);
        obj.url_key = key ? reinterpret_cast<const char*>(key) : "";

        const auto* long_url = sqlite3_column_text(m_find_by_key_prepared_stmt, 1);
        obj.long_url = long_url ? reinterpret_cast<const char*>(long_url) : "";

        const auto* short_url = sqlite3_column_text(m_find_by_key_prepared_stmt, 2);
        obj.short_url = short_url ? reinterpret_cast<const char*>(short_url) : "";
        count++;
    }
    if (result != SQLITE_DONE)
    {
        CROW_LOG_ERROR << "Unexpected error: " << sqlite3_errmsg(m_db.get());
        reset();
        return crow::status::INTERNAL_SERVER_ERROR;
    }
    if (count == 0)
    {
        CROW_LOG_ERROR << "Key not found: " << url_key;
        reset();
        return crow::status::NOT_FOUND;
    }
    else if (count > 1)
    {
        CROW_LOG_ERROR << "Unexpected multiple entries for a single key: " << url_key;
        reset();
        return crow::status::INTERNAL_SERVER_ERROR;
    }
    return reset();
}

crow::status SqliteManager::delete_by_key(const std::string &url_key)
{
    auto reset = [this]()
    {
        int reset_result = sqlite3_reset(m_delete_by_key_prepared_stmt);
        if (reset_result != SQLITE_OK)
        {
            CROW_LOG_ERROR << "Failed to reset delete-by-key prepared statement: " << sqlite3_errmsg(m_db.get());
            return crow::status::INTERNAL_SERVER_ERROR;
        }
        int clear_bindings_result = sqlite3_clear_bindings(m_delete_by_key_prepared_stmt);
        if (clear_bindings_result != SQLITE_OK)
        {
            CROW_LOG_ERROR << "Failed to clear bindings for delete-by-key prepared statement: " << sqlite3_errmsg(m_db.get());
            return crow::status::INTERNAL_SERVER_ERROR;
        }
        return crow::status::OK;
    };

    int result = sqlite3_bind_text(m_delete_by_key_prepared_stmt, 1, url_key.c_str(), static_cast<int>(url_key.length()), SQLITE_TRANSIENT);
    if (result != SQLITE_OK)
    {
        const char* error_message = sqlite3_errmsg(m_db.get());
        CROW_LOG_ERROR << "Failed to bind to delete-by-key prepared statement: " << error_message;
        reset();
        return crow::status::INTERNAL_SERVER_ERROR;
    }
    result = sqlite3_step(m_delete_by_key_prepared_stmt);
    if (result != SQLITE_DONE)
    {
        CROW_LOG_ERROR << "Unexpected error: " << sqlite3_errmsg(m_db.get());
        reset();
        return crow::status::INTERNAL_SERVER_ERROR;
    }
    int count = sqlite3_changes(m_db.get());
    if (count > 1)
    {
        CROW_LOG_ERROR << "Unexpected multiple entries for a single key: " << url_key;
        reset();
        return crow::status::INTERNAL_SERVER_ERROR;
    }
    else if (count == 0)
    {
        CROW_LOG_ERROR << "Key to be deleted not found: " << url_key;
        reset();
        return crow::status::NOT_FOUND;
    }
    CROW_LOG_INFO << "Deleted " << count << " rows";
    return reset();
}

crow::status SqliteManager::insert_obj(const std::string &url_key, const std::string &url, const std::string &shortened_url)
{
    int transaction_start_result = sqlite3_exec(m_db.get(), "BEGIN IMMEDIATE TRANSACTION;", nullptr, nullptr, nullptr);
    if (transaction_start_result != SQLITE_OK)
    {
        const char* error_message = sqlite3_errmsg(m_db.get());
        CROW_LOG_ERROR << "Failed to start transaction: " << error_message;
        return crow::status::INTERNAL_SERVER_ERROR;
    }

    auto reset = [this]()
    {
        int reset_result = sqlite3_reset(m_insert_obj_prepared_stmt);
        if (reset_result != SQLITE_OK)
        {
            CROW_LOG_ERROR << "Failed to reset insert-obj prepared statement: " << sqlite3_errmsg(m_db.get());
            return crow::status::INTERNAL_SERVER_ERROR;
        }
        int clear_bindings_result = sqlite3_clear_bindings(m_insert_obj_prepared_stmt);
        if (clear_bindings_result != SQLITE_OK)
        {
            CROW_LOG_ERROR << "Failed to clear bindings for insert-obj prepared statement: " << sqlite3_errmsg(m_db.get());
            return crow::status::INTERNAL_SERVER_ERROR;
        }
        return crow::status::OK;
    };

    auto rollback = [this, &reset](std::string_view context)
    {
        CROW_LOG_ERROR << context << sqlite3_errmsg(m_db.get());

        int rollback_result = sqlite3_exec(m_db.get(), "ROLLBACK TRANSACTION;", nullptr, nullptr, nullptr);
        if (rollback_result != SQLITE_OK)
        {
            CROW_LOG_ERROR << "Failed to rollback transaction: " << sqlite3_errmsg(m_db.get());
        }
        [[maybe_unused]] int reset_result = reset();
        return crow::status::INTERNAL_SERVER_ERROR;
    };

    int result = sqlite3_bind_text(m_insert_obj_prepared_stmt, 1, url_key.c_str(), static_cast<int>(url_key.length()), SQLITE_TRANSIENT);
    if (result != SQLITE_OK)
    {
        return rollback("Failed to bind URL key to insert-obj prepared statement: ");
    }
    result = sqlite3_bind_text(m_insert_obj_prepared_stmt, 2, url.c_str(), static_cast<int>(url.length()), SQLITE_TRANSIENT);
    if (result != SQLITE_OK)
    {
        return rollback("Failed to bind URL to insert-obj prepared statement: ");
    }
    result = sqlite3_bind_text(m_insert_obj_prepared_stmt, 3, shortened_url.c_str(), static_cast<int>(shortened_url.length()), SQLITE_TRANSIENT);
    if (result != SQLITE_OK)
    {
        return rollback("Failed to bind shortened URL to insert-obj prepared statement: ");
    }
    result = sqlite3_step(m_insert_obj_prepared_stmt);
    if (result != SQLITE_DONE)
    {
        return rollback("Failed to execute insert-obj prepared statement: ");
    }

    int commit_result = sqlite3_exec(m_db.get(), "COMMIT TRANSACTION;", nullptr, nullptr, nullptr);
    if (commit_result != SQLITE_OK)
    {
        return rollback("Failed to commit transaction: ");
    }

    return reset();
}

SqliteManager::SqliteManager(const std::filesystem::path &db_path, int flags)
    : m_find_by_url_prepared_stmt{nullptr}, m_find_by_key_prepared_stmt{nullptr}, m_insert_obj_prepared_stmt{nullptr}
{
    sqlite3* p_db{nullptr};
    int result = sqlite3_open_v2(db_path.c_str(), &p_db, flags, nullptr);
    if (p_db == nullptr)
    {
        throw std::bad_alloc{};
    }
    if (result != SQLITE_OK)
    {
        const char* error_message = sqlite3_errmsg(p_db);
        CROW_LOG_ERROR << "Failed to create/open database: " << error_message;
        throw std::runtime_error(error_message);
    }
    m_db.reset(p_db);
    create_table();
    create_index_long_url();

    const std::string find_by_url_query = "SELECT URL_KEY, LONG_URL, SHORT_URL FROM ShortenedUrls WHERE LONG_URL = ?;";
    result = sqlite3_prepare_v2(m_db.get(), find_by_url_query.c_str(), static_cast<int>(find_by_url_query.length()), &m_find_by_url_prepared_stmt, nullptr);
    if (result != SQLITE_OK)
    {
        const char* error_message = sqlite3_errmsg(m_db.get());
        CROW_LOG_ERROR << "Failed to prepare statement for finding by URL: " << error_message;
        throw std::runtime_error(error_message);
    }

    const std::string find_by_key_query = "SELECT URL_KEY, LONG_URL, SHORT_URL FROM ShortenedUrls WHERE URL_KEY = ?;";
    result = sqlite3_prepare_v2(m_db.get(), find_by_key_query.c_str(), static_cast<int>(find_by_key_query.length()), &m_find_by_key_prepared_stmt, nullptr);
    if (result != SQLITE_OK)
    {
        const char* error_message = sqlite3_errmsg(m_db.get());
        CROW_LOG_ERROR << "Failed to prepare statement for finding by key: " << error_message;
        throw std::runtime_error(error_message);
    }

    const std::string delete_by_key_query = "DELETE FROM ShortenedUrls WHERE URL_KEY = ?;";
    result = sqlite3_prepare_v2(m_db.get(), delete_by_key_query.c_str(), static_cast<int>(delete_by_key_query.length()), &m_delete_by_key_prepared_stmt, nullptr);
    if (result != SQLITE_OK)
    {
        const char* error_message = sqlite3_errmsg(m_db.get());
        CROW_LOG_ERROR << "Failed to prepare statement for deleting by key: " << error_message;
        throw std::runtime_error(error_message);
    }

    const std::string insert_obj_query = "INSERT INTO ShortenedUrls(URL_KEY, LONG_URL, SHORT_URL) VALUES (?, ?, ?);";
    result = sqlite3_prepare_v2(m_db.get(), insert_obj_query.c_str(), static_cast<int>(insert_obj_query.length()), &m_insert_obj_prepared_stmt, nullptr);
    if (result != SQLITE_OK)
    {
        const char* error_message = sqlite3_errmsg(m_db.get());
        CROW_LOG_ERROR << "Failed to prepare statement for inserting object: " << error_message;
        throw std::runtime_error(error_message);
    }
}

SqliteManager::~SqliteManager()
{
    int result = sqlite3_finalize(m_find_by_url_prepared_stmt);
    if (result != SQLITE_OK)
    {
        CROW_LOG_CRITICAL << "Failed to finalize find-by-url prepared statement: " << sqlite3_errmsg(m_db.get());
    }
    result = sqlite3_finalize(m_find_by_key_prepared_stmt);
    if (result != SQLITE_OK)
    {
        CROW_LOG_CRITICAL << "Failed to finalize find-by-key prepared statement: " << sqlite3_errmsg(m_db.get());
    }
    result = sqlite3_finalize(m_delete_by_key_prepared_stmt);
    if (result != SQLITE_OK)
    {
        CROW_LOG_CRITICAL << "Failed to finalize delete-by-key prepared statement: " << sqlite3_errmsg(m_db.get());
    }
    result = sqlite3_finalize(m_insert_obj_prepared_stmt);
    if (result != SQLITE_OK)
    {
        CROW_LOG_CRITICAL << "Failed to finalize insert-obj prepared statement: " << sqlite3_errmsg(m_db.get());
    }
}
} // namespace kurl_shortener
