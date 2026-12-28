#pragma once

#include "BountyBoard.h"

#include "NordPanel.h"

#include "json.hpp"

#include <algorithm>
#include <cctype>
#include <string>
#include <utility>
#include <vector>

namespace BountyBoard::Poster
{
    enum class Mood { Calm, Hunted, Frozen };

    struct Swatch
    {
        std::string head;
        std::string headSmall;
        std::string title;
        std::string sub;
        std::string row;
        std::string quiet;
        std::string first;
        std::string second;
        std::string third;
        std::string warm;
        std::string hot;
        std::string onYou;
        std::string yours;
        std::string good;
        std::string keyText;
        std::string keyBack;
        std::string placeBack;
        std::string homeBack;
        std::string rowKey;
        std::string backdrop;
        std::string backdropHunted;
        std::string backdropFrozen;
    };

    inline Swatch now;
    inline std::string image;
    inline std::vector<std::pair<long long, std::string>> steps;
    inline bool on = false;
    inline bool showHead = true;
    inline bool heat = true;
    inline bool podium = true;
    inline bool markYou = true;
    inline bool moods = true;
    inline bool viewKeys = true;
    inline bool themeMoaned = false;

    inline const nlohmann::json& Block() { return section("PanelLook"); }

    inline bool Flag(const char* key, bool fallback)
    {
        const nlohmann::json& b = Block();
        return b.contains(key) && b[key].is_boolean() ? b[key].get<bool>() : fallback;
    }

    inline std::string Word(const nlohmann::json& from, const char* key)
    {
        return from.contains(key) && from[key].is_string() ? from[key].get<std::string>() : std::string();
    }

    inline std::string Tidy(std::string text)
    {
        while (!text.empty() && std::isspace(static_cast<unsigned char>(text.back()))) text.pop_back();
        std::size_t lead = 0;
        while (lead < text.size() && std::isspace(static_cast<unsigned char>(text[lead]))) ++lead;
        return text.substr(lead);
    }

    inline std::string Ink(const std::string& raw)
    {
        const std::string text = Tidy(raw);
        if (text.empty())
            return "";
        if (text[0] == '#')
            return NordPanel::Hex(text);
        return text;
    }

    inline std::string Lowered(std::string text)
    {
        std::transform(text.begin(), text.end(), text.begin(),
            [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return text;
    }

    inline Swatch Wanted()
    {
        Swatch s;
        s.head = "#E8C36A";
        s.headSmall = "#B9A27C";
        s.title = "#F4D58D";
        s.sub = "#EDE4CF";
        s.row = "#F1E8D4";
        s.quiet = "#9A9284";
        s.first = "#FFD24A";
        s.second = "#D5DBE3";
        s.third = "#D08B4C";
        s.warm = "#FFA94D";
        s.hot = "#FF6A3D";
        s.onYou = "#FF4D3D";
        s.yours = "#7FD6FF";
        s.good = "#8CE99A";
        s.keyText = "#FFF4DC";
        s.keyBack = "#7A5230";
        s.placeBack = "#2E8B3D";
        s.homeBack = "#4A5568";
        s.rowKey = "#FFD24A";
        s.backdrop = "#F2DFC0";
        s.backdropHunted = "#FF9A8C";
        s.backdropFrozen = "#A9CCFF";
        return s;
    }

    inline Swatch Midnight()
    {
        Swatch s;
        s.head = "#7FB2FF";
        s.headSmall = "#6C7A99";
        s.title = "#B7D3FF";
        s.sub = "#D6E2F5";
        s.row = "#E3ECFA";
        s.quiet = "#7C879C";
        s.first = "#FFE27A";
        s.second = "#C9D4E8";
        s.third = "#C59A6B";
        s.warm = "#C79BFF";
        s.hot = "#FF7AD9";
        s.onYou = "#FF5C7A";
        s.yours = "#6FE3E1";
        s.good = "#7CF0B0";
        s.keyText = "#EAF2FF";
        s.keyBack = "#2B4C8C";
        s.placeBack = "#1F8A70";
        s.homeBack = "#3B4252";
        s.rowKey = "#7FB2FF";
        s.backdrop = "#9DB4E6";
        s.backdropHunted = "#D98CB3";
        s.backdropFrozen = "#8FD3FF";
        return s;
    }

    inline Swatch Ember()
    {
        Swatch s;
        s.head = "#FF8A3D";
        s.headSmall = "#B5764F";
        s.title = "#FFB066";
        s.sub = "#F7E1D0";
        s.row = "#FBEADB";
        s.quiet = "#A08878";
        s.first = "#FFE066";
        s.second = "#E0D6CF";
        s.third = "#D9824A";
        s.warm = "#FF9F43";
        s.hot = "#FF5A36";
        s.onYou = "#FF3B30";
        s.yours = "#FFD1A1";
        s.good = "#B5E48C";
        s.keyText = "#FFF1E6";
        s.keyBack = "#9C3D1B";
        s.placeBack = "#C2410C";
        s.homeBack = "#57423A";
        s.rowKey = "#FFB066";
        s.backdrop = "#FFC9A3";
        s.backdropHunted = "#FF8A7A";
        s.backdropFrozen = "#B8C7E0";
        return s;
    }

    inline Swatch Frost()
    {
        Swatch s;
        s.head = "#8FE3FF";
        s.headSmall = "#7FA3B5";
        s.title = "#C8F1FF";
        s.sub = "#E6F7FF";
        s.row = "#F0FAFF";
        s.quiet = "#8FA3AD";
        s.first = "#FFF2A8";
        s.second = "#DCE8EE";
        s.third = "#C9A27E";
        s.warm = "#9BE7C4";
        s.hot = "#5CE1E6";
        s.onYou = "#FF6B8B";
        s.yours = "#B8C7FF";
        s.good = "#9BE7C4";
        s.keyText = "#F0FAFF";
        s.keyBack = "#2F6F8F";
        s.placeBack = "#2A9D8F";
        s.homeBack = "#465A66";
        s.rowKey = "#8FE3FF";
        s.backdrop = "#BFE6F5";
        s.backdropHunted = "#F2A6B8";
        s.backdropFrozen = "#8FD3FF";
        return s;
    }

    inline Swatch Stock(const std::string& theme)
    {
        const std::string want = Lowered(Tidy(theme));

        if (want.empty() || want == "wanted") return Wanted();
        if (want == "midnight") return Midnight();
        if (want == "ember") return Ember();
        if (want == "frost") return Frost();
        if (want == "plain") return Swatch();

        if (!themeMoaned)
        {
            themeMoaned = true;
            Log::GetLog()->warn("I do not know a PanelLook Theme called {}, so I am using Wanted. The ones I know are Wanted, Midnight, Ember, Frost and Plain.", theme);
        }
        return Wanted();
    }

    inline void Lay(std::string& slot, const nlohmann::json& custom, const char* key)
    {
        const std::string picked = Word(custom, key);
        if (!Tidy(picked).empty())
            slot = picked;
        slot = Ink(slot);
    }

    inline void Mix()
    {
        const nlohmann::json& b = Block();

        on = Flag("Enabled", true);
        showHead = Flag("ShowHeader", true);
        heat = Flag("HeatColors", true);
        podium = Flag("PodiumColors", true);
        markYou = Flag("MarkYourRows", true);
        moods = Flag("MoodBackdrop", true);
        viewKeys = Flag("ViewButtons", true);
        image = Tidy(Word(b, "BackdropImage"));
        themeMoaned = false;

        static const nlohmann::json none = nlohmann::json::object();
        const nlohmann::json& custom = b.contains("Colors") && b["Colors"].is_object() ? b["Colors"] : none;

        Swatch s = Stock(Word(b, "Theme"));
        Lay(s.head, custom, "Header");
        Lay(s.headSmall, custom, "HeaderSmall");
        Lay(s.title, custom, "Title");
        Lay(s.sub, custom, "SubTitle");
        Lay(s.row, custom, "Row");
        Lay(s.quiet, custom, "Quiet");
        Lay(s.first, custom, "First");
        Lay(s.second, custom, "Second");
        Lay(s.third, custom, "Third");
        Lay(s.warm, custom, "Warm");
        Lay(s.hot, custom, "Hot");
        Lay(s.onYou, custom, "OnYou");
        Lay(s.yours, custom, "Yours");
        Lay(s.good, custom, "Good");
        Lay(s.keyText, custom, "ButtonText");
        Lay(s.keyBack, custom, "Button");
        Lay(s.placeBack, custom, "PlaceButton");
        Lay(s.homeBack, custom, "BackButton");
        Lay(s.rowKey, custom, "RowButton");
        Lay(s.backdrop, custom, "Backdrop");
        Lay(s.backdropHunted, custom, "BackdropHunted");
        Lay(s.backdropFrozen, custom, "BackdropFrozen");
        now = s;

        steps.clear();
        if (b.contains("Heat") && b["Heat"].is_array())
        {
            for (const nlohmann::json& one : b["Heat"])
            {
                if (!one.is_object() || !one.contains("AtLeast") || !one["AtLeast"].is_number())
                    continue;

                const std::string shade = Ink(Word(one, "Color"));
                if (shade.empty())
                    continue;

                steps.push_back({ one["AtLeast"].get<long long>(), shade });
            }

            std::sort(steps.begin(), steps.end(),
                [](const auto& a, const auto& b2) { return a.first < b2.first; });
        }

        if (isDebug)
            Log::GetLog()->info("Window colors are {}. Theme {}, {} heat steps of my own, header {}, view buttons {}.",
                on ? "on" : "off", Word(b, "Theme").empty() ? std::string("Wanted") : Word(b, "Theme"),
                steps.size(), showHead ? "shown" : "hidden", viewKeys ? "on" : "off");
    }

    inline std::string Or(const std::string& shade, const char* fallback)
    {
        return shade.empty() ? std::string(fallback) : shade;
    }

    inline std::string Plain() { return on ? Or(now.row, "white") : std::string("white"); }
    inline std::string Faded() { return on ? Or(now.quiet, "grey") : std::string("grey"); }
    inline std::string Crown() { return on ? Or(now.first, "gold") : std::string("gold"); }
    inline std::string Staked() { return on ? Or(now.yours, "red") : std::string("red"); }
    inline std::string Danger() { return on ? Or(now.onYou, "red") : std::string("red"); }
    inline std::string Fine() { return on ? Or(now.good, "green") : std::string("white"); }

    inline std::string Shade(long long pool, long long biggest)
    {
        if (!on || !heat)
            return Plain();

        if (!steps.empty())
        {
            std::string picked = Plain();
            for (const auto& step : steps)
                if (pool >= step.first)
                    picked = step.second;
            return picked;
        }

        if (biggest <= 0)
            return Plain();

        if (pool * 100 >= biggest * 75) return Or(now.hot, "red");
        if (pool * 100 >= biggest * 40) return Or(now.warm, "orange");
        return Plain();
    }

    inline std::string Rank(int place)
    {
        if (!on || !podium)
            return place == 0 ? std::string("gold") : std::string("white");

        if (place == 0) return Or(now.first, "gold");
        if (place == 1) return Or(now.second, "white");
        if (place == 2) return Or(now.third, "white");
        return Plain();
    }

    inline std::string KeyInk() { return on ? now.keyText : std::string(); }
    inline std::string KeyPaint() { return on ? now.keyBack : std::string(); }
    inline std::string PlacePaint() { return on ? now.placeBack : std::string(); }
    inline std::string HomePaint() { return on ? now.homeBack : std::string(); }
    inline std::string RowKeyInk() { return on ? now.rowKey : std::string(); }

    inline void Dress(NordPanel::Slip& slip, Mood mood)
    {
        if (!on)
            return;

        slip.topTint = now.head;
        slip.topUnderTint = now.headSmall;
        slip.faceTint = now.title;
        slip.underTint = now.sub;
        slip.backImage = image;

        slip.backTint = now.backdrop;
        if (moods && mood == Mood::Hunted && !now.backdropHunted.empty())
            slip.backTint = now.backdropHunted;
        if (moods && mood == Mood::Frozen && !now.backdropFrozen.empty())
            slip.backTint = now.backdropFrozen;
    }
}
