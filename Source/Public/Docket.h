#pragma once

#include "BountyBoard.h"
#include "Config.h"
#include "Store.h"
#include "Game.h"
#include "Precinct.h"
#include "Lang.h"

#include "NordPanel.h"

#include "json.hpp"

#include <algorithm>
#include <string>
#include <vector>

namespace BountyBoard::Docket
{
    inline constexpr int paneEra = 2;
    inline constexpr const char* paneName = "bounty";
    inline constexpr const char* paneCmd = "NBB.Bounty";
    inline constexpr const char* wireHead = "NBB.";
    inline constexpr const char* wirePanel = "NBB.Panel";
    inline constexpr const char* wirePing = "NBB.Ping";
    inline constexpr const char* wireEcho = "NBB.Got";

    using NordPanel::wireOn;
    using NordPanel::modEra;
    using NordPanel::blind;
    using NordPanel::WantIt;
    using NordPanel::BadgeTag;
    using NordPanel::BadgePath;
    using NordPanel::MastPath;
    using NordPanel::NeedsShake;
    using NordPanel::PerPage;
    using NordPanel::TopCount;
    using NordPanel::Live;
    using NordPanel::Badge;
    using NordPanel::Wearing;
    using NordPanel::Worn;
    using NordPanel::Ready;
    using NordPanel::Hand;
    using NordPanel::Money;
    using NordPanel::Slip;

    inline bool Pong(AShooterPlayerController* pc)
    {
        Slip slip;
        slip.face = Lang::Get("pane_title");
        slip.under = Lang::Get("pane_pong");
        slip.Key("ping", Lang::Get("pane_ping"));
        return Hand(pc, slip.Out());
    }

    inline void Sheet(AShooterPlayerController* pc, int page)
    {
        if (pc == nullptr || !WantIt())
            return;

        if (page < 1)
            page = 1;

        const int perPage = PerPage();

        Slip slip;
        slip.face = Lang::Get("pane_title");

        std::vector<std::pair<std::string, long long>> lines;
        std::string where = Precinct::myName;

        if (Precinct::ClusterWide())
        {
            const std::vector<Precinct::WideRow> wide = Precinct::Everything();
            for (const Precinct::WideRow& one : wide)
                lines.push_back({ one.row.name.empty() ? std::string("Unknown") : one.row.name, one.row.pool });
            where = Lang::Get("pane_sub_far", Precinct::MapsUp());
        }
        else
        {
            for (auto& [eos, bounty] : Store::bounties)
                if (bounty.pool > 0)
                    lines.push_back({ bounty.targetName.empty() ? std::string("Unknown") : bounty.targetName, bounty.pool });

            std::sort(lines.begin(), lines.end(),
                [](const auto& a, const auto& b) { return a.second > b.second; });
        }

        const int total = static_cast<int>(lines.size());
        const int pages = total == 0 ? 1 : (total + perPage - 1) / perPage;
        if (page > pages)
            page = pages;

        slip.home = "page:" + std::to_string(page);

        if (total == 0)
        {
            slip.under = Lang::Get("pane_sub_empty");
            slip.Row(Lang::Get("board_empty"), "", "grey");
        }
        else
        {
            std::string under = Precinct::ClusterWide()
                ? where
                : Lang::Get("pane_sub", where.c_str(), total);

            if (pages > 1)
                under += Lang::Get("pane_page_tail", page, pages);

            slip.under = under;

            const int from = (page - 1) * perPage;
            const int upto = (std::min)(from + perPage, total);

            for (int at = from; at < upto; ++at)
                slip.Row(std::to_string(at + 1) + ". " + lines[static_cast<std::size_t>(at)].first,
                    Money(lines[static_cast<std::size_t>(at)].second),
                    at == 0 ? "gold" : "white");
        }

        if (page > 1)
            slip.Key("page:" + std::to_string(page - 1), Lang::Get("pane_prev"));
        if (page < pages)
            slip.Key("page:" + std::to_string(page + 1), Lang::Get("pane_next"));

        slip.Key("mine", Lang::Get("pane_mine"));
        slip.Key("top", Lang::Get("pane_top"));

        if (!Store::frozen)
            slip.Ask("place", Lang::Get("pane_place"), Lang::Get("pane_place_ask"));

        Hand(pc, slip.Out());
    }

    inline void Podium(AShooterPlayerController* pc, int page)
    {
        if (pc == nullptr || !WantIt())
            return;

        if (page < 1)
            page = 1;

        const int perPage = TopCount();

        Slip slip;
        slip.face = Lang::Get("pane_top_title");

        std::vector<const Store::Hunter*> best;
        for (auto& [eos, h] : Store::hunters)
            if (h.collected > 0)
                best.push_back(&h);

        std::sort(best.begin(), best.end(),
            [](const Store::Hunter* a, const Store::Hunter* b) { return a->collected > b->collected; });

        const int total = static_cast<int>(best.size());
        const int pages = total == 0 ? 1 : (total + perPage - 1) / perPage;
        if (page > pages)
            page = pages;

        slip.home = "top:" + std::to_string(page);

        std::string under = Lang::Get("pane_top_sub");
        if (pages > 1)
            under += Lang::Get("pane_page_tail", page, pages);
        slip.under = under;

        if (total == 0)
        {
            slip.Row(Lang::Get("hunters_empty"), "", "grey");
        }
        else
        {
            const int from = (page - 1) * perPage;
            const int upto = (std::min)(from + perPage, total);

            for (int at = from; at < upto; ++at)
                slip.Row(std::to_string(at + 1) + ". " + (best[static_cast<std::size_t>(at)]->name.empty()
                        ? std::string("Unknown") : best[static_cast<std::size_t>(at)]->name),
                    Lang::Get("pane_top_right",
                        Money(best[static_cast<std::size_t>(at)]->collected).c_str(),
                        best[static_cast<std::size_t>(at)]->claims),
                    at == 0 ? "gold" : "white");
        }

        if (page > 1)
            slip.Key("top:" + std::to_string(page - 1), Lang::Get("pane_prev"));
        if (page < pages)
            slip.Key("top:" + std::to_string(page + 1), Lang::Get("pane_next"));

        slip.Key("page:1", Lang::Get("pane_back"));
        Hand(pc, slip.Out());
    }

    inline void Ledger(AShooterPlayerController* pc)
    {
        if (pc == nullptr || !WantIt())
            return;

        const std::string eos = Game::EosOf(pc);

        Slip slip;
        slip.face = Lang::Get("pane_mine_title");

        auto onMe = Store::bounties.find(eos);
        if (onMe != Store::bounties.end() && onMe->second.pool > 0)
            slip.under = Lang::Get("pane_on_you", Money(onMe->second.pool).c_str());
        else
            slip.under = Lang::Get("pane_clear");

        int mine = 0;
        for (auto& [targetEos, bounty] : Store::bounties)
        {
            auto put = bounty.placers.find(eos);
            if (put == bounty.placers.end())
                continue;

            if (mine >= PerPage())
                break;

            slip.Row(bounty.targetName.empty() ? std::string("a player") : bounty.targetName,
                Money(put->second), "red");
            mine++;
        }

        if (mine == 0)
            slip.Row(Lang::Get("mine_none"), "", "grey");

        slip.Key("page:1", Lang::Get("pane_back"));
        Hand(pc, slip.Out());
    }

    inline bool Choices(AShooterPlayerController* pc)
    {
        if (pc == nullptr || !WantIt())
            return false;

        const std::string eos = Game::EosOf(pc);
        auto slate = Lineup::pending.find(eos);
        if (slate == Lineup::pending.end() || slate->second.shown.empty())
            return false;

        if (Store::Now() - slate->second.at > static_cast<long long>(Lineup::PickWindow()))
            return false;

        Slip slip;
        slip.face = Lang::Get("pane_pick_title");
        slip.under = Lang::Get("pane_pick_sub");

        for (std::size_t at = 0; at < slate->second.shown.size(); ++at)
        {
            const std::string number = std::to_string(at + 1);
            slip.Row(number + ". " + slate->second.shown[at], "", "white");
            slip.Key("pick:" + number, number + ". " + slate->second.shown[at]);
        }

        slip.Key("page:1", Lang::Get("pane_back"));
        Hand(pc, slip.Out());
        return true;
    }

    inline void PingBack(AShooterPlayerController* pc)
    {
        Pong(pc);
    }

    inline void HomeBack(AShooterPlayerController* pc)
    {
        Sheet(pc, 1);
    }

    inline void ClickBack(AShooterPlayerController* pc, const std::string& id, const std::vector<std::string>& bits)
    {
        if (id == "mine")
        {
            Ledger(pc);
            return;
        }

        if (id == "top")
        {
            Podium(pc, 1);
            return;
        }

        if (id.rfind("top:", 0) == 0)
        {
            int page = 1;
            try { page = std::stoi(id.substr(4)); }
            catch (const std::exception&) { page = 1; }
            Podium(pc, page);
            return;
        }

        if (id.rfind("page:", 0) == 0)
        {
            int page = 1;
            try { page = std::stoi(id.substr(5)); }
            catch (const std::exception&) { page = 1; }
            Sheet(pc, page);
            return;
        }

        if (id.rfind("pick:", 0) == 0)
        {
            Game::PlaceByText(pc, "#" + id.substr(5), 0);
            if (!Choices(pc)) Sheet(pc, 1);
            return;
        }

        if (id == "place")
        {
            long long amount = 0;
            const bool tail = bits.size() >= 4 && Lineup::ReadStake(bits.back(), amount);
            const bool head = !tail && bits.size() >= 4 && Lineup::ReadStake(bits[2], amount);

            if (bits.size() < 3)
            {
                AsaApi::GetApiUtils().SendServerMessage(pc, FColorList::Yellow, "{}",
                    Lang::Get("pane_place_ask").c_str());
                Sheet(pc, 1);
                return;
            }

            std::string who;
            const std::size_t from = head ? 3 : 2;
            const std::size_t upto = tail ? bits.size() - 1 : bits.size();

            for (std::size_t at = from; at < upto; ++at)
            {
                if (!who.empty()) who += " ";
                who += bits[at];
            }

            if (who.empty())
            {
                AsaApi::GetApiUtils().SendServerMessage(pc, FColorList::Yellow, "{}",
                    Lang::Get("pane_place_ask").c_str());
                Sheet(pc, 1);
                return;
            }

            Game::PlaceByText(pc, who, amount);
            if (!Choices(pc)) Sheet(pc, 1);
            return;
        }

        Sheet(pc, 1);
    }

    inline void Enroll()
    {
        NordPanel::me.name = paneName;
        NordPanel::me.cmd = paneCmd;
        NordPanel::me.head = wireHead;
        NordPanel::me.era = paneEra;
        NordPanel::me.onPing = &PingBack;
        NordPanel::me.onHome = &HomeBack;
        NordPanel::me.onClick = &ClickBack;
        NordPanel::Configure(section("Panel"), isDebug);
        NordPanel::Forget();
    }
}
