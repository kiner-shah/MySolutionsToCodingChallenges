#include "utils.hpp"
#include <random>
#include <string_view>
#include <algorithm>

namespace kurl_shortener
{
std::string to_base62(std::uint64_t input)
{
    static constexpr std::string_view characters{"0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz"};
    std::string result{};
    if (input == 0)
    {
        return "0";
    }
    while (input > 0)
    {
        result += characters[input % 62];
        input /= 62;
    }
    std::reverse(result.begin(), result.end());
    return result;
}

std::string generate_hash(const std::string& input)
{
    // Generate hash using Fowler–Noll–Vo (FNV-1a) algorithm
    // Reference: https://en.wikipedia.org/wiki/Fowler%E2%80%93Noll%E2%80%93Vo_hash_function#FNV-1a_hash
    constexpr std::uint64_t fnv_offset_basis = 0xcbf29ce484222325;
    constexpr std::uint64_t fnv_prime = 0x100000001b3;
    std::size_t hash_value = fnv_offset_basis;
    for (unsigned char byte : input)
    {
        hash_value ^= byte;
        hash_value *= fnv_prime;
    }
    return to_base62(hash_value);
}

std::string generate_random_salt(std::size_t length)
{
    static constexpr std::string_view characters{"0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz!@#$%^&*()-_=+{}[]:;'<,>.?/"};
    thread_local std::random_device device;
    thread_local std::mt19937_64 generator{device()};
    std::uniform_int_distribution<std::size_t> dist{0, characters.length() - 1};

    std::string output{};
    output.reserve(length);
    for (std::size_t i = 0; i < length; i++)
    {
        output += characters[dist(generator)];
    }
    return output;
}
}   // namespace kurl_shortener
