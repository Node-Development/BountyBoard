#pragma once

#include "BountyBoard.h"
#include "Version.h"
#include "Precinct.h"
#include "Requests.h"

#include <string>
#include <vector>
#include <unordered_map>
#include <ctime>

namespace BountyBoard::Notify
{
    struct Cell { std::string name; std::string value; bool row = true; };

    struct Card
    {
        std::string title;
        std::string description;
        int color = 0xe5504a;
        std::vector<Cell> fields;
        bool pingHere = false;
        long long unix = 0;
        std::string topic;
    };

    inline std::string PostRule(const std::string& topic)
    {
        const nlohmann::json& block = section("Discord");
        if (block.contains("Posts") && block["Posts"].is_object())
        {
            auto found = block["Posts"].find(topic);
            if (found != block["Posts"].end() && found->is_string())
                return Precinct::Quiet(found->get<std::string>());
        }
        return (topic == "Boot" || topic == "Hold") ? std::string("speaker") : std::string("all");
    }

    inline bool MayPost(const std::string& topic)
    {
        if (topic.empty()) return true;

        const std::string how = PostRule(topic);
        if (how == "off") return false;
        if (how == "speaker") return Precinct::amSpeaker;
        return true;
    }

    inline long long NowUnix() { return static_cast<long long>(std::time(nullptr)); }

    inline std::string when(long long unix = 0)
    {
        if (unix == 0) unix = NowUnix();
        return fmt::format("<t:{}:F> | <t:{}:R>", unix, unix);
    }

    inline std::string who(const std::string& name, const std::string& eos)
    {
        return fmt::format("**{}** `{}`", name.empty() ? std::string("Unknown") : name, eos);
    }

    inline std::string isoTime()
    {
        std::time_t t = std::time(nullptr);
        std::tm tm{};
        gmtime_s(&tm, &t);
        char buf[32];
        std::strftime(buf, sizeof(buf), "%Y-%m-%dT%H:%M:%SZ", &tm);
        return std::string(buf);
    }

    inline std::string footTag()
    {
        const std::string sv = str("Discord", "ServerName", "");
        std::string base = std::string("BountyBoard v") + PLUGIN_VERSION;
        if (!sv.empty()) base += " | " + sv;
        if (!Precinct::myName.empty() && Precinct::myName != sv) base += " | " + Precinct::myName;
        return base;
    }

    inline void push(const std::string& webhookUrl, const Card& e)
    {
        if (!get<bool>("Discord", "Enabled", false) || webhookUrl.empty())
            return;

        if (!MayPost(e.topic))
        {
            if (isDebug)
                Log::GetLog()->info("I kept the {} post to myself. Your Posts setting says {} and I am {} the speaker.",
                    e.topic, PostRule(e.topic), Precinct::amSpeaker ? "" : "not");
            return;
        }

        nlohmann::json fields = nlohmann::json::array();
        for (const auto& f : e.fields)
            fields.push_back({ {"name", f.name}, {"value", f.value}, {"inline", f.row} });

        fields.push_back({ {"name", "When"}, {"value", when(e.unix)}, {"inline", false} });

        nlohmann::json embed = {
            {"title", e.title},
            {"description", e.description},
            {"color", e.color},
            {"fields", fields},
            {"timestamp", isoTime()},
            {"author", { {"name", "BountyBoard"} }},
            {"footer", { {"text", footTag()} }}
        };
        nlohmann::json payload = {
            {"username", str("Discord", "Username", "BountyBoard")},
            {"embeds", nlohmann::json::array({embed})}
        };
        if (e.pingHere)
            payload["content"] = "@here";

        const std::string body = payload.dump(-1, ' ', false, nlohmann::json::error_handler_t::replace);
        std::vector<std::string> headers;

        API::Requests::Get().CreatePostRequest(
            webhookUrl,
            [](bool success, std::string result, std::unordered_map<std::string, std::string>) {
                if (!success)
                    Log::GetLog()->warn("I tried to post to Discord but the webhook turned me away. It said: {}", result);
                else if (isDebug)
                    Log::GetLog()->info("I posted to Discord just fine. The reply was: {}", result.empty() ? std::string("ok") : result);
            },
            body, "application/json", headers);
    }

    inline void note(const Card& e) { push(str("Discord", "WebhookURL", ""), e); }

    inline void note(const std::string& title, const std::string& description, int color, bool pingHere = false)
    {
        Card e; e.title = title; e.description = description; e.color = color; e.pingHere = pingHere;
        note(e);
    }
}
