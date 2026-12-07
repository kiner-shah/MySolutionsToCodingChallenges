#pragma once

#include <string>

namespace kurl_shortener
{
struct ShortenedUrl
{
    std::string url_key;
    std::string long_url;
    std::string short_url;
};
}   // namespace kurl_shortener
