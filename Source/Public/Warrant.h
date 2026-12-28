#pragma once

#include "BountyBoard.h"
#include "BoardPopups.h"
#include "Store.h"
#include "Quarry.h"
#include "Precinct.h"
#include "Lineup.h"
#include "Trail.h"
#include "Game.h"
#include "Docket.h"
#include "Marquee.h"
#include "Discord.h"
#include "Lang.h"

#include <string>
#include <vector>
#include <algorithm>

namespace BountyBoard::Warrant
{
    inline constexpr size_t replyRoom = 3400;

    inline constexpr const char* shapePlace  = "BountyBoard.Place <player|eos|id:n|#n> <points> [--house] [--from <eos>] [--by <who>] [--hours <n>] [--silent] [--stealth] [--force] [--ref <token>] [--json] [--reason <text>]";
    inline constexpr const char* shapeRemove = "BountyBoard.Remove <player|eos|id:n|#n> [--void] [--by <who>] [--json]";
    inline constexpr const char* shapeList   = "BountyBoard.List [rows] [--page <n>] [--json]";
    inline constexpr const char* shapeInfo   = "BountyBoard.Info <player|eos|id:n|#n> [--json]";
    inline constexpr const char* shapeLevel  = "BountyBoard.Level <player|eos|id:n|#n> [--json]";
    inline constexpr const char* shapeHold   = "BountyBoard.Hold <on|off|state> [--json]";
    inline constexpr const char* shapeTop    = "BountyBoard.Top [rows] [--json]";
    inline constexpr const char* shapePane   = "BountyBoard.Panel [player] [--json]";
    inline constexpr const char* shapeWhere  = "BountyBoard.Where <player|eos|id:n|#n> [--json]";

    struct Answer
    {
        bool ok = true;
        bool asJson = false;
        std::vector<std::string> lines;
        nlohmann::json body = nlohmann::json::object();

        void Say(const std::string& line) { lines.push_back(line); }

        std::string Flat() const
        {
            std::string out;
            for (const auto& one : lines) { if (!out.empty()) out += "\n"; out += one; }
            return out;
        }

        std::string Out() const
        {
            if (!asJson) return Flat();
            nlohmann::json wrap = body;
            wrap["ok"] = ok;
            wrap["say"] = Flat();
            return wrap.dump(-1, ' ', false, nlohmann::json::error_handler_t::replace);
        }
    };

    struct Order
    {
        std::vector<std::string> words;
        bool house = false;
        bool silent = false;
        bool stealth = false;
        bool force = false;
        bool json = false;
        bool wipe = false;
        long long hours = -1;
        long long page = 1;
        std::string from;
        std::string by;
        std::string ref;
        std::string reason;
        std::string badFlag;
    };

    inline bool Number(const std::string& text, long long& out)
    {
        try
        {
            size_t used = 0;
            const long long value = std::stoll(text, &used);
            if (used != text.size()) return false;
            out = value;
            return true;
        }
        catch (...) { return false; }
    }

    inline Order Read(const std::string& line)
    {
        Order o;
        const std::vector<std::string> raw = Game::Split(line);

        for (size_t at = 1; at < raw.size(); ++at)
        {
            const std::string& word = raw[at];
            if (word.size() < 3 || word[0] != '-' || word[1] != '-') { o.words.push_back(word); continue; }

            const std::string flag = Game::Lower(word.substr(2));

            if (flag == "house")   { o.house = true;   continue; }
            if (flag == "silent")  { o.silent = true;  continue; }
            if (flag == "stealth") { o.stealth = true; continue; }
            if (flag == "force")   { o.force = true;   continue; }
            if (flag == "json")    { o.json = true;    continue; }
            if (flag == "void")    { o.wipe = true;    continue; }

            if (flag == "reason")
            {
                std::string rest;
                for (size_t k = at + 1; k < raw.size(); ++k) { if (!rest.empty()) rest += " "; rest += raw[k]; }
                o.reason = rest;
                break;
            }

            if (at + 1 >= raw.size()) { o.badFlag = word; break; }
            const std::string value = raw[++at];

            if (flag == "from")  { o.from = value; continue; }
            if (flag == "by")    { o.by = value; continue; }
            if (flag == "ref")   { o.ref = value; continue; }
            if (flag == "hours") { if (!Number(value, o.hours) || o.hours < 0) { o.badFlag = word; } continue; }
            if (flag == "page")  { if (!Number(value, o.page) || o.page < 1) { o.badFlag = word; } continue; }

            o.badFlag = word;
            break;
        }

        return o;
    }

    struct Mark
    {
        std::string eos;
        std::string name;
        AShooterPlayerController* pc = nullptr;
        bool found = false;
        bool crowded = false;
        bool guess = false;
        std::vector<std::string> others;
    };

    inline Mark Find(const std::string& token)
    {
        Mark m;
        if (token.empty()) return m;

        const Lineup::Callout out = Lineup::Search(nullptr, token);

        m.crowded = out.crowded;
        m.guess = out.guessed;

        if (out.solved)
        {
            m.eos = out.pick.eos;
            m.name = out.pick.Label();
            if (m.name == m.eos) m.name = Quarry::NameFor(m.eos);
            m.pc = out.pick.pc;
            m.found = !m.eos.empty();
        }

        for (const Lineup::Face& one : out.board)
            if (one.eos != m.eos) m.others.push_back(one.Label());

        return m;
    }

    inline void ListThem(Answer& a, const std::vector<std::string>& names)
    {
        int at = 1;
        nlohmann::json choices = nlohmann::json::array();
        for (const std::string& one : names)
        {
            a.Say(Lang::Get("adm_many_row", at, one.c_str()));
            choices.push_back(one);
            ++at;
        }
        a.body["choices"] = choices;
    }

    inline void NoMatch(Answer& a, const Mark& mark, const std::string& token)
    {
        if (mark.crowded)
        {
            a.Say(Lang::Get("adm_many", token.c_str()));
            ListThem(a, mark.others);
            a.Say(Lang::Get("adm_many_pick"));
            return;
        }

        a.Say(Lang::Get("adm_no_target", token.c_str()));
        if (mark.others.empty()) return;

        a.Say(Lang::Get("find_close"));
        ListThem(a, mark.others);
    }

    inline void Caveat(Answer& a, const Mark& mark, const std::string& token)
    {
        if (mark.guess)
            a.Say(Lang::Get("adm_read_as", token.c_str(), mark.name.c_str()));

        if (!mark.others.empty())
            a.Say(Lang::Get("adm_also_saw", mark.others.front().c_str()));
    }

    inline std::string Whose(const Order& o, const std::string& source)
    {
        if (!o.by.empty()) return o.by + " through " + source;
        return source;
    }

    inline void Keep(const Order& o, const Answer& a)
    {
        if (o.ref.empty()) return;
        Store::Receipt& slip = Store::receipts[o.ref];
        slip.at = Store::Now();
        slip.answer = a.Out();
        Store::TrimReceipts();
        Store::MarkDirty();
    }

    inline Answer Issue(const std::string& line, const std::string& source)
    {
        const Order o = Read(line);
        Answer a; a.asJson = o.json;

        if (!o.badFlag.empty())
        { a.ok = false; a.Say(Lang::Get("adm_bad_flag", o.badFlag.c_str())); a.Say(Lang::Get("adm_usage", shapePlace)); return a; }

        if (o.words.size() < 2)
        { a.ok = false; a.Say(Lang::Get("adm_usage", shapePlace)); return a; }

        if (o.house && !o.from.empty())
        { a.ok = false; a.Say(Lang::Get("adm_two_wallets")); return a; }

        if (!o.ref.empty())
        {
            auto old = Store::receipts.find(o.ref);
            if (old != Store::receipts.end())
            {
                a.Say(Lang::Get("adm_replay", o.ref.c_str()));
                if (!o.json) { a.Say(old->second.answer); return a; }
                a.body["replayed"] = true;
                a.body["first_answer"] = old->second.answer;
                return a;
            }
        }

        long long points = 0;
        if (!Number(o.words.back(), points) || points <= 0)
        { a.ok = false; a.Say(Lang::Get("adm_bad_points")); a.Say(Lang::Get("adm_usage", shapePlace)); return a; }

        std::string token;
        for (size_t i = 0; i + 1 < o.words.size(); ++i) { if (!token.empty()) token += " "; token += o.words[i]; }

        if (Store::frozen && !o.force)
        { a.ok = false; a.Say(Lang::Get("adm_on_hold")); return a; }

        const Mark mark = Find(token);
        if (!mark.found || mark.eos.empty())
        { a.ok = false; NoMatch(a, mark, token); return a; }

        Caveat(a, mark, token);

        if (!o.force)
        {
            const long long floorPoints = get<int>("Bounty", "MinBounty", 100);
            const long long ceilPoints = get<int>("Bounty", "MaxBounty", 100000);
            if (points < floorPoints) { a.ok = false; a.Say(Lang::Get("min_bounty", floorPoints)); return a; }
            if (points > ceilPoints) { a.ok = false; a.Say(Lang::Get("max_bounty", ceilPoints)); return a; }
        }

        const int targetLevel = Quarry::LevelFor(mark.eos, mark.pc);
        if (mark.pc) Quarry::Remember(mark.eos, mark.name, targetLevel);

        if (!o.force)
        {
            const int fromLevel = o.from.empty() ? 0 : Quarry::Recall(o.from);
            const Quarry::Verdict call = Quarry::MayBeHunted(targetLevel, fromLevel);
            if (!call.open)
            {
                a.ok = false;
                a.Say(call.say);
                a.Say(Lang::Get("adm_force_hint"));
                a.body["blocked_by"] = call.tag;
                return a;
            }
        }

        const bool houseMoney = o.from.empty();
        if (houseMoney && !get<bool>("Bounty", "AllowHouseBounties", true))
        { a.ok = false; a.Say(Lang::Get("adm_house_off")); return a; }

        if (!houseMoney)
        {
            if (Economy::Balance(o.from) < points)
            { a.ok = false; a.Say(Lang::Get("adm_from_broke", o.from.c_str(), points)); return a; }
            if (!Economy::Charge(o.from, points))
            { a.ok = false; a.Say(Lang::Get("adm_from_refused", o.from.c_str())); return a; }
        }

        Store::Bounty& b = Store::bounties[mark.eos];
        if (b.createdAt == 0) b.createdAt = Store::Now();
        if (!mark.name.empty()) b.targetName = mark.name;
        b.pool += points;
        if (houseMoney) b.housePool += points;
        else b.placers[o.from] += points;
        if (!o.reason.empty()) b.reason = o.reason;
        b.orderedBy = Whose(o, source);
        if (o.hours > 0) b.expiresAt = Store::Now() + o.hours * 3600;
        Store::MarkDirty();

        const std::string shownName = b.targetName.empty() ? std::string("that player") : b.targetName;

        try
        {
            auto& u = AsaApi::GetApiUtils();

            if (!o.silent && get<bool>("Bounty", "AnnounceToAll", true))
                u.SendServerMessageToAll(FColorList::Gold, "{}",
                    Lang::Get("adm_broadcast", shownName.c_str(), b.pool).c_str());

            if (mark.pc && !o.stealth && get<bool>("Bounty", "NotifyTarget", true))
                u.SendServerMessage(mark.pc, FColorList::Red, "{}", Lang::Get("target_warned", b.pool).c_str());
        }
        catch (...) {}

        Notify::Card card;
        card.unix = Store::Now();
        card.title = houseMoney ? "Server bounty issued" : "Bounty issued by staff";
        card.topic = "Placed";
        card.color = 0xd4a017;
        card.pingHere = b.pool >= get<int>("Bounty", "PingPoolAtOrAbove", 100000);
        card.description = "There is now a price on " + Notify::who(shownName, mark.eos) + ".";
        card.fields = {
            { "Added", std::to_string(points) },
            { "Total pot", std::to_string(b.pool) },
            { "Paid by", houseMoney ? std::string("the server") : Notify::who(Quarry::NameFor(o.from), o.from) },
            { "Ordered by", b.orderedBy }
        };
        if (!b.reason.empty()) card.fields.push_back({ "Reason", b.reason, false });
        if (targetLevel > 0) card.fields.push_back({ "Their level", std::to_string(targetLevel) });
        Notify::note(card);

        a.Say(Lang::Get("adm_placed", points, shownName.c_str(), b.pool));
        if (houseMoney) a.Say(Lang::Get("adm_placed_house"));
        a.body["eos"] = mark.eos;
        a.body["name"] = shownName;
        a.body["added"] = points;
        a.body["pool"] = b.pool;
        a.body["house_pool"] = b.housePool;
        a.body["level"] = targetLevel;
        a.body["online"] = mark.pc != nullptr;
        a.body["expires_at"] = b.expiresAt;

        if (isDebug)
            Log::GetLog()->info("{} put {} points on {} through the admin path.", b.orderedBy, points, mark.eos);

        Keep(o, a);
        return a;
    }

    inline Answer Revoke(const std::string& line, const std::string& source)
    {
        const Order o = Read(line);
        Answer a; a.asJson = o.json;

        if (!o.badFlag.empty())
        { a.ok = false; a.Say(Lang::Get("adm_bad_flag", o.badFlag.c_str())); a.Say(Lang::Get("adm_usage", shapeRemove)); return a; }

        if (o.words.empty())
        { a.ok = false; a.Say(Lang::Get("adm_usage", shapeRemove)); return a; }

        std::string token;
        for (const auto& w : o.words) { if (!token.empty()) token += " "; token += w; }

        const Mark mark = Find(token);
        if (!mark.found || mark.eos.empty())
        { a.ok = false; NoMatch(a, mark, token); return a; }

        auto it = Store::bounties.find(mark.eos);
        if (it == Store::bounties.end())
        { a.ok = false; a.Say(Lang::Get("adm_no_bounty", token.c_str())); return a; }

        Caveat(a, mark, token);

        const std::string shownName = it->second.targetName.empty() ? std::string("that player") : it->second.targetName;
        const long long pool = it->second.pool;
        const long long house = it->second.housePool;

        long long handedBack = 0;
        if (o.wipe)
        {
            Store::bounties.erase(it);
            Store::MarkDirty();
        }
        else
        {
            handedBack = Game::RefundAndClose(mark.eos);
            if (handedBack < 0) handedBack = 0;
        }

        Notify::Card card;
        card.unix = Store::Now();
        card.title = "Bounty called off";
        card.topic = "CalledOff";
        card.color = 0x93a9b4;
        card.description = "Staff pulled the bounty on " + Notify::who(shownName, mark.eos) + ".";
        card.fields = {
            { "Pot", std::to_string(pool) },
            { o.wipe ? "Given back" : "Sent back to placers", std::to_string(handedBack) },
            { "Called off by", Whose(o, source) }
        };
        if (house > 0) card.fields.push_back({ "Server money dropped", std::to_string(house) });
        Notify::note(card);

        a.Say(o.wipe
            ? Lang::Get("adm_removed_void", shownName.c_str(), pool)
            : Lang::Get("adm_removed", shownName.c_str(), handedBack));
        a.body["eos"] = mark.eos;
        a.body["name"] = shownName;
        a.body["pool"] = pool;
        a.body["refunded"] = handedBack;
        return a;
    }

    inline std::vector<std::pair<std::string, const Store::Bounty*>> Sorted()
    {
        std::vector<std::pair<std::string, const Store::Bounty*>> rows;
        for (auto& [eos, b] : Store::bounties) if (b.pool > 0) rows.push_back({ eos, &b });
        std::sort(rows.begin(), rows.end(),
            [](const auto& l, const auto& r) { return l.second->pool > r.second->pool; });
        return rows;
    }

    inline Answer Sheet(const std::string& line)
    {
        const Order o = Read(line);
        Answer a; a.asJson = o.json;

        if (!o.badFlag.empty())
        { a.ok = false; a.Say(Lang::Get("adm_bad_flag", o.badFlag.c_str())); a.Say(Lang::Get("adm_usage", shapeList)); return a; }

        long long perPage = get<int>("Bounty", "ListCount", 10);
        if (!o.words.empty()) Number(o.words[0], perPage);
        if (perPage < 1) perPage = 1;
        if (perPage > 100) perPage = 100;

        const auto rows = Sorted();
        if (rows.empty()) { a.Say(Lang::Get("adm_board_empty")); a.body["open"] = 0; return a; }

        const long long total = static_cast<long long>(rows.size());
        const long long pages = (total + perPage - 1) / perPage;
        const long long page = o.page > pages ? pages : o.page;
        const size_t first = static_cast<size_t>((page - 1) * perPage);

        a.Say(Lang::Get("adm_list_head", total, page, pages));

        nlohmann::json list = nlohmann::json::array();
        size_t shown = 0;
        size_t used = 0;
        bool cut = false;

        for (size_t i = first; i < rows.size() && shown < static_cast<size_t>(perPage); ++i)
        {
            const auto& [eos, b] = rows[i];
            const std::string name = b->targetName.empty() ? std::string("Unknown") : b->targetName;
            const int level = Quarry::Recall(eos);

            const std::string row = b->housePool > 0
                ? Lang::Get("adm_list_row_house",
                    static_cast<long long>(i + 1), name.c_str(), eos.c_str(), b->pool, level)
                : Lang::Get("adm_list_row",
                    static_cast<long long>(i + 1), name.c_str(), eos.c_str(), b->pool, level,
                    static_cast<int>(b->placers.size()));

            used += row.size() + 1;
            if (used > replyRoom) { cut = true; break; }

            a.Say(row);
            list.push_back({
                {"rank", i + 1}, {"eos", eos}, {"name", name}, {"pool", b->pool},
                {"house_pool", b->housePool}, {"level", level},
                {"funders", b->placers.size()}, {"expires_at", b->expiresAt}
            });
            shown++;
        }

        if (cut || first + shown < rows.size())
            a.Say(Lang::Get("adm_list_more", total - static_cast<long long>(first + shown), page + 1));

        a.body["open"] = total;
        a.body["page"] = page;
        a.body["pages"] = pages;
        a.body["bounties"] = list;
        a.body["on_hold"] = Store::frozen;
        a.body["server"] = Precinct::myName;

        if (Precinct::shareOn)
        {
            nlohmann::json elsewhere = nlohmann::json::array();
            for (const auto& wide : Precinct::Everything())
            {
                if (wide.here) continue;
                elsewhere.push_back({
                    { "server", wide.server }, { "eos", wide.row.eos }, { "name", wide.row.name },
                    { "pool", wide.row.pool }, { "house_pool", wide.row.housePool }, { "level", wide.row.level }
                });
            }
            a.body["cluster"] = elsewhere;
            a.body["maps_up"] = Precinct::MapsUp();
            if (!elsewhere.empty())
                a.Say(Lang::Get("adm_list_far", static_cast<long long>(elsewhere.size()), Precinct::MapsUp() - 1));
        }

        return a;
    }

    inline Answer Dossier(const std::string& line)
    {
        const Order o = Read(line);
        Answer a; a.asJson = o.json;

        if (!o.badFlag.empty())
        { a.ok = false; a.Say(Lang::Get("adm_bad_flag", o.badFlag.c_str())); a.Say(Lang::Get("adm_usage", shapeInfo)); return a; }

        if (o.words.empty())
        { a.ok = false; a.Say(Lang::Get("adm_usage", shapeInfo)); return a; }

        std::string token;
        for (const auto& w : o.words) { if (!token.empty()) token += " "; token += w; }

        const Mark mark = Find(token);
        if (!mark.found)
        { a.ok = false; NoMatch(a, mark, token); return a; }

        const int level = Quarry::LevelFor(mark.eos, mark.pc);
        const Quarry::Verdict call = Quarry::StillHuntable(level);
        const std::string shownName = mark.name.empty() ? std::string("that player") : mark.name;

        Caveat(a, mark, token);
        a.Say(Lang::Get("adm_info_head", shownName.c_str(), mark.eos.c_str()));
        a.Say(level > 0 ? Lang::Get("adm_info_level", level) : Lang::Get("adm_info_level_unknown"));
        a.Say(call.open ? Lang::Get("adm_info_open") : Lang::Get("adm_info_shut", call.say.c_str()));

        a.body["eos"] = mark.eos;
        a.body["name"] = shownName;
        a.body["level"] = level;
        a.body["online"] = mark.pc != nullptr;
        a.body["huntable"] = call.open;
        if (!call.open) a.body["blocked_by"] = call.tag;

        auto it = Store::bounties.find(mark.eos);
        if (it == Store::bounties.end() || it->second.pool <= 0)
        {
            a.Say(Lang::Get("adm_info_none", shownName.c_str()));
            a.body["pool"] = 0;
            return a;
        }

        const Store::Bounty& b = it->second;
        const long long ageHours = b.createdAt > 0 ? (Store::Now() - b.createdAt) / 3600 : 0;

        a.Say(Lang::Get("adm_info_pot", b.pool, static_cast<int>(b.placers.size()), b.housePool));
        a.Say(Lang::Get("adm_info_age", ageHours));
        a.Say(b.expiresAt > 0
            ? Lang::Get("adm_info_ends", (b.expiresAt - Store::Now()) / 3600)
            : Lang::Get("adm_info_never"));
        if (!b.reason.empty()) a.Say(Lang::Get("adm_info_why", b.reason.c_str()));
        if (!b.orderedBy.empty()) a.Say(Lang::Get("adm_info_who", b.orderedBy.c_str()));

        nlohmann::json funders = nlohmann::json::object();
        for (auto& [eos, amount] : b.placers) funders[eos] = amount;

        a.body["pool"] = b.pool;
        a.body["house_pool"] = b.housePool;
        a.body["created_at"] = b.createdAt;
        a.body["expires_at"] = b.expiresAt;
        a.body["reason"] = b.reason;
        a.body["ordered_by"] = b.orderedBy;
        a.body["funders"] = funders;
        return a;
    }

    inline Answer Standing(const std::string& line)
    {
        const Order o = Read(line);
        Answer a; a.asJson = o.json;

        if (o.words.empty())
        { a.ok = false; a.Say(Lang::Get("adm_usage", shapeLevel)); return a; }

        std::string token;
        for (const auto& w : o.words) { if (!token.empty()) token += " "; token += w; }

        const Mark mark = Find(token);
        if (!mark.found)
        { a.ok = false; NoMatch(a, mark, token); return a; }

        const int level = Quarry::LevelFor(mark.eos, mark.pc);
        const Quarry::Verdict call = Quarry::StillHuntable(level);
        const std::string shownName = mark.name.empty() ? std::string("that player") : mark.name;

        Caveat(a, mark, token);
        a.Say(level > 0
            ? Lang::Get("adm_level_line", shownName.c_str(), level, mark.pc ? Lang::Get("adm_level_online") : Lang::Get("adm_level_offline"))
            : Lang::Get("adm_level_blank", shownName.c_str()));
        a.Say(call.open ? Lang::Get("adm_info_open") : Lang::Get("adm_info_shut", call.say.c_str()));

        a.body["eos"] = mark.eos;
        a.body["name"] = shownName;
        a.body["level"] = level;
        a.body["online"] = mark.pc != nullptr;
        a.body["huntable"] = call.open;
        if (!call.open) a.body["blocked_by"] = call.tag;
        return a;
    }

    inline Answer Hold(const std::string& line, const std::string& source)
    {
        const Order o = Read(line);
        Answer a; a.asJson = o.json;

        const std::string wanted = o.words.empty() ? std::string("state") : Game::Lower(o.words[0]);

        if (wanted == "on" || wanted == "off")
        {
            const bool wantHold = wanted == "on";
            if (Store::frozen != wantHold)
            {
                Store::frozen = wantHold;
                Store::MarkDirty();

                Notify::Card card;
                card.unix = Store::Now();
                card.title = wantHold ? "The board is on hold" : "The board is open again";
                card.topic = "Hold";
                card.color = wantHold ? 0x93a9b4 : 0x2cd07f;
                card.description = wantHold
                    ? "No new bounties and no payouts until staff let it run again."
                    : "Bounties can be placed and paid again.";
                card.fields = { { "Set by", Whose(o, source) } };
                Notify::note(card);
            }
            a.Say(wantHold ? Lang::Get("adm_hold_on") : Lang::Get("adm_hold_off"));
        }
        else if (wanted == "state")
        {
            a.Say(Store::frozen ? Lang::Get("adm_hold_is_on") : Lang::Get("adm_hold_is_off"));
        }
        else
        {
            a.ok = false;
            a.Say(Lang::Get("adm_usage", shapeHold));
        }

        a.body["on_hold"] = Store::frozen;
        return a;
    }

    inline Answer Hunters(const std::string& line)
    {
        const Order o = Read(line);
        Answer a; a.asJson = o.json;

        if (!o.badFlag.empty())
        { a.ok = false; a.Say(Lang::Get("adm_bad_flag", o.badFlag.c_str())); a.Say(Lang::Get("adm_usage", shapeTop)); return a; }

        long long rows = get<int>("Bounty", "ListCount", 10);
        if (!o.words.empty()) Number(o.words[0], rows);
        if (rows < 1) rows = 1;
        if (rows > 100) rows = 100;

        std::vector<std::pair<std::string, const Store::Hunter*>> best;
        for (auto& [eos, h] : Store::hunters) if (h.collected > 0) best.push_back({ eos, &h });
        std::sort(best.begin(), best.end(),
            [](const auto& l, const auto& r) { return l.second->collected > r.second->collected; });

        if (best.empty()) { a.Say(Lang::Get("hunters_empty")); a.body["hunters"] = nlohmann::json::array(); return a; }

        a.Say(Lang::Get("hunters_header"));
        nlohmann::json list = nlohmann::json::array();
        size_t used = 0;

        for (size_t i = 0; i < best.size() && i < static_cast<size_t>(rows); ++i)
        {
            const auto& [eos, h] = best[i];
            const std::string name = h->name.empty() ? std::string("Unknown") : h->name;
            const std::string row = Lang::Get("hunters_row", static_cast<long long>(i + 1), name.c_str(), h->collected, h->claims);

            used += row.size() + 1;
            if (used > replyRoom) { a.Say(Lang::Get("adm_cut_short")); break; }

            a.Say(row);
            list.push_back({ {"rank", i + 1}, {"eos", eos}, {"name", name},
                {"collected", h->collected}, {"claims", h->claims} });
        }

        a.body["hunters"] = list;
        return a;
    }

    inline Answer Dump(const std::string&, const std::string&)
    {
        Answer a; a.asJson = true;

        nlohmann::json list = nlohmann::json::array();
        for (const auto& [eos, b] : Sorted())
        {
            nlohmann::json funders = nlohmann::json::object();
            for (auto& [who, amount] : b->placers) funders[who] = amount;

            list.push_back({
                {"eos", eos},
                {"name", b->targetName},
                {"pool", b->pool},
                {"house_pool", b->housePool},
                {"level", Quarry::Recall(eos)},
                {"created_at", b->createdAt},
                {"expires_at", b->expiresAt},
                {"reason", b->reason},
                {"ordered_by", b->orderedBy},
                {"funders", funders}
            });
        }

        a.body["bounties"] = list;
        a.body["open"] = list.size();
        a.body["on_hold"] = Store::frozen;
        a.body["version"] = PLUGIN_VERSION;
        a.body["map"] = BoardMapWord();
        a.body["min_target_level"] = get<int>("Levels", "MinTargetLevel", 0);
        a.body["max_target_level"] = get<int>("Levels", "MaxTargetLevel", 0);
        a.body["arkshop"] = PointsDesk::linked;
        a.body["shop"] = PointsDesk::tillName;
        a.body["permissions"] = PermissionsBridge::linked;
        a.Say(Lang::Get("adm_export_note", static_cast<long long>(list.size())));

        const std::string sized = a.Out();
        if (sized.size() > replyRoom)
        {
            Answer trimmed; trimmed.asJson = true;
            trimmed.ok = false;
            trimmed.body["open"] = list.size();
            trimmed.body["too_big"] = true;
            trimmed.Say(Lang::Get("adm_export_big", static_cast<long long>(list.size())));
            return trimmed;
        }

        return a;
    }

    inline Answer Shout(const std::string& line, const std::string&)
    {
        const Order o = Read(line);
        Answer a; a.asJson = o.json;

        bool went = false;
        try { went = Game::AnnounceMostWanted(true); } catch (...) {}

        a.ok = went;
        a.Say(went ? Lang::Get("adm_wanted_sent") : Lang::Get("adm_board_empty"));
        a.body["called_out"] = went;
        return a;
    }

    inline Answer Neighbours(const std::string& line, const std::string&)
    {
        const Order o = Read(line);
        Answer a; a.asJson = o.json;

        a.Say(Lang::Get("cl_me", Precinct::myName.c_str(), Precinct::myId.c_str(), Precinct::myMap.c_str()));
        a.Say(Precinct::shareOn
            ? Lang::Get("cl_share_on", Precinct::shareDir.string().c_str())
            : Lang::Get("cl_share_off"));
        a.Say(Precinct::amSpeaker ? Lang::Get("cl_speaker_me") : Lang::Get("cl_speaker_not"));

        nlohmann::json mates = nlohmann::json::array();
        if (Precinct::peers.empty())
        {
            a.Say(Lang::Get("cl_alone"));
        }
        else
        {
            a.Say(Lang::Get("cl_peers_head", static_cast<long long>(Precinct::peers.size())));
            const long long now = Store::Now();
            for (const Precinct::Peer& p : Precinct::peers)
            {
                long long pot = 0;
                for (const Precinct::Row& r : p.rows) pot += r.pool;

                a.Say(Lang::Get("cl_peer_row", p.name.c_str(), p.id.c_str(),
                    static_cast<int>(p.rows.size()), pot, p.online, now - p.at));

                mates.push_back({
                    { "id", p.id }, { "name", p.name }, { "map", p.map },
                    { "seen_ago", now - p.at }, { "online", p.online },
                    { "bounties", p.rows.size() }, { "pool", pot }
                });
            }
        }

        a.body["me"] = { { "id", Precinct::myId }, { "name", Precinct::myName }, { "map", Precinct::myMap } };
        a.body["shared_folder"] = Precinct::shareOn ? Precinct::shareDir.string() : std::string("");
        a.body["speaker"] = Precinct::amSpeaker;
        a.body["maps_up"] = Precinct::MapsUp();
        a.body["peers"] = mates;
        return a;
    }

    inline Answer Pane(const std::string& line, const std::string&)
    {
        const Order o = Read(line);
        Answer a; a.asJson = o.json;

        const bool wantOn = get<bool>("Panel", "Enabled", true);
        const bool open = Docket::Live();

        a.Say(wantOn ? Lang::Get("pan_on") : Lang::Get("pan_off"));
        a.Say(Docket::wireOn ? Lang::Get("pan_wire_on") : Lang::Get("pan_wire_off"));

        if (open)
            a.Say(Lang::Get("pan_mod_yes", Docket::modEra));
        else if (Docket::modEra > 0)
            a.Say(Lang::Get("pan_mod_old", Docket::modEra, Docket::paneEra));
        else
            a.Say(Lang::Get("pan_mod_no"));

        a.body["enabled"] = wantOn;
        a.body["listening"] = Docket::wireOn;
        a.body["mod_found"] = open;
        a.body["mod_version"] = Docket::modEra;
        a.body["wants_version"] = Docket::paneEra;
        a.body["ping_command"] = Docket::wirePing;
        a.body["panel_command"] = Docket::wirePanel;

        std::string token;
        for (const auto& w : o.words) { if (!token.empty()) token += " "; token += w; }

        if (!token.empty())
        {
            const Mark mark = Find(token);
            if (!mark.found) { a.ok = false; NoMatch(a, mark, token); return a; }

            if (mark.pc == nullptr)
            { a.ok = false; a.Say(Lang::Get("pan_need_online", mark.name.c_str())); return a; }

            const bool wearing = Docket::Badge(mark.pc) != nullptr;
            a.Say(wearing
                ? Lang::Get("pan_badge_yes", mark.name.c_str())
                : Lang::Get("pan_badge_no", mark.name.c_str()));
            a.body["target"] = mark.name;
            a.body["target_eos"] = mark.eos;
            a.body["target_has_buff"] = wearing;

            const std::vector<Docket::Worn> worn = Docket::Wearing(mark.pc);
            nlohmann::json buffs = nlohmann::json::array();

            if (worn.empty())
            {
                a.Say(Lang::Get("pan_worn_none", mark.name.c_str()));
            }
            else
            {
                a.Say(Lang::Get("pan_worn_head", mark.name.c_str()));
                int at = 1;
                for (const Docket::Worn& row : worn)
                {
                    if (at <= 15)
                        a.Say(Lang::Get("pan_worn_row", at,
                            (row.tag.empty() || row.tag == "None" ? Lang::Get("pan_worn_untagged") : row.tag).c_str(),
                            row.from.c_str()));
                    buffs.push_back({ { "tag", row.tag }, { "from", row.from } });
                    ++at;
                }
            }

            a.body["buffs"] = buffs;

            if (!wearing)
            {
                a.Say(Lang::Get("pan_tag_hint", Docket::BadgeTag().c_str()));
                a.Say(Lang::Get("pan_path_hint", Docket::MastPath().c_str()));
            }

            const bool canSend = Docket::Ready(mark.pc);
            a.body["can_send"] = canSend;
            a.body["no_version"] = Docket::blind;

            if (wearing && !canSend)
                a.Say(Lang::Get("pan_no_era", Docket::paneEra));

            if (canSend && Docket::blind)
                a.Say(Lang::Get("pan_blind", Docket::paneEra));

            if (canSend)
            {
                const bool went = Docket::Pong(mark.pc);
                a.Say(went
                    ? Lang::Get("pan_sent", mark.name.c_str())
                    : Lang::Get("pan_not_sent", mark.name.c_str()));
                a.ok = went;
                a.body["sent"] = went;
            }
            else
            {
                a.body["sent"] = false;
            }

            return a;
        }

        int wearing = 0;
        int total = 0;
        nlohmann::json crowd = nlohmann::json::array();

        for (const Lineup::Face& one : Lineup::Roster())
        {
            if (!one.online || one.pc == nullptr) continue;

            const bool has = Docket::Badge(one.pc) != nullptr;
            total++;
            if (has) wearing++;

            crowd.push_back({ { "name", one.Label() }, { "eos", one.eos }, { "has_buff", has } });
            if (total <= 10)
                a.Say(has
                    ? Lang::Get("pan_row_yes", one.Label().c_str())
                    : Lang::Get("pan_row_no", one.Label().c_str()));
        }

        a.Say(Lang::Get("pan_carry", wearing, total));
        a.Say(Lang::Get("pan_help"));
        a.body["players"] = crowd;
        a.body["wearing"] = wearing;
        a.body["online"] = total;
        return a;
    }

    inline Answer Repaint(const std::string& line, const std::string&)
    {
        const Order o = Read(line);
        Answer a; a.asJson = o.json;

        const bool went = Marquee::Refresh(true);
        a.ok = went;
        a.Say(went ? Lang::Get("cl_board_sent") : Lang::Get("cl_board_off"));
        a.body["sent"] = went;
        return a;
    }

    inline Answer Sighted(const std::string& line)
    {
        const Order o = Read(line);
        Answer a; a.asJson = o.json;

        if (!o.badFlag.empty())
        { a.ok = false; a.Say(Lang::Get("adm_bad_flag", o.badFlag.c_str())); a.Say(Lang::Get("adm_usage", shapeWhere)); return a; }

        if (o.words.empty())
        { a.ok = false; a.Say(Lang::Get("adm_usage", shapeWhere)); return a; }

        std::string token;
        for (const auto& w : o.words) { if (!token.empty()) token += " "; token += w; }

        const Mark mark = Find(token);
        if (!mark.found)
        { a.ok = false; NoMatch(a, mark, token); return a; }

        const std::string shownName = mark.name.empty() ? std::string("that player") : mark.name;
        const Trail::Sighting spot = Trail::Find(mark.eos);

        Caveat(a, mark, token);

        a.body["eos"] = mark.eos;
        a.body["name"] = shownName;
        a.body["tracking"] = Trail::On();

        if (!Trail::On())
        {
            a.Say(Lang::Get("adm_where_off"));
            return a;
        }

        if (!spot.known)
        {
            a.Say(Lang::Get("adm_where_lost", shownName.c_str()));
            a.body["found"] = false;
            return a;
        }

        a.body["found"] = true;
        a.body["server"] = spot.server;
        a.body["online"] = spot.online;
        a.body["here"] = spot.here;
        a.body["seen_at"] = spot.at;
        a.body["stale"] = spot.cold;

        if (spot.online)
            a.Say(Lang::Get("adm_where_live", shownName.c_str(), spot.server.c_str()));
        else
            a.Say(Lang::Get("adm_where_last", shownName.c_str(), spot.server.c_str(),
                Lineup::Ago(Store::Now() - spot.at).c_str()));

        if (spot.cold) a.Say(Lang::Get("adm_where_stale", Trail::ColdHours()));

        auto open = Store::bounties.find(mark.eos);
        if (open != Store::bounties.end() && open->second.pool > 0)
            a.body["pool"] = open->second.pool;

        return a;
    }

    using Job = Answer (*)(const std::string&, const std::string&);

    inline Answer JobWhere(const std::string& line, const std::string&)    { return Sighted(line); }
    inline Answer JobSheet(const std::string& line, const std::string&)    { return Sheet(line); }
    inline Answer JobDossier(const std::string& line, const std::string&)  { return Dossier(line); }
    inline Answer JobStanding(const std::string& line, const std::string&) { return Standing(line); }
    inline Answer JobHunters(const std::string& line, const std::string&)  { return Hunters(line); }
}
