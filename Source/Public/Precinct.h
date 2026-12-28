#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include "BountyBoard.h"
#include "Store.h"

#include <string>
#include <vector>
#include <unordered_map>
#include <utility>
#include <cstddef>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <cctype>

namespace BountyBoard::Precinct
{
    struct Row
    {
        std::string eos;
        std::string name;
        long long pool = 0;
        long long housePool = 0;
        int level = 0;
    };

    struct Mark
    {
        std::string eos;
        long long at = 0;
        bool on = false;
    };

    struct Peer
    {
        std::string id;
        std::string name;
        std::string map;
        long long at = 0;
        int online = 0;
        std::vector<Row> rows;
        std::vector<Mark> trail;
    };

    struct WideRow
    {
        std::string server;
        bool here = false;
        Row row;
    };

    inline std::string myName;
    inline std::string myId;
    inline std::string myMap;
    inline std::filesystem::path shareDir;
    inline bool shareOn = false;
    inline bool amSpeaker = true;
    inline std::vector<Peer> peers;
    inline bool shareMoaned = false;

    inline std::string Quiet(std::string text)
    {
        for (char& c : text) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return text;
    }

    inline const std::string& LaunchLine()
    {
        static std::string cached;
        static bool read = false;
        if (read) return cached;
        read = true;

        const wchar_t* wide = GetCommandLineW();
        if (!wide) return cached;

        const int room = WideCharToMultiByte(CP_UTF8, 0, wide, -1, nullptr, 0, nullptr, nullptr);
        if (room <= 1) return cached;

        std::string out(static_cast<size_t>(room - 1), '\0');
        WideCharToMultiByte(CP_UTF8, 0, wide, -1, out.data(), room, nullptr, nullptr);
        cached = out;
        return cached;
    }

    inline std::string Param(const std::string& token)
    {
        if (token.empty()) return "";

        const std::string& line = LaunchLine();
        const std::string hay = Quiet(line);
        const std::string want = Quiet(token);

        const std::string::size_type at = hay.find(want);
        if (at == std::string::npos) return "";

        std::string::size_type from = at + want.size();
        if (from >= line.size()) return "";

        if (line[from] == '"')
        {
            ++from;
            const std::string::size_type shut = line.find('"', from);
            return shut == std::string::npos ? line.substr(from) : line.substr(from, shut - from);
        }

        std::string::size_type stop = from;
        while (stop < line.size() && line[stop] != '?' && line[stop] != ' ' && line[stop] != '"') ++stop;
        return line.substr(from, stop - from);
    }

    inline std::string Slug(const std::string& raw)
    {
        std::string out;
        for (char c : raw)
        {
            const char low = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            if ((low >= 'a' && low <= 'z') || (low >= '0' && low <= '9')) out += low;
            else if (!out.empty() && out.back() != '-') out += '-';
        }
        while (!out.empty() && out.back() == '-') out.pop_back();
        if (out.size() > 40) out.resize(40);
        return out;
    }

    inline std::string RawMapName()
    {
        try
        {
            UWorld* world = AsaApi::GetApiUtils().GetWorld();
            if (!world) return "";
            FString name;
            world->GetMapName(&name);
            return name.ToStringUTF8();
        }
        catch (...) { return ""; }
    }

    inline std::string SessionName()
    {
        try
        {
            AShooterGameState* state = AsaApi::GetApiUtils().GetGameState();
            if (!state) return "";
            return state->ServerSessionNameField().ToStringUTF8();
        }
        catch (...) { return ""; }
    }

    inline std::vector<std::string> NameTokens()
    {
        std::vector<std::string> tokens;
        const nlohmann::json& block = section("Server");

        if (block.contains("NameFromParams") && block["NameFromParams"].is_array())
            for (const auto& one : block["NameFromParams"])
                if (one.is_string()) tokens.push_back(one.get<std::string>());

        if (tokens.empty())
            tokens = { "-ServerName=", "-serverkey=", "-clustermap=", "?SessionName=" };

        return tokens;
    }

    inline void WorkOutWhoIAm()
    {
        myMap = MapLabel(RawMapName());

        std::string found = str("Server", "Name", "");
        std::string how = "the config";

        if (found.empty())
        {
            for (const std::string& token : NameTokens())
            {
                found = Param(token);
                if (!found.empty()) { how = "the launch line at " + token; break; }
            }
        }

        if (found.empty() && get<bool>("Server", "UseSessionName", false))
        {
            found = SessionName();
            if (!found.empty()) how = "the session name";
        }

        if (found.empty()) { found = myMap; how = "the map name"; }
        if (found.empty()) { found = "ARK Server"; how = "nothing, so I made one up"; }

        myName = found;

        const std::string wantedId = str("Server", "Id", "");
        myId = Slug(wantedId.empty() ? myName : wantedId);
        if (myId.empty()) myId = "server";

        if (isDebug)
            Log::GetLog()->info("I am calling myself {} with the id {}, and I got that from {}.", myName, myId, how);
    }

    inline std::filesystem::path ShareRoot()
    {
        if (!get<bool>("Cluster", "Enabled", true)) return {};

        std::string root = str("Cluster", "SharedPath", "");
        if (root.empty()) root = Param("-ClusterDirOverride=");
        if (root.empty()) return {};

        while (!root.empty() && (root.back() == '\\' || root.back() == '/')) root.pop_back();
        if (root.empty()) return {};

        const std::string folder = str("Cluster", "FolderName", "BountyBoard");
        return std::filesystem::path(root) / (folder.empty() ? std::string("BountyBoard") : folder);
    }

    inline void OpenShare()
    {
        shareOn = false;
        shareDir = ShareRoot();
        if (shareDir.empty()) return;

        std::error_code oops;
        std::filesystem::create_directories(shareDir, oops);
        if (oops)
        {
            if (!shareMoaned)
            {
                shareMoaned = true;
                Log::GetLog()->warn("I could not open the shared cluster folder at {}. Every map will keep its own board until that path works. The reason given was: {}",
                    shareDir.string(), oops.message());
            }
            return;
        }

        shareOn = true;
        if (isDebug)
            Log::GetLog()->info("The shared cluster folder is {}.", shareDir.string());
    }

    inline int HowManyOnline()
    {
        try
        {
            int seen = 0;
            auto& list = AsaApi::GetApiUtils().GetWorld()->PlayerControllerListField();
            for (TWeakObjectPtr<APlayerController> weak : list) if (weak.Get()) ++seen;
            return seen;
        }
        catch (...) { return 0; }
    }

    inline std::vector<std::string> WhoIsOnline()
    {
        std::vector<std::string> here;
        try
        {
            auto& u = AsaApi::GetApiUtils();
            auto& list = u.GetWorld()->PlayerControllerListField();
            for (TWeakObjectPtr<APlayerController> weak : list)
            {
                auto* pc = static_cast<AShooterPlayerController*>(weak.Get());
                if (!pc) continue;
                const std::string eos = u.GetEOSIDFromController(pc).ToStringUTF8();
                if (!eos.empty()) here.push_back(eos);
            }
        }
        catch (...) {}
        return here;
    }

    inline nlohmann::json TrailCard()
    {
        nlohmann::json watch = nlohmann::json::array();
        if (!get<bool>("Tracking", "Enabled", true)) return watch;

        const long long now = Store::Now();
        const long long keep = static_cast<long long>(get<int>("Tracking", "KeepHours", 168)) * 3600;
        const int cap = get<int>("Tracking", "MaxRows", 200);

        std::unordered_map<std::string, long long> when;
        std::unordered_map<std::string, bool> up;

        for (const auto& [eos, s] : Store::seen)
        {
            if (eos.empty() || s.at <= 0) continue;
            if (keep > 0 && now - s.at > keep) continue;
            when[eos] = s.at;
            up[eos] = false;
        }

        for (const std::string& eos : WhoIsOnline())
        {
            when[eos] = now;
            up[eos] = true;
        }

        std::vector<std::pair<long long, std::string>> order;
        order.reserve(when.size());
        for (const auto& [eos, at] : when) order.push_back({ at, eos });

        std::sort(order.begin(), order.end(),
            [](const auto& l, const auto& r) { return l.first > r.first; });

        if (cap > 0 && static_cast<int>(order.size()) > cap)
            order.resize(static_cast<std::size_t>(cap));

        for (const auto& [at, eos] : order)
            watch.push_back({ { "eos", eos }, { "at", at }, { "on", up[eos] } });

        return watch;
    }

    inline void Publish()
    {
        if (!shareOn || myId.empty()) return;

        nlohmann::json rows = nlohmann::json::array();
        for (auto& [eos, b] : Store::bounties)
        {
            if (b.pool <= 0) continue;
            int level = 0;
            auto known = Store::seen.find(eos);
            if (known != Store::seen.end()) level = known->second.level;

            rows.push_back({
                { "eos", eos }, { "name", b.targetName }, { "pool", b.pool },
                { "housePool", b.housePool }, { "level", level }
            });
        }

        nlohmann::json card;
        card["id"] = myId;
        card["name"] = myName;
        card["map"] = myMap;
        card["at"] = Store::Now();
        card["online"] = HowManyOnline();
        card["bounties"] = rows;
        card["watch"] = TrailCard();

        const std::filesystem::path landing = shareDir / (myId + ".json");
        const std::filesystem::path scratch = shareDir / (myId + ".writing");

        {
            std::ofstream out{ scratch, std::ios::trunc };
            if (!out.is_open())
            {
                if (!shareMoaned)
                {
                    shareMoaned = true;
                    Log::GetLog()->warn("I could not write my map's file into the shared cluster folder, so the other maps will not see my bounties. Check that {} can be written to.",
                        shareDir.string());
                }
                return;
            }
            out << card.dump();
        }

        std::error_code oops;
        std::filesystem::rename(scratch, landing, oops);
        if (oops)
        {
            std::filesystem::remove(scratch, oops);
            return;
        }
    }

    inline void ReadPeers()
    {
        peers.clear();
        if (!shareOn) return;

        const long long now = Store::Now();
        const long long stale = get<int>("Cluster", "StaleAfterSeconds", 180);

        std::error_code oops;
        for (const auto& entry : std::filesystem::directory_iterator(shareDir, oops))
        {
            if (oops) break;
            if (!entry.is_regular_file()) continue;
            if (entry.path().extension() != ".json") continue;

            const std::string stem = entry.path().stem().string();
            if (stem == myId || stem.empty() || stem[0] == '_') continue;

            std::ifstream in{ entry.path() };
            if (!in.is_open()) continue;

            nlohmann::json card;
            try { in >> card; } catch (...) { continue; }
            if (!card.is_object()) continue;

            Peer p;
            p.id = card.value("id", stem);
            p.name = card.value("name", p.id);
            p.map = card.value("map", std::string(""));
            p.at = card.value("at", 0LL);
            p.online = card.value("online", 0);

            if (stale > 0 && p.at > 0 && now - p.at > stale) continue;

            if (card.contains("bounties") && card["bounties"].is_array())
            {
                for (const auto& one : card["bounties"])
                {
                    if (!one.is_object()) continue;
                    Row r;
                    r.eos = one.value("eos", std::string(""));
                    r.name = one.value("name", std::string(""));
                    r.pool = one.value("pool", 0LL);
                    r.housePool = one.value("housePool", 0LL);
                    r.level = one.value("level", 0);
                    if (r.pool > 0) p.rows.push_back(r);
                }
            }

            if (card.contains("watch") && card["watch"].is_array())
            {
                for (const auto& one : card["watch"])
                {
                    if (!one.is_object()) continue;
                    Mark m;
                    m.eos = one.value("eos", std::string(""));
                    m.at = one.value("at", 0LL);
                    m.on = one.value("on", false);
                    if (!m.eos.empty()) p.trail.push_back(m);
                }
            }

            peers.push_back(p);
        }

        std::sort(peers.begin(), peers.end(),
            [](const Peer& l, const Peer& r) { return l.id < r.id; });
    }

    inline void ElectSpeaker()
    {
        const std::string pinned = str("Discord", "Speaker", "");

        if (!pinned.empty())
        {
            const std::string want = Quiet(pinned);
            amSpeaker = want == Quiet(myName) || want == Quiet(myId);
            return;
        }

        if (!shareOn) { amSpeaker = true; return; }

        std::string best = myId;
        for (const Peer& p : peers) if (p.id < best) best = p.id;
        amSpeaker = best == myId;
    }

    inline void Beat()
    {
        Publish();
        ReadPeers();
        ElectSpeaker();
    }

    inline void Withdraw()
    {
        if (!shareOn || myId.empty()) return;
        std::error_code oops;
        std::filesystem::remove(shareDir / (myId + ".json"), oops);
    }

    inline int MapsUp() { return static_cast<int>(peers.size()) + 1; }

    inline std::vector<WideRow> Everything()
    {
        std::vector<WideRow> all;

        for (auto& [eos, b] : Store::bounties)
        {
            if (b.pool <= 0) continue;
            WideRow w;
            w.server = myName;
            w.here = true;
            w.row.eos = eos;
            w.row.name = b.targetName;
            w.row.pool = b.pool;
            w.row.housePool = b.housePool;
            auto known = Store::seen.find(eos);
            if (known != Store::seen.end()) w.row.level = known->second.level;
            all.push_back(w);
        }

        for (const Peer& p : peers)
            for (const Row& r : p.rows)
            {
                WideRow w;
                w.server = p.name;
                w.here = false;
                w.row = r;
                all.push_back(w);
            }

        std::sort(all.begin(), all.end(),
            [](const WideRow& l, const WideRow& r) { return l.row.pool > r.row.pool; });

        return all;
    }

    inline bool ClusterWide()
    {
        return shareOn && get<bool>("Cluster", "ShowOtherMapsInGame", true) && !peers.empty();
    }

    inline std::filesystem::path NotePath(const char* stem)
    {
        if (!shareOn) return {};
        return shareDir / stem;
    }
}
