#pragma once
#include <string>
#include <cstdint>

namespace kurl_shortener
{
std::string to_base62(std::uint64_t input);
std::string generate_hash(const std::string& input);
std::string generate_random_salt(std::size_t length);
}   // namespace kurl_shortener
