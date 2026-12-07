#include "UrlShortenerApp.hpp"
#include "utils.hpp"

namespace kurl_shortener
{
void UrlShortenerApp::register_routes()
{
    CROW_ROUTE((*this), "/shorten")
        .methods(crow::HTTPMethod::POST)([this](const crow::request& req)
    {
        const auto jsonBody = crow::json::load(req.body);
        if (!jsonBody)
        {
            return crow::response{crow::status::BAD_REQUEST, "Expected JSON request with 'url' field."};   
        }
        if (!jsonBody.has("url"))
        {
            return crow::response{crow::status::BAD_REQUEST, "Missing 'url' in request body"};
        }
        const auto inputUrl = jsonBody["url"];
        ShortenedUrl obj;
        const auto status = find_by_url(inputUrl.s(), obj);
        switch (status)
        {
        case crow::status::OK:
        {
            crow::json::wvalue response_json{
                {"key", obj.url_key},
                {"long_url", obj.long_url},
                {"short_url", obj.short_url}
            };
            return crow::response{status, response_json};
        }
        case crow::status::NOT_FOUND:
        {
            // TODO: If not already in db, compute shortened url, store it in db and return the shortened url
            const std::string inputUrlStr{inputUrl.s()};
            int count = 0;
            while (true)
            {
                const std::string url = (count == 0 ? inputUrlStr : inputUrlStr + "::" + generate_random_salt(16));
                const std::string key = generate_hash(url);
                const auto status = find_by_key(key, obj);
                switch (status)
                {
                case crow::status::OK:
                    count++;
                    break;
                case crow::status::NOT_FOUND:
                {
                    const std::string shortenedUrl = "http://" + req.get_header_value("Host") + "/s/" + key;
                    const auto insert_status = m_db_manager.insert_obj(key, inputUrlStr, shortenedUrl);
                    if (insert_status == crow::status::OK)
                    {
                        crow::json::wvalue response_json{
                            {"key", key},
                            {"long_url", inputUrlStr},
                            {"short_url", shortenedUrl}
                        };
                        return crow::response{insert_status, response_json};
                    }
                    return crow::response{insert_status};
                }
                case crow::status::INTERNAL_SERVER_ERROR:
                default:
                    return crow::response{status, "Some internal error occurred"};
                }
            }
        }
        case crow::status::INTERNAL_SERVER_ERROR:
        default:
            return crow::response{status, "Some internal error occurred"};
        }
    });

    CROW_ROUTE((*this), "/s/<string>")
        .methods(crow::HTTPMethod::GET)([this](const std::string& key)
    {
        ShortenedUrl obj;
        const auto status = find_by_key(key, obj);
        switch (status)
        {
        case crow::status::OK:
        {
            crow::response redirect_response{};
            redirect_response.moved(obj.long_url);
            return redirect_response;
        }
        case crow::status::NOT_FOUND:
            return crow::response{status};
        case crow::status::INTERNAL_SERVER_ERROR:
        default:
            return crow::response{status, "Some internal error occurred"};
        }       
    });

    CROW_ROUTE((*this), "/s/<string>")
        .methods(crow::HTTPMethod::DELETE)([this](const std::string& key)
    {
        const auto status = delete_by_key(key);
        switch (status)
        {
        case crow::status::OK:
            return crow::response{status};
        case crow::status::NOT_FOUND:
            return crow::response{status, "URL Not Found"};
        case crow::status::INTERNAL_SERVER_ERROR:
        default:
            return crow::response{status, "Some internal error occurred"};
        }
    });
}

UrlShortenerApp::UrlShortenerApp(const std::filesystem::path &db_path, int flags)
    : m_db_manager{db_path, flags}
{
    register_routes();
}

crow::status UrlShortenerApp::find_by_url(const std::string &url, ShortenedUrl &obj)
{
    return m_db_manager.find_by_url(url, obj);
}

crow::status UrlShortenerApp::find_by_key(const std::string &url_key, ShortenedUrl &obj)
{
    return m_db_manager.find_by_key(url_key, obj);
}
crow::status UrlShortenerApp::delete_by_key(const std::string &url_key)
{
    return m_db_manager.delete_by_key(url_key);
}
} // namespace kurl_shortener
