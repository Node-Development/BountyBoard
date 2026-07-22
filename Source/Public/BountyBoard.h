#pragma once

#include "json.hpp"

#include <string>

namespace BountyBoard
{
    inline nlohmann::json config;
    inline bool isDebug{ false };

    inline const nlohmann::json& section(const char* name)
    {
        static const nlohmann::json empty = nlohmann::json::object();
        return config.contains(name) && config[name].is_object() ? config[name] : empty;
    }

    template <typename T>
    inline T get(const char* sect, const char* key, T fallback)
    {
        const auto& s = section(sect);
        return s.contains(key) ? s[key].get<T>() : fallback;
    }

    inline std::string str(const char* sect, const char* key, const char* fallback)
    {
        const auto& s = section(sect);
        return s.contains(key) && s[key].is_string() ? s[key].get<std::string>() : std::string(fallback);
    }
}
