#pragma once

#include "BountyBoard.h"
#include "Version.h"
#include "Store.h"
#include "Precinct.h"
#include "Lang.h"
#include "Requests.h"

#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <unordered_map>

namespace BountyBoard::Marquee
{
    inline bool inFlight = false;
    inline bool hookMoaned = false;
    inline long long lastPainted = 0;

    inline std::string Hook()
    {
        const std::string own = str("Board", "WebhookURL", "");
        return own.empty() ? str("Discord", "WebhookURL", "") : own;
    }

    inline std::string Fingerprint(const std::string& url)
    {
        if (url.size() < 10) return url;
        return std::to_string(url.size()) + ":" + url.substr(url.size() - 8);
    }

    inline void SplitUrl(const std::string& url, std::string& stem, std::string& query)
    {
        const std::string::size_type mark = url.find('?');
        if (mark == std::string::npos) { stem = url; query.clear(); return; }
        stem = url.substr(0, mark);
        query = url.substr(mark + 1);
    }

    inline std::string ReadNote(std::string& hook)
    {
        if (Precinct::shareOn)
        {
            const std::filesystem::path path = Precinct::NotePath("_board.json");
            std::ifstream in{ path };
            if (!in.is_open()) return "";

            nlohmann::json card;
            try { in >> card; } catch (...) { return ""; }
            if (!card.is_object()) return "";

            hook = card.value("hook", std::string(""));
            return card.value("note", std::string(""));
        }

        hook = Store::boardHook;
        return Store::boardNote;
    }

    inline void WriteNote(const std::string& note, const std::string& hook)
    {
        if (Precinct::shareOn)
        {
            const std::filesystem::path landing = Precinct::NotePath("_board.json");
            const std::filesystem::path scratch = Precinct::NotePath("_board.writing");

            {
                std::ofstream out{ scratch, std::ios::trunc };
                if (!out.is_open()) return;
                nlohmann::json card;
                card["note"] = note;
                card["hook"] = hook;
                card["at"] = Store::Now();
                card["by"] = Precinct::myId;
                out << card.dump();
            }

            std::error_code oops;
            std::filesystem::rename(scratch, landing, oops);
            if (oops) std::filesystem::remove(scratch, oops);
            return;
        }

        Store::boardNote = note;
        Store::boardHook = hook;
        Store::MarkDirty();
    }

    inline std::string Money(long long amount)
    {
        std::string digits = std::to_string(amount);
        std::string out;
        int run = 0;
        for (std::string::size_type i = digits.size(); i > 0; --i)
        {
            out += digits[i - 1];
            if (++run == 3 && i > 1) { out += ','; run = 0; }
        }
        std::reverse(out.begin(), out.end());
        return out;
    }

    inline nlohmann::json Paint()
    {
        const int perMap = get<int>("Board", "MaxRowsPerMap", 5);
        const int mapCap = get<int>("Board", "MaxMaps", 12);

        std::map<std::string, std::vector<Precinct::WideRow>> byMap;
        for (const auto& wide : Precinct::Everything()) byMap[wide.server].push_back(wide);

        std::vector<std::string> quiet;
        quiet.push_back(Precinct::myName);
        for (const auto& p : Precinct::peers) quiet.push_back(p.name);

        long long grand = 0;
        long long open = 0;
        for (const auto& [where, rows] : byMap)
            for (const auto& one : rows) { grand += one.row.pool; ++open; }

        std::vector<std::pair<std::string, long long>> ranked;
        for (const auto& [where, rows] : byMap)
        {
            long long sum = 0;
            for (const auto& one : rows) sum += one.row.pool;
            ranked.push_back({ where, sum });
        }
        std::sort(ranked.begin(), ranked.end(),
            [](const auto& l, const auto& r) { return l.second > r.second; });

        nlohmann::json fields = nlohmann::json::array();
        int shownMaps = 0;

        for (const auto& [where, sum] : ranked)
        {
            if (shownMaps >= mapCap) break;

            const auto& rows = byMap[where];
            std::string body;
            int shownRows = 0;

            for (const auto& one : rows)
            {
                if (shownRows >= perMap) break;
                const std::string who = one.row.name.empty() ? std::string("Unknown") : one.row.name;
                body += "`" + Money(one.row.pool) + "`  " + who;
                if (one.row.housePool > 0) body += "  (server)";
                body += "\n";
                ++shownRows;
            }

            if (static_cast<int>(rows.size()) > shownRows)
                body += Lang::Get("board_more_here", static_cast<long long>(rows.size() - shownRows)) + "\n";

            if (!body.empty())
            {
                fields.push_back({ { "name", where }, { "value", body }, { "inline", true } });
                quiet.erase(std::remove(quiet.begin(), quiet.end(), where), quiet.end());
                ++shownMaps;
            }
        }

        if (!quiet.empty())
        {
            std::string list;
            for (const auto& where : quiet) { if (!list.empty()) list += ", "; list += where; }
            fields.push_back({ { "name", Lang::Get("board_quiet_head") }, { "value", list }, { "inline", false } });
        }

        const long long now = Store::Now();
        const std::string total = Money(grand);

        std::string foot = std::string("BountyBoard v") + PLUGIN_VERSION;
        const std::string brand = str("Discord", "ServerName", "");
        if (!brand.empty()) foot += " | " + brand;

        nlohmann::json embed = {
            { "title", Lang::Get("board_title") },
            { "description", Lang::Get("board_line", open, total.c_str(), Precinct::MapsUp()) },
            { "color", 0xd4a017 },
            { "fields", fields },
            { "footer", { { "text", foot } } }
        };

        nlohmann::json payload;
        payload["username"] = str("Discord", "Username", "BountyBoard");
        payload["content"] = Lang::Get("board_stamp", now);
        payload["embeds"] = nlohmann::json::array({ embed });
        return payload;
    }

    inline void Fresh(const std::string& url, const std::string& body, const std::string& hookMark)
    {
        std::string stem, query;
        SplitUrl(url, stem, query);

        std::string post = stem + "?wait=true";
        if (!query.empty()) post += "&" + query;

        std::vector<std::string> headers;
        const bool away = API::Requests::Get().CreatePostRequest(
            post,
            [hookMark](bool good, std::string reply, std::unordered_map<std::string, std::string>) {
                inFlight = false;
                if (!good)
                {
                    if (!hookMoaned)
                    {
                        hookMoaned = true;
                        Log::GetLog()->warn("I could not put the cluster board up in Discord. The webhook said: {}", reply);
                    }
                    return;
                }
                try
                {
                    nlohmann::json back = nlohmann::json::parse(reply);
                    const std::string note = back.value("id", std::string(""));
                    if (!note.empty())
                    {
                        WriteNote(note, hookMark);
                        if (isDebug)
                            Log::GetLog()->info("The cluster board is now message {} and I will edit that one from here on.", note);
                    }
                }
                catch (...) {}
            },
            body, "application/json", headers);

        if (!away) inFlight = false;
    }

    inline void Send(const std::string& url, const std::string& body, const std::string& hookMark)
    {
        std::string knownHook;
        const std::string note = ReadNote(knownHook);

        if (note.empty() || knownHook != hookMark)
        {
            Fresh(url, body, hookMark);
            return;
        }

        std::string stem, query;
        SplitUrl(url, stem, query);

        std::string patch = stem + "/messages/" + note;
        if (!query.empty()) patch += "?" + query;

        std::vector<std::string> headers;
        const bool away = API::Requests::Get().CreatePatchRequest(
            patch,
            [url, body, hookMark](bool good, std::string reply) {
                if (good)
                {
                    inFlight = false;
                    if (isDebug) Log::GetLog()->info("I freshened up the cluster board in Discord.");
                    return;
                }
                if (isDebug)
                    Log::GetLog()->info("The old cluster board message would not take an edit, so I am putting a new one up. Discord said: {}", reply);
                WriteNote("", hookMark);
                Fresh(url, body, hookMark);
            },
            body, "application/json", headers);

        if (!away) inFlight = false;
    }

    inline bool Refresh(bool askedFor = false)
    {
        if (!get<bool>("Board", "Enabled", true)) return false;
        if (!get<bool>("Discord", "Enabled", false)) return false;
        if (!Precinct::amSpeaker && !askedFor) return false;
        if (inFlight) return false;

        const std::string url = Hook();
        if (url.empty())
        {
            if (!hookMoaned)
            {
                hookMoaned = true;
                Log::GetLog()->warn("You turned the cluster board on but I have no webhook to put it on. Fill in Board.WebhookURL or Discord.WebhookURL.");
            }
            return false;
        }

        const bool empty = Precinct::Everything().empty();
        if (empty && !get<bool>("Board", "PostWhenEmpty", true) && !askedFor) return false;

        const nlohmann::json payload = Paint();
        const std::string body = payload.dump(-1, ' ', false, nlohmann::json::error_handler_t::replace);

        inFlight = true;
        lastPainted = Store::Now();
        Send(url, body, Fingerprint(url));
        return true;
    }
}
