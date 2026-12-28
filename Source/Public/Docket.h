#pragma once

#include "BountyBoard.h"
#include "Config.h"
#include "Store.h"
#include "Game.h"
#include "Precinct.h"
#include "Lang.h"
#include "Lineup.h"
#include "Trail.h"
#include "Poster.h"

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

    struct Line
    {
        std::string eos;
        std::string name;
        long long pool = 0;
    };

    inline bool OnMe(const std::string& eos)
    {
        auto hit = Store::bounties.find(eos);
        return hit != Store::bounties.end() && hit->second.pool > 0;
    }

    inline std::vector<Line> Wall()
    {
        std::vector<Line> lines;

        if (Precinct::ClusterWide())
        {
            for (const Precinct::WideRow& one : Precinct::Everything())
                lines.push_back({ one.row.eos, one.row.name.empty() ? std::string("Unknown") : one.row.name, one.row.pool });
            return lines;
        }

        for (auto& [eos, bounty] : Store::bounties)
            if (bounty.pool > 0)
                lines.push_back({ eos, bounty.targetName.empty() ? std::string("Unknown") : bounty.targetName, bounty.pool });

        std::sort(lines.begin(), lines.end(),
            [](const Line& a, const Line& b) { return a.pool > b.pool; });
        return lines;
    }

    inline void Masthead(Slip& slip, const std::string& eos, bool hunted)
    {
        if (!Poster::on)
            return;

        if (Poster::showHead)
        {
            long long pot = 0;
            int heads = 0;
            for (const Line& one : Wall())
            {
                pot += one.pool;
                heads++;
            }

            slip.top = Precinct::myName;
            slip.topUnder = heads == 0
                ? Lang::Get("pane_head_quiet")
                : Lang::Get("pane_head_pot", Money(pot).c_str(), heads);
        }

        Poster::Mood mood = Poster::Mood::Calm;
        if (hunted || OnMe(eos)) mood = Poster::Mood::Hunted;
        if (Store::frozen) mood = Poster::Mood::Frozen;
        Poster::Dress(slip, mood);
    }

    inline std::string TimeLeft(long long seconds)
    {
        if (seconds < 5400) return Lang::Get("pane_left_mins", (std::max)(1LL, seconds / 60));
        if (seconds < 172800) return Lang::Get("pane_left_hours", seconds / 3600);
        return Lang::Get("pane_left_days", seconds / 86400);
    }

    inline void ViewRow(Slip& slip, const std::string& left, const std::string& right,
        const std::string& tint, const std::string& eos)
    {
        if (Poster::viewKeys && !eos.empty())
            slip.Row(left, right, tint, "who:" + eos, Lang::Get("pane_view"), Poster::RowKeyInk());
        else
            slip.Row(left, right, tint);
    }

    inline bool Pong(AShooterPlayerController* pc)
    {
        Slip slip;
        slip.face = Lang::Get("pane_title");
        slip.under = Lang::Get("pane_pong");
        Masthead(slip, Game::EosOf(pc), false);
        slip.Key("ping", Lang::Get("pane_ping"), Poster::KeyInk(), Poster::PlacePaint());
        return Hand(pc, slip.Out());
    }

    inline void Sheet(AShooterPlayerController* pc, int page)
    {
        if (pc == nullptr || !WantIt())
            return;

        if (page < 1)
            page = 1;

        const int perPage = PerPage();
        const std::string me = Game::EosOf(pc);

        Slip slip;
        slip.face = Lang::Get("pane_title");

        const std::vector<Line> lines = Wall();
        const std::string where = Precinct::ClusterWide()
            ? Lang::Get("pane_sub_far", Precinct::MapsUp())
            : Precinct::myName;

        const int total = static_cast<int>(lines.size());
        const int pages = total == 0 ? 1 : (total + perPage - 1) / perPage;
        if (page > pages)
            page = pages;

        slip.home = "page:" + std::to_string(page);
        Masthead(slip, me, false);

        if (total == 0)
        {
            slip.under = Lang::Get("pane_sub_empty");
            slip.Row(Lang::Get("board_empty"), "", Poster::Faded());
        }
        else
        {
            std::string under = Precinct::ClusterWide()
                ? where
                : Lang::Get("pane_sub", where.c_str(), total);

            if (pages > 1)
                under += Lang::Get("pane_page_tail", page, pages);

            slip.under = under;

            const long long biggest = lines.front().pool;
            const int from = (page - 1) * perPage;
            const int upto = (std::min)(from + perPage, total);

            for (int at = from; at < upto; ++at)
            {
                const Line& one = lines[static_cast<std::size_t>(at)];
                const bool isMe = Poster::on && Poster::markYou && !me.empty() && one.eos == me;

                std::string tint = at == 0 ? Poster::Crown() : Poster::Shade(one.pool, biggest);
                std::string left = std::to_string(at + 1) + ". " + one.name;
                if (isMe)
                {
                    tint = Poster::Danger();
                    left += Lang::Get("pane_you_tag");
                }

                ViewRow(slip, left, Money(one.pool), tint, one.eos);
            }
        }

        if (page > 1)
            slip.Key("page:" + std::to_string(page - 1), Lang::Get("pane_prev"), Poster::KeyInk(), Poster::KeyPaint());
        if (page < pages)
            slip.Key("page:" + std::to_string(page + 1), Lang::Get("pane_next"), Poster::KeyInk(), Poster::KeyPaint());

        slip.Key("mine", Lang::Get("pane_mine"), Poster::KeyInk(), Poster::KeyPaint());
        slip.Key("top", Lang::Get("pane_top"), Poster::KeyInk(), Poster::KeyPaint());

        if (!Store::frozen)
            slip.Ask("place", Lang::Get("pane_place"), Lang::Get("pane_place_ask"), Poster::KeyInk(), Poster::PlacePaint());

        Hand(pc, slip.Out());
    }

    inline void Podium(AShooterPlayerController* pc, int page)
    {
        if (pc == nullptr || !WantIt())
            return;

        if (page < 1)
            page = 1;

        const int perPage = TopCount();
        const std::string me = Game::EosOf(pc);

        Slip slip;
        slip.face = Lang::Get("pane_top_title");

        std::vector<std::pair<std::string, const Store::Hunter*>> best;
        for (auto& [eos, h] : Store::hunters)
            if (h.collected > 0)
                best.push_back({ eos, &h });

        std::sort(best.begin(), best.end(),
            [](const auto& a, const auto& b) { return a.second->collected > b.second->collected; });

        const int total = static_cast<int>(best.size());
        const int pages = total == 0 ? 1 : (total + perPage - 1) / perPage;
        if (page > pages)
            page = pages;

        slip.home = "top:" + std::to_string(page);
        Masthead(slip, me, false);

        std::string under = Lang::Get("pane_top_sub");
        if (pages > 1)
            under += Lang::Get("pane_page_tail", page, pages);
        slip.under = under;

        if (total == 0)
        {
            slip.Row(Lang::Get("hunters_empty"), "", Poster::Faded());
        }
        else
        {
            const int from = (page - 1) * perPage;
            const int upto = (std::min)(from + perPage, total);

            for (int at = from; at < upto; ++at)
            {
                const auto& one = best[static_cast<std::size_t>(at)];
                const bool isMe = Poster::on && Poster::markYou && !me.empty() && one.first == me;

                std::string left = std::to_string(at + 1) + ". "
                    + (one.second->name.empty() ? std::string("Unknown") : one.second->name);
                if (isMe)
                    left += Lang::Get("pane_you_tag");

                slip.Row(left,
                    Lang::Get("pane_top_right", Money(one.second->collected).c_str(), one.second->claims),
                    isMe && at > 2 ? Poster::Fine() : Poster::Rank(at));
            }
        }

        if (page > 1)
            slip.Key("top:" + std::to_string(page - 1), Lang::Get("pane_prev"), Poster::KeyInk(), Poster::KeyPaint());
        if (page < pages)
            slip.Key("top:" + std::to_string(page + 1), Lang::Get("pane_next"), Poster::KeyInk(), Poster::KeyPaint());

        slip.Key("page:1", Lang::Get("pane_back"), Poster::KeyInk(), Poster::HomePaint());
        Hand(pc, slip.Out());
    }

    inline void Ledger(AShooterPlayerController* pc)
    {
        if (pc == nullptr || !WantIt())
            return;

        const std::string eos = Game::EosOf(pc);

        Slip slip;
        slip.face = Lang::Get("pane_mine_title");
        slip.home = "mine";
        Masthead(slip, eos, false);

        auto onMe = Store::bounties.find(eos);
        if (onMe != Store::bounties.end() && onMe->second.pool > 0)
        {
            slip.under = Lang::Get("pane_on_you", Money(onMe->second.pool).c_str());
            if (Poster::on)
                slip.underTint = Poster::Danger();
        }
        else
        {
            slip.under = Lang::Get("pane_clear");
            if (Poster::on)
                slip.underTint = Poster::Fine();
        }

        int mine = 0;
        for (auto& [targetEos, bounty] : Store::bounties)
        {
            auto put = bounty.placers.find(eos);
            if (put == bounty.placers.end())
                continue;

            if (mine >= PerPage())
                break;

            ViewRow(slip, bounty.targetName.empty() ? std::string("a player") : bounty.targetName,
                Money(put->second), Poster::Staked(), bounty.pool > 0 ? targetEos : std::string());
            mine++;
        }

        if (mine == 0)
            slip.Row(Lang::Get("mine_none"), "", Poster::Faded());

        slip.Key("page:1", Lang::Get("pane_back"), Poster::KeyInk(), Poster::HomePaint());
        Hand(pc, slip.Out());
    }

    inline void Casefile(AShooterPlayerController* pc, const std::string& eos)
    {
        if (pc == nullptr || !WantIt())
            return;

        const std::string me = Game::EosOf(pc);
        const long long now = Store::Now();

        const Store::Bounty* local = nullptr;
        std::string name;
        std::string postedOn;
        long long pool = 0;
        int level = 0;

        auto open = Store::bounties.find(eos);
        if (open != Store::bounties.end() && open->second.pool > 0)
        {
            local = &open->second;
            name = local->targetName;
            pool = local->pool;
            auto known = Store::seen.find(eos);
            if (known != Store::seen.end()) level = known->second.level;
        }
        else if (Precinct::ClusterWide())
        {
            for (const Precinct::WideRow& other : Precinct::Everything())
            {
                if (other.row.eos != eos || other.here)
                    continue;

                name = other.row.name;
                pool = other.row.pool;
                level = other.row.level;
                postedOn = other.server;
                break;
            }
        }

        if (eos.empty() || pool <= 0)
        {
            AsaApi::GetApiUtils().SendServerMessage(pc, FColorList::Yellow, "{}",
                Lang::Get("pane_file_gone").c_str());
            Sheet(pc, 1);
            return;
        }

        const bool isMe = !me.empty() && eos == me;

        Slip slip;
        slip.face = Lang::Get("pane_file_title", (name.empty() ? std::string("Unknown") : name).c_str());
        slip.under = Lang::Get(isMe ? "pane_file_you" : "pane_file_sub");
        slip.home = "who:" + eos;
        Masthead(slip, me, isMe);

        if (Poster::on)
        {
            slip.faceTint = Poster::Danger();
            if (isMe)
                slip.underTint = Poster::Danger();
        }

        slip.Row(Lang::Get("pane_file_price"), Money(pool), Poster::Crown());

        if (Trail::On())
        {
            const Trail::Sighting spot = Trail::Find(eos);
            if (Trail::Worth(spot))
                slip.Row(Lang::Get("pane_file_where"), Trail::Phrase(spot),
                    spot.online ? Poster::Fine() : Poster::Plain());
            else
                slip.Row(Lang::Get("pane_file_where"), Lang::Get("pane_file_nowhere"), Poster::Faded());
        }

        if (level > 0)
            slip.Row(Lang::Get("pane_file_level"), std::to_string(level), Poster::Plain());

        if (!postedOn.empty())
            slip.Row(Lang::Get("pane_file_map"), postedOn, Poster::Plain());

        if (local != nullptr)
        {
            slip.Row(Lang::Get("pane_file_backers"), std::to_string(local->placers.size()), Poster::Plain());

            auto put = local->placers.find(me);
            if (put != local->placers.end() && put->second > 0)
                slip.Row(Lang::Get("pane_file_yours"), Money(put->second), Poster::Staked());

            if (!local->reason.empty())
                slip.Row(Lang::Get("pane_file_reason"), local->reason, Poster::Plain());

            if (local->expiresAt > now)
            {
                const long long left = local->expiresAt - now;
                slip.Row(Lang::Get("pane_file_ends"), TimeLeft(left),
                    left < 3600 ? Poster::Danger() : Poster::Plain());
            }

            if (!Store::frozen && !isMe)
                slip.Ask("add:" + eos, Lang::Get("pane_file_add"), Lang::Get("pane_file_add_ask"),
                    Poster::KeyInk(), Poster::PlacePaint());
        }

        slip.Key("page:1", Lang::Get("pane_back"), Poster::KeyInk(), Poster::HomePaint());
        Hand(pc, slip.Out());

        if (isDebug)
            Log::GetLog()->info("I showed the wanted poster for {} [{}], worth {}. {}",
                name, eos, pool, local != nullptr ? "It is a bounty from this map." : "It came from another map.");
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
        Masthead(slip, eos, false);

        for (std::size_t at = 0; at < slate->second.shown.size(); ++at)
        {
            const std::string number = std::to_string(at + 1);
            slip.Row(number + ". " + slate->second.shown[at], "", Poster::Plain());
            slip.Key("pick:" + number, number + ". " + slate->second.shown[at], Poster::KeyInk(), Poster::PlacePaint());
        }

        slip.Key("page:1", Lang::Get("pane_back"), Poster::KeyInk(), Poster::HomePaint());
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

        if (id.rfind("who:", 0) == 0)
        {
            Casefile(pc, id.substr(4));
            return;
        }

        if (id.rfind("add:", 0) == 0)
        {
            const std::string target = id.substr(4);
            auto open = Store::bounties.find(target);
            if (open == Store::bounties.end() || open->second.pool <= 0 || Store::frozen)
            {
                Casefile(pc, target);
                return;
            }

            long long amount = 0;
            if (bits.size() < 3 || !Lineup::ReadStake(bits[2], amount) || amount <= 0)
            {
                AsaApi::GetApiUtils().SendServerMessage(pc, FColorList::Yellow, "{}",
                    Lang::Get("pane_file_add_ask").c_str());
                Casefile(pc, target);
                return;
            }

            Game::PlaceByText(pc, "eos:" + target, amount);
            if (!Choices(pc)) Casefile(pc, target);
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
        Poster::Mix();
        NordPanel::Forget();
    }
}
