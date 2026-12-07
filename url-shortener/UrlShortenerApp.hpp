#pragma once

#include <crow/app.h>
#include <filesystem>
#include "SqliteManager.hpp"

namespace kurl_shortener
{
class UrlShortenerApp : public crow::Crow<>
{
    SqliteManager m_db_manager;

    void register_routes();
public:
    explicit UrlShortenerApp(const std::filesystem::path& db_path, int flags);
    [[nodiscard]] crow::status find_by_url(const std::string& url, ShortenedUrl& obj);
    [[nodiscard]] crow::status find_by_key(const std::string& url_key, ShortenedUrl& obj);
    [[nodiscard]] crow::status delete_by_key(const std::string& url_key);
};
}   // namespace kurl_shortener
