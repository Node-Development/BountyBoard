#pragma once

#include "BountyBoard.h"

#include <string>
#include <unordered_map>
#include <fstream>
#include <ctime>

namespace BountyBoard::Store
{
    struct Bounty
    {
        long long pool = 0;
        long long createdAt = 0;
        std::string targetName;
        std::unordered_map<std::string, long long> placers;
    };

    struct Hunter
    {
        std::string name;
        long long collected = 0;
        long long claims = 0;
    };

    inline std::unordered_map<std::string, Bounty> bounties;
    inline std::unordered_map<std::string, Hunter> hunters;
    inline std::unordered_map<std::string, long long> internalBalance;
    inline bool dirty = false;

    inline std::string DataPath()
    {
        return AsaApi::Tools::GetCurrentDir() + "/ArkApi/Plugins/" + PROJECT_NAME + "/data.json";
    }

    inline long long Now() { return static_cast<long long>(std::time(nullptr)); }

    inline void Load()
    {
        bounties.clear(); hunters.clear(); internalBalance.clear();
        std::ifstream f{ DataPath() };
        if (!f.is_open()) return;
        nlohmann::json j;
        try { f >> j; } catch (...) { return; }

        if (j.contains("bounties") && j["bounties"].is_object())
        {
            for (auto& [eos, v] : j["bounties"].items())
            {
                Bounty b;
                b.pool = v.value("pool", 0LL);
                b.createdAt = v.value("createdAt", 0LL);
                b.targetName = v.value("targetName", std::string(""));
                if (v.contains("placers") && v["placers"].is_object())
                    for (auto& [pe, pa] : v["placers"].items())
                        b.placers[pe] = pa.get<long long>();
                bounties[eos] = b;
            }
        }
        if (j.contains("hunters") && j["hunters"].is_object())
        {
            for (auto& [eos, v] : j["hunters"].items())
            {
                Hunter h;
                h.name = v.value("name", std::string(""));
                h.collected = v.value("collected", 0LL);
                h.claims = v.value("claims", 0LL);
                hunters[eos] = h;
            }
        }
        if (j.contains("internalBalance") && j["internalBalance"].is_object())
            for (auto& [eos, v] : j["internalBalance"].items())
                internalBalance[eos] = v.get<long long>();
    }

    inline void Save()
    {
        nlohmann::json bj = nlohmann::json::object();
        for (auto& [eos, b] : bounties)
        {
            nlohmann::json pj = nlohmann::json::object();
            for (auto& [pe, pa] : b.placers) pj[pe] = pa;
            bj[eos] = { {"pool", b.pool}, {"createdAt", b.createdAt}, {"targetName", b.targetName}, {"placers", pj} };
        }
        nlohmann::json hj = nlohmann::json::object();
        for (auto& [eos, h] : hunters)
            hj[eos] = { {"name", h.name}, {"collected", h.collected}, {"claims", h.claims} };
        nlohmann::json ibj = nlohmann::json::object();
        for (auto& [eos, v] : internalBalance) ibj[eos] = v;

        nlohmann::json j;
        j["bounties"] = bj;
        j["hunters"] = hj;
        j["internalBalance"] = ibj;

        std::ofstream f{ DataPath(), std::ios::trunc };
        if (f.is_open()) { f << j.dump(2); dirty = false; }
    }

    inline void MarkDirty() { dirty = true; }
}
