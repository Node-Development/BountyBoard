#pragma once

#include "BountyBoard.h"
#include "Lang.h"

#include <fstream>
#include <stdexcept>

namespace BountyBoard
{
    inline void MergeWireNotes()
    {
        const std::string hookFile = AsaApi::Tools::GetCurrentDir() + "/ArkApi/Plugins/" + PROJECT_NAME + "/discord.json";
        std::ifstream hooks{ hookFile };
        if (!hooks.is_open())
        {
            nlohmann::json seed = {
                { "Enabled", false },
                { "WebhookURL", "" },
                { "Username", PROJECT_NAME },
                { "ServerName", "My ARK Server" }
            };
            if (config.contains("Discord") && config["Discord"].is_object())
                for (auto it = config["Discord"].begin(); it != config["Discord"].end(); ++it)
                    seed[it.key()] = it.value();
            std::ofstream fresh{ hookFile, std::ios::trunc };
            if (fresh.is_open())
                fresh << seed.dump(2) << "\n";
            config["Discord"] = seed;
            return;
        }
        try
        {
            nlohmann::json extra;
            hooks >> extra;
            if (!extra.is_object())
                return;
            if (!config.contains("Discord") || !config["Discord"].is_object())
                config["Discord"] = nlohmann::json::object();
            for (auto it = extra.begin(); it != extra.end(); ++it)
                config["Discord"][it.key()] = it.value();
        }
        catch (const std::exception&)
        {
            Log::GetLog()->warn("I could not make sense of discord.json, so the Discord settings in config.json carry on for now.");
        }
    }

    inline void ReadConfig()
    {
        const std::string path = AsaApi::Tools::GetCurrentDir() + "/ArkApi/Plugins/" + PROJECT_NAME + "/config.json";
        std::ifstream file{ path };
        if (!file.is_open())
            throw std::runtime_error("I could not read the config file at " + path);
        file >> config;
        file.close();
        MergeWireNotes();
        isDebug = section("General").value("Debug", false);
    }

    inline void LoadLang()
    {
        const std::string langDir = AsaApi::Tools::GetCurrentDir() + "/ArkApi/Plugins/" + PROJECT_NAME + "/lang";
        const std::string langCode = config.value("Language", std::string("en"));
        Lang::Load(langCode, langDir, config.value("LangAutoFill", true));
    }
}
