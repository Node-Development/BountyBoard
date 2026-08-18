#pragma once

#include "BountyBoard.h"

#include <string>
#include <unordered_map>
#include <map>
#include <vector>
#include <fstream>
#include <ctime>

namespace BountyBoard::Store
{
    struct Bounty
    {
        long long pool = 0;
        long long createdAt = 0;
        long long expiresAt = 0;
        long long housePool = 0;
        std::string targetName;
        std::string reason;
        std::string orderedBy;
        std::unordered_map<std::string, long long> placers;
    };

    struct Hunter
    {
        std::string name;
        long long collected = 0;
        long long claims = 0;
    };

    struct Seen
    {
        std::string name;
        std::string survivor;
        std::string tribe;
        std::vector<std::string> older;
        long long numberId = 0;
        int level = 0;
        long long at = 0;
    };

    struct Receipt
    {
        long long at = 0;
        std::string answer;
    };

    inline std::unordered_map<std::string, Bounty> bounties;
    inline std::unordered_map<std::string, Hunter> hunters;
    inline std::unordered_map<std::string, long long> internalBalance;
    inline std::unordered_map<std::string, Seen> seen;
    inline std::map<std::string, Receipt> receipts;
    inline std::string boardNote;
    inline std::string boardHook;
    inline bool frozen = false;
    inline bool dirty = false;
    inline bool boardSaveMoaned = false;

    inline std::string DataPath()
    {
        return AsaApi::Tools::GetCurrentDir() + "/ArkApi/Plugins/" + PROJECT_NAME + "/data.json";
    }

    inline long long Now() { return static_cast<long long>(std::time(nullptr)); }

    inline void MarkDirty() { dirty = true; }

    inline void TrimReceipts()
    {
        const int keep = 200;
        const long long cutoff = Now() - 6 * 3600;

        for (auto it = receipts.begin(); it != receipts.end();)
        {
            if (it->second.at > 0 && it->second.at < cutoff) it = receipts.erase(it);
            else ++it;
        }

        while (receipts.size() > static_cast<size_t>(keep))
        {
            auto oldest = receipts.begin();
            for (auto it = receipts.begin(); it != receipts.end(); ++it)
                if (it->second.at < oldest->second.at) oldest = it;
            receipts.erase(oldest);
        }
    }

    inline void Load()
    {
        bounties.clear(); hunters.clear(); internalBalance.clear(); seen.clear(); receipts.clear();
        frozen = false;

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
                b.expiresAt = v.value("expiresAt", 0LL);
                b.housePool = v.value("housePool", 0LL);
                b.targetName = v.value("targetName", std::string(""));
                b.reason = v.value("reason", std::string(""));
                b.orderedBy = v.value("orderedBy", std::string(""));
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

        if (j.contains("seen") && j["seen"].is_object())
        {
            for (auto& [eos, v] : j["seen"].items())
            {
                Seen s;
                s.name = v.value("name", std::string(""));
                s.survivor = v.value("survivor", std::string(""));
                s.tribe = v.value("tribe", std::string(""));
                s.numberId = v.value("playerId", 0LL);
                s.level = v.value("level", 0);
                s.at = v.value("at", 0LL);
                if (v.contains("older") && v["older"].is_array())
                    for (const auto& one : v["older"])
                        if (one.is_string()) s.older.push_back(one.get<std::string>());
                seen[eos] = s;
            }
        }
        if (j.contains("receipts") && j["receipts"].is_object())
        {
            for (auto& [ref, v] : j["receipts"].items())
            {
                Receipt r;
                r.at = v.value("at", 0LL);
                r.answer = v.value("answer", std::string(""));
                receipts[ref] = r;
            }
            TrimReceipts();
        }

        frozen = j.value("frozen", false);
        boardNote = j.value("boardNote", std::string(""));
        boardHook = j.value("boardHook", std::string(""));
    }

    inline void Save()
    {
        nlohmann::json bj = nlohmann::json::object();
        for (auto& [eos, b] : bounties)
        {
            nlohmann::json pj = nlohmann::json::object();
            for (auto& [pe, pa] : b.placers) pj[pe] = pa;
            bj[eos] = {
                {"pool", b.pool}, {"createdAt", b.createdAt}, {"expiresAt", b.expiresAt},
                {"housePool", b.housePool}, {"targetName", b.targetName},
                {"reason", b.reason}, {"orderedBy", b.orderedBy}, {"placers", pj}
            };
        }
        nlohmann::json hj = nlohmann::json::object();
        for (auto& [eos, h] : hunters)
            hj[eos] = { {"name", h.name}, {"collected", h.collected}, {"claims", h.claims} };
        nlohmann::json ibj = nlohmann::json::object();
        for (auto& [eos, v] : internalBalance) ibj[eos] = v;
        nlohmann::json sj = nlohmann::json::object();
        for (auto& [eos, s] : seen)
            sj[eos] = {
                {"name", s.name}, {"survivor", s.survivor}, {"tribe", s.tribe},
                {"older", s.older}, {"playerId", s.numberId},
                {"level", s.level}, {"at", s.at}
            };
        nlohmann::json rj = nlohmann::json::object();
        for (auto& [ref, r] : receipts)
            rj[ref] = { {"at", r.at}, {"answer", r.answer} };

        nlohmann::json j;
        j["bounties"] = bj;
        j["hunters"] = hj;
        j["internalBalance"] = ibj;
        j["seen"] = sj;
        j["receipts"] = rj;
        j["frozen"] = frozen;
        j["boardNote"] = boardNote;
        j["boardHook"] = boardHook;

        std::ofstream f{ DataPath(), std::ios::trunc };
        if (!f.is_open())
        {
            if (!boardSaveMoaned)
            {
                boardSaveMoaned = true;
                Log::GetLog()->warn("I could not open my bounty file to write it. Bounties are safe in memory for now, but they will be lost on restart. Check the folder is not read only.");
            }
            return;
        }

        const std::string blob = j.dump(2);
        f << blob;
        dirty = false;

        if (isDebug)
            Log::GetLog()->info("Bounty file written, {} bytes, {} open bounties, {} players remembered.",
                blob.size(), bounties.size(), seen.size());
    }
}
