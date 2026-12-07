#include <crow/app.h>
#include <crow/json.h>
#include "UrlShortenerApp.hpp"

int main(int argc, char** argv)
{
    if (argc < 2)
    {
        std::cerr << "Usage: " << argv[0] << " <port>\n";
        return 1;
    }

    std::uint64_t port{8080};
    try
    {
        port = std::stoul(argv[1]);
    }
    catch (const std::exception& e)
    {
        CROW_LOG_WARNING << "Invalid input port (" << argv[1] << "): " << e.what() << ". Defaulting to 8080.";
    }
    

    kurl_shortener::UrlShortenerApp app{"./urls.db", SQLITE_OPEN_CREATE | SQLITE_OPEN_READWRITE};
    app.static_file("/", "static/index.html");
    app.static_file("/index.html", "static/index.html");
    app.port(static_cast<std::uint16_t>(port)).multithreaded().run();
}
