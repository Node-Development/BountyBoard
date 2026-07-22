#pragma once

#include <array>
#include <cstddef>
#include <string>

namespace obf {

constexpr unsigned char key_byte(std::size_t i, unsigned long long seed)
{
    unsigned long long x = seed + i * 0x9E3779B97F4A7C15ull;
    x ^= x >> 30;
    x *= 0xBF58476D1CE4E5B9ull;
    x ^= x >> 27;
    return static_cast<unsigned char>(x);
}

template <std::size_t N>
struct hidden
{
    std::array<unsigned char, N> enc{};
    unsigned long long seed{};

    constexpr hidden(const char (&s)[N], unsigned long long seed_) : seed(seed_)
    {
        for (std::size_t i = 0; i < N; ++i)
            enc[i] = static_cast<unsigned char>(static_cast<unsigned char>(s[i]) ^ key_byte(i, seed_));
    }

    std::string reveal() const
    {
        std::string out;
        out.resize(N > 0 ? N - 1 : 0);
        for (std::size_t i = 0; i + 1 < N; ++i)
            out[i] = static_cast<char>(enc[i] ^ key_byte(i, seed));
        return out;
    }
};

}

#define OBFS(str)                                                              \
    ([]() -> std::string {                                                     \
        constexpr ::obf::hidden<sizeof(str)> _h(                               \
            (str),                                                             \
            0x100000001B3ull * static_cast<unsigned long long>(__COUNTER__ + 1)\
                + static_cast<unsigned long long>(__LINE__));                  \
        return _h.reveal();                                                    \
    }())
