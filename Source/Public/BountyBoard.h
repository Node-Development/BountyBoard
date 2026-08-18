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

    inline bool DropsMapSuffix(std::string& name, const char* suffix)
    {
        const std::string tail = suffix;
        if (name.size() <= tail.size())
            return false;
        if (name.compare(name.size() - tail.size(), tail.size(), tail) != 0)
            return false;
        name.erase(name.size() - tail.size());
        return true;
    }

    inline std::string MapLabel(const std::string& raw)
    {
        if (raw.empty())
            return raw;

        const bool haveBlock = config.contains("MapName") && config["MapName"].is_object();

        if (haveBlock)
        {
            const nlohmann::json& node = config["MapName"];

            if (node.contains("Overrides") && node["Overrides"].is_object())
            {
                auto found = node["Overrides"].find(raw);
                if (found != node["Overrides"].end() && found->is_string())
                    return found->get<std::string>();
            }

            if (!node.value("Pretty", true))
                return raw;
        }

        std::string work = raw;
        if (!DropsMapSuffix(work, "_WP"))
            DropsMapSuffix(work, "_P");

        std::string spaced;
        spaced.reserve(work.size() + 4);

        for (std::string::size_type i = 0; i < work.size(); ++i)
        {
            const char c = work[i];

            if (c == '_' || c == '-')
            {
                if (!spaced.empty() && spaced.back() != ' ')
                    spaced.push_back(' ');
                continue;
            }

            if (c >= 'A' && c <= 'Z' && !spaced.empty())
            {
                const char prev = spaced.back();
                if ((prev >= 'a' && prev <= 'z') || (prev >= '0' && prev <= '9'))
                    spaced.push_back(' ');
            }

            spaced.push_back(c);
        }

        while (!spaced.empty() && spaced.back() == ' ')
            spaced.pop_back();

        return spaced.empty() ? raw : spaced;
    }
}
