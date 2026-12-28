#pragma once

#include "BountyBoard.h"
#include "Store.h"
#include "Lineup.h"
#include "Trail.h"
#include "Quarry.h"
#include "Bridges.h"
#include "Discord.h"
#include "Lang.h"

#include <string>
#include <vector>
#include <unordered_map>
#include <algorithm>
#include <cctype>
#include <cmath>

namespace BountyBoard::Economy
{
    inline long long Balance(const std::string& eos)
    {
        if (PointsDesk::linked) return PointsDesk::GetPoints(FString::FromStringUTF8(eos));
        auto it = Store::internalBalance.find(eos);
        return it == Store::internalBalance.end() ? 0 : it->second;
    }
    inline bool Charge(const std::string& eos, long long amount)
    {
        if (amount <= 0) return true;
        if (PointsDesk::linked) return PointsDesk::SpendPoints(static_cast<int>(amount), FString::FromStringUTF8(eos));
        auto& bal = Store::internalBalance[eos];
        if (bal < amount) return false;
        bal -= amount; Store::MarkDirty(); return true;
    }
    inline void Credit(const std::string& eos, long long amount)
    {
        if (amount <= 0) return;
        if (PointsDesk::linked)
            PointsDesk::AddPoints(static_cast<int>(amount > 2000000000LL ? 2000000000LL : amount), FString::FromStringUTF8(eos));
        else
            Store::internalBalance[eos] += amount;
        Store::MarkDirty();
    }
}

namespace BountyBoard::Game
{
    inline std::string Lower(std::string s)
    {
        for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return s;
    }

    inline std::vector<std::string> Split(const std::string& line)
    {
        std::vector<std::string> out;
        std::string cur;
        for (char c : line)
        {
            if (c == ' ' || c == '\t') { if (!cur.empty()) { out.push_back(cur); cur.clear(); } }
            else cur += c;
        }
        if (!cur.empty()) out.push_back(cur);
        return out;
    }

    inline std::string EosOf(AShooterPlayerController* pc)
    {
        return pc ? AsaApi::GetApiUtils().GetEOSIDFromController(pc).ToStringUTF8() : std::string("");
    }
    inline std::string NameOf(AShooterPlayerController* pc)
    {
        if (!pc) return std::string("Unknown");

        const std::string survivor = Lineup::SurvivorNameOf(pc);
        if (!survivor.empty()) return survivor;

        const std::string account = Lineup::AccountNameOf(pc);
        return account.empty() ? std::string("Unknown") : account;
    }

    inline AShooterPlayerController* AsPlayer(AController* c)
    {
        if (!c) return nullptr;
        try
        {
            auto& list = AsaApi::GetApiUtils().GetWorld()->PlayerControllerListField();
            for (TWeakObjectPtr<APlayerController> w : list)
                if (w.Get() == c) return static_cast<AShooterPlayerController*>(c);
        }
        catch (...) {}
        return nullptr;
    }

    inline AShooterPlayerController* OnlineByEos(const std::string& eos)
    {
        if (eos.empty()) return nullptr;
        try
        {
            auto& list = AsaApi::GetApiUtils().GetWorld()->PlayerControllerListField();
            for (TWeakObjectPtr<APlayerController> w : list)
            {
                auto* pc = static_cast<AShooterPlayerController*>(w.Get());
                if (!pc) continue;
                if (AsaApi::GetApiUtils().GetEOSIDFromController(pc).ToStringUTF8() == eos) return pc;
            }
        }
        catch (...) {}
        return nullptr;
    }

    inline long long RefundAndClose(const std::string& targetEOS)
    {
        auto it = Store::bounties.find(targetEOS);
        if (it == Store::bounties.end()) return -1;

        long long backToPlayers = 0;
        for (auto& [placerEOS, amount] : it->second.placers)
        {
            Economy::Credit(placerEOS, amount);
            backToPlayers += amount;
        }

        Store::bounties.erase(it);
        Store::MarkDirty();

        if (isDebug)
            Log::GetLog()->info("I closed the bounty on {} and handed {} points back.", targetEOS, backToPlayers);

        return backToPlayers;
    }

    inline std::string RowNote(const Lineup::Face& face)
    {
        if (face.online) return Lang::Get("note_online");
        if (face.lastSeen > 0) return Lang::Get("note_seen", Lineup::Ago(Store::Now() - face.lastSeen));
        return Lang::Get("note_never");
    }

    inline void ShowChoices(AShooterPlayerController* pc, const std::vector<Lineup::Face>& board)
    {
        if (!pc) return;
        auto& u = AsaApi::GetApiUtils();

        int at = 1;
        for (const Lineup::Face& face : board)
        {
            const std::string note = RowNote(face);
            const bool bothNames = !face.survivor.empty() && !face.account.empty()
                && Shorthand::Plain(face.survivor) != Shorthand::Plain(face.account);

            if (bothNames)
                u.SendServerMessage(pc, FColorList::White, "{}",
                    Lang::Get("pick_row_alias", at, face.survivor.c_str(), face.account.c_str(), note.c_str()).c_str());
            else
                u.SendServerMessage(pc, FColorList::White, "{}",
                    Lang::Get("pick_row", at, face.Label().c_str(), note.c_str()).c_str());
            ++at;
        }
    }

    inline void OfferChoices(AShooterPlayerController* pc, const std::vector<Lineup::Face>& board, long long amount)
    {
        if (!pc || board.empty()) return;

        const std::string cmd = str("Commands", "BountyCMD", "/bounty");
        const long long stake = amount > 0 ? amount : static_cast<long long>(get<int>("Bounty", "MinBounty", 100));

        Lineup::Offer(EosOf(pc), board, amount);
        AsaApi::GetApiUtils().SendServerMessage(pc, FColorList::White, "{}",
            Lang::Get("pick_how", cmd.c_str(), stake).c_str());
    }

    inline std::string VictimEOS(AShooterCharacter* c)
    {
        if (!c) return "";
        try
        {
            APlayerController* pc = c->GetOwnerController();
            if (pc)
            {
                FString e = AsaApi::GetApiUtils().GetEOSIDFromController(pc);
                if (!e.IsEmpty()) return e.ToStringUTF8();
            }
        }
        catch (...) {}
        try
        {
            auto pid = AsaApi::GetApiUtils().GetPlayerID(static_cast<APrimalCharacter*>(c));
            if (pid != 0)
            {
                FString e = AsaApi::GetApiUtils().GetEOSIDForPlayerID(static_cast<int>(pid));
                if (!e.IsEmpty()) return e.ToStringUTF8();
            }
        }
        catch (...) {}
        return "";
    }

    inline bool SameTeam(AShooterCharacter* victim, AShooterPlayerController* killer)
    {
        try
        {
            const int vt = victim->TargetingTeamField();
            AShooterCharacter* kc = killer->GetPlayerCharacter();
            if (!kc) return false;
            return vt == kc->TargetingTeamField();
        }
        catch (...) { return false; }
    }

    inline void OnDeath(AShooterCharacter* victim, AController* killer)
    {
        const std::string victimEOS = VictimEOS(victim);
        if (victimEOS.empty()) return;

        AShooterPlayerController* killerPC = AsPlayer(killer);
        const std::string killerEOS = killerPC ? EosOf(killerPC) : std::string("");
        const bool mates = killerPC && get<bool>("Bounty", "BlockSameTribe", true) && SameTeam(victim, killerPC);

        if (Lineup::WantsRevenge() && !killerEOS.empty() && killerEOS != victimEOS && !mates)
            Lineup::RememberKill(victimEOS, killerEOS, NameOf(killerPC));

        auto it = Store::bounties.find(victimEOS);
        if (it == Store::bounties.end() || it->second.pool <= 0) return;

        if (killerEOS.empty() || killerEOS == victimEOS) return;
        if (mates) return;

        Quarry::NoteBody(victim, victimEOS);
        Quarry::Note(killerPC, killerEOS);

        if (Store::frozen)
        {
            AsaApi::GetApiUtils().SendServerMessage(killerPC, FColorList::Yellow, "{}",
                Lang::Get("frozen_no_pay").c_str());
            if (isDebug)
                Log::GetLog()->info("The board is on hold, so I left the {} point bounty on {} alone.",
                    it->second.pool, victimEOS);
            return;
        }

        if (get<bool>("Levels", "CheckOnKill", true))
        {
            const Quarry::Verdict call = Quarry::StillHuntable(Quarry::LevelFor(victimEOS, nullptr));
            if (!call.open)
            {
                const std::string wasName = it->second.targetName.empty() ? std::string("that player") : it->second.targetName;
                const long long wasPool = it->second.pool;
                RefundAndClose(victimEOS);

                AsaApi::GetApiUtils().SendServerMessage(killerPC, FColorList::Yellow, "{}",
                    Lang::Get("lvl_claim_void", wasName.c_str()).c_str());

                Notify::Card voided;
                voided.unix = Store::Now();
                voided.title = "Bounty called off";
                voided.topic = "CalledOff";
                voided.color = 0x93a9b4;
                voided.description = fmt::format(
                    "**{}** is under your level rules now, so I did not pay that {} point pot out. The placers have their points back.",
                    wasName, wasPool);
                voided.fields = { { "Why", call.say } };
                Notify::note(voided);
                return;
            }
        }

        const long long pool = it->second.pool;
        const std::string targetName = it->second.targetName.empty() ? std::string("a player") : it->second.targetName;
        const size_t funders = it->second.placers.size();
        const std::string killerName = NameOf(killerPC);

        const double cutPct = get<double>("Bounty", "HouseCutPct", 0.0);
        long long cut = static_cast<long long>(std::floor(pool * cutPct));
        if (cut < 0) cut = 0;
        long long payout = pool - cut;
        if (payout < 0) payout = 0;

        Economy::Credit(killerEOS, payout);
        auto& h = Store::hunters[killerEOS];
        h.name = killerName; h.collected += payout; h.claims += 1;

        Store::bounties.erase(it);
        Store::MarkDirty();

        AsaApi::GetApiUtils().SendServerMessageToAll(FColorList::Gold, "{}",
            Lang::Get("claim_broadcast", killerName.c_str(), pool, targetName.c_str()).c_str());
        AsaApi::GetApiUtils().SendServerMessage(killerPC, FColorList::Green, "{}",
            Lang::Get("claim_paid", payout).c_str());

        Notify::Card e;
        e.unix = Store::Now();
        e.title = "Bounty claimed";
        e.topic = "Claimed";
        e.color = 0xe5504a;
        e.pingHere = pool >= get<int>("Bounty", "PingPoolAtOrAbove", 100000);
        e.description = Notify::who(killerName, killerEOS) + " hunted down " + Notify::who(targetName, victimEOS) + ".";
        e.fields = {
            { "Pool", std::to_string(pool) },
            { "Payout", std::to_string(payout) },
            { "Funders", std::to_string(funders) }
        };
        if (cut > 0) e.fields.push_back({ "Server cut", std::to_string(cut) });
        Notify::note(e);
    }

    inline void Place(AShooterPlayerController* pc, const Lineup::Face& mark, long long amount)
    {
        if (!pc) return;
        auto& u = AsaApi::GetApiUtils();
        const std::string placerEOS = EosOf(pc);
        const std::string placerName = NameOf(pc);

        Lineup::pending.erase(placerEOS);

        if (!PermissionsBridge::HasPermission(FString::FromStringUTF8(placerEOS), FString("BountyBoard.Use")))
        { u.SendServerMessage(pc, FColorList::Red, "{}", Lang::Get("no_permission").c_str()); return; }

        if (Store::frozen)
        { u.SendServerMessage(pc, FColorList::Red, "{}", Lang::Get("board_frozen").c_str()); return; }

        const long long minB = get<int>("Bounty", "MinBounty", 100);
        const long long maxB = get<int>("Bounty", "MaxBounty", 100000);
        if (amount < minB) { u.SendServerMessage(pc, FColorList::Red, "{}", Lang::Get("min_bounty", minB).c_str()); return; }
        if (amount > maxB) { u.SendServerMessage(pc, FColorList::Red, "{}", Lang::Get("max_bounty", maxB).c_str()); return; }

        AShooterPlayerController* tgt = mark.pc;
        const std::string targetEOS = mark.eos;
        const std::string canonical = mark.Label();

        if (targetEOS.empty())
        { u.SendServerMessage(pc, FColorList::Red, "{}", Lang::Get("target_no_id").c_str()); return; }

        if (!tgt && !Lineup::WantsOffline())
        { u.SendServerMessage(pc, FColorList::Red, "{}", Lang::Get("target_offline_off", canonical.c_str()).c_str()); return; }

        if (targetEOS == placerEOS && get<bool>("Bounty", "BlockSelf", true))
        { u.SendServerMessage(pc, FColorList::Red, "{}", Lang::Get("no_self").c_str()); return; }

        const int targetLevel = Quarry::LevelFor(targetEOS, tgt);
        const int placerLevel = Quarry::LevelFor(placerEOS, pc);
        if (tgt) Quarry::Note(tgt, targetEOS);
        else Quarry::Remember(targetEOS, "", targetLevel);
        Quarry::Note(pc, placerEOS);

        const Quarry::Verdict call = Quarry::MayBeHunted(targetLevel, placerLevel);
        if (!call.open)
        {
            u.SendServerMessage(pc, FColorList::Red, "{}", call.say.c_str());
            if (isDebug)
                Log::GetLog()->info("I turned {} away from a bounty on {} because of {}.",
                    placerName, canonical, call.tag);
            return;
        }

        if (Economy::Balance(placerEOS) < amount)
        { u.SendServerMessage(pc, FColorList::Red, "{}", Lang::Get("not_enough_points", amount).c_str()); return; }
        if (!Economy::Charge(placerEOS, amount))
        { u.SendServerMessage(pc, FColorList::Red, "{}", Lang::Get("charge_failed").c_str()); return; }

        auto& b = Store::bounties[targetEOS];
        if (b.createdAt == 0) b.createdAt = Store::Now();
        b.targetName = canonical;
        b.pool += amount;
        b.placers[placerEOS] += amount;
        Store::MarkDirty();

        u.SendServerMessage(pc, FColorList::Green, "{}",
            Lang::Get("place_ok", amount, canonical.c_str(), b.pool).c_str());

        if (!tgt)
            u.SendServerMessage(pc, FColorList::White, "{}",
                Lang::Get("place_offline", canonical.c_str()).c_str());

        if (tgt && get<bool>("Bounty", "NotifyTarget", true))
            u.SendServerMessage(tgt, FColorList::Red, "{}", Lang::Get("target_warned", b.pool).c_str());

        if (get<bool>("Bounty", "AnnounceToAll", true))
            u.SendServerMessageToAll(FColorList::Yellow, "{}",
                Lang::Get("place_broadcast", placerName.c_str(), canonical.c_str(), b.pool).c_str());

        Notify::Card e;
        e.unix = Store::Now();
        e.title = "Bounty placed";
        e.topic = "Placed";
        e.color = 0xe48230;
        e.description = Notify::who(placerName, placerEOS) + " put a bounty on " + Notify::who(canonical, targetEOS) + ".";
        e.fields = { { "Added", std::to_string(amount) }, { "Total pot", std::to_string(b.pool) } };
        Notify::note(e);
    }

    inline void PlaceByText(AShooterPlayerController* pc, const std::string& typed, long long amount)
    {
        if (!pc) return;
        auto& u = AsaApi::GetApiUtils();

        const std::string findCmd = str("Commands", "FindCMD", "/bountywho");
        const std::string bountyCmd = str("Commands", "BountyCMD", "/bounty");

        const Lineup::Callout out = Lineup::Search(pc, typed);

        if (out.expired)
        {
            u.SendServerMessage(pc, FColorList::Yellow, "{}", Lang::Get("pick_stale", findCmd.c_str()).c_str());
            return;
        }

        if (out.noKiller)
        {
            u.SendServerMessage(pc, FColorList::Yellow, "{}", Lang::Get("revenge_none").c_str());
            return;
        }

        if (out.carried > 0 && amount <= 0) amount = out.carried;

        if (out.crowded)
        {
            u.SendServerMessage(pc, FColorList::Yellow, "{}", Lang::Get("many_head", typed.c_str()).c_str());
            ShowChoices(pc, out.board);
            OfferChoices(pc, out.board, amount);

            if (isDebug)
                Log::GetLog()->info("{} typed {} and {} players looked just as likely, so I asked them to pick.",
                    NameOf(pc), typed, out.board.size());
            return;
        }

        if (out.solved && out.guessed && Lineup::AsksFirst())
        {
            u.SendServerMessage(pc, FColorList::Yellow, "{}",
                Lang::Get("guess_head", typed.c_str(), out.pick.Label().c_str()).c_str());
            ShowChoices(pc, out.board);
            OfferChoices(pc, out.board, amount);

            if (isDebug)
                Log::GetLog()->info("{} typed {} and the closest name I have is {}, so I asked before spending anything.",
                    NameOf(pc), typed, out.pick.Label());
            return;
        }

        if (!out.solved)
        {
            u.SendServerMessage(pc, FColorList::Red, "{}",
                Lang::Get("target_not_found", typed.c_str(), findCmd.c_str()).c_str());

            if (!out.board.empty())
            {
                u.SendServerMessage(pc, FColorList::Yellow, "{}", Lang::Get("find_close").c_str());
                ShowChoices(pc, out.board);
                OfferChoices(pc, out.board, amount);
            }

            if (isDebug)
                Log::GetLog()->info("{} typed {} and I matched nobody. I had {} near misses to offer.",
                    NameOf(pc), typed, out.board.size());
            return;
        }

        if (amount <= 0)
        {
            u.SendServerMessage(pc, FColorList::Yellow, "{}",
                Lang::Get("usage_bounty", bountyCmd.c_str(), findCmd.c_str()).c_str());
            return;
        }

        if (isDebug)
            Log::GetLog()->info("{} typed {} and I read that as {} [{}], score {}.",
                NameOf(pc), typed, out.pick.Label(), out.pick.eos, out.pick.mark);

        if (out.guessed)
            u.SendServerMessage(pc, FColorList::Yellow, "{}",
                Lang::Get("guess_took", typed.c_str(), out.pick.Label().c_str()).c_str());

        Place(pc, out.pick, amount);
    }

    inline void Lookup(AShooterPlayerController* pc, const std::string& typed)
    {
        if (!pc) return;
        auto& u = AsaApi::GetApiUtils();

        if (typed.empty())
        {
            std::vector<Lineup::Face> here;
            for (const Lineup::Face& one : Lineup::Roster())
                if (one.online) here.push_back(one);

            std::sort(here.begin(), here.end(),
                [](const Lineup::Face& a, const Lineup::Face& b) { return a.Label() < b.Label(); });

            const std::size_t room = 12;
            const std::size_t total = here.size();
            if (total > room) here.resize(room);

            u.SendServerMessage(pc, FColorList::Gold, "{}", Lang::Get("who_online_head").c_str());
            ShowChoices(pc, here);
            OfferChoices(pc, here, 0);

            if (total > room)
                u.SendServerMessage(pc, FColorList::White, "{}",
                    Lang::Get("who_more", static_cast<long long>(total - room)).c_str());
            return;
        }

        const Lineup::Callout out = Lineup::Search(pc, typed);

        if (out.board.empty() && !out.solved)
        {
            u.SendServerMessage(pc, FColorList::Red, "{}", Lang::Get("who_none", typed.c_str()).c_str());
            return;
        }

        std::vector<Lineup::Face> board = out.board;
        if (board.empty() && out.solved) board.push_back(out.pick);

        u.SendServerMessage(pc, FColorList::Gold, "{}", Lang::Get("who_head", typed.c_str()).c_str());
        ShowChoices(pc, board);
        OfferChoices(pc, board, 0);
    }

    inline void ListTop(AShooterPlayerController* pc)
    {
        if (!pc) return;
        auto& u = AsaApi::GetApiUtils();
        const int count = get<int>("Bounty", "ListCount", 10);

        if (Precinct::ClusterWide())
        {
            const std::vector<Precinct::WideRow> wide = Precinct::Everything();
            if (wide.empty())
            { u.SendServerMessage(pc, FColorList::White, "{}", Lang::Get("board_empty").c_str()); return; }

            u.SendServerMessage(pc, FColorList::Gold, "{}",
                Lang::Get("top_header_far", Precinct::MapsUp()).c_str());

            int placed = 0;
            for (const Precinct::WideRow& one : wide)
            {
                if (placed >= count) break;
                const char* who = one.row.name.empty() ? "Unknown" : one.row.name.c_str();
                const Trail::Sighting spot = Trail::Find(one.row.eos);
                const std::string where = Trail::MapOf(spot, one.server);
                if (one.row.housePool > 0)
                    u.SendServerMessage(pc, FColorList::White, "{}",
                        Lang::Get("top_row_far_house", placed + 1, who, one.row.pool, where.c_str()).c_str());
                else if (Trail::Worth(spot) && !spot.online)
                    u.SendServerMessage(pc, FColorList::White, "{}",
                        Lang::Get("top_row_last", placed + 1, who, one.row.pool, where.c_str()).c_str());
                else
                    u.SendServerMessage(pc, FColorList::White, "{}",
                        Lang::Get("top_row_far", placed + 1, who, one.row.pool, where.c_str()).c_str());
                placed++;
            }
            return;
        }

        std::vector<std::pair<std::string, const Store::Bounty*>> list;
        for (auto& [eos, b] : Store::bounties) if (b.pool > 0) list.push_back({ eos, &b });
        std::sort(list.begin(), list.end(),
            [](const auto& a, const auto& b) { return a.second->pool > b.second->pool; });

        if (list.empty())
        { u.SendServerMessage(pc, FColorList::White, "{}", Lang::Get("board_empty").c_str()); return; }

        u.SendServerMessage(pc, FColorList::Gold, "{}", Lang::Get("top_header").c_str());
        int shown = 0;
        for (auto& [eos, b] : list)
        {
            if (shown >= count) break;
            const char* who = b->targetName.empty() ? "Unknown" : b->targetName.c_str();
            if (b->housePool > 0)
                u.SendServerMessage(pc, FColorList::White, "{}",
                    Lang::Get("top_row_house", shown + 1, who, b->pool).c_str());
            else
                u.SendServerMessage(pc, FColorList::White, "{}",
                    Lang::Get("top_row", shown + 1, who, b->pool, static_cast<int>(b->placers.size())).c_str());
            shown++;
        }
    }

    inline void HunterTop(AShooterPlayerController* pc)
    {
        if (!pc) return;
        auto& u = AsaApi::GetApiUtils();
        const int count = get<int>("Bounty", "ListCount", 10);

        std::vector<const Store::Hunter*> list;
        for (auto& [eos, h] : Store::hunters) list.push_back(&h);
        std::sort(list.begin(), list.end(),
            [](const Store::Hunter* a, const Store::Hunter* b) { return a->collected > b->collected; });

        u.SendServerMessage(pc, FColorList::Gold, "{}", Lang::Get("hunters_header").c_str());
        int shown = 0;
        for (const auto* h : list)
        {
            if (shown >= count) break;
            if (h->collected <= 0) continue;
            u.SendServerMessage(pc, FColorList::White, "{}",
                Lang::Get("hunters_row", shown + 1, (h->name.empty() ? "Unknown" : h->name.c_str()), h->collected, h->claims).c_str());
            shown++;
        }
        if (shown == 0) u.SendServerMessage(pc, FColorList::White, "{}", Lang::Get("hunters_empty").c_str());
    }

    inline void Mine(AShooterPlayerController* pc)
    {
        if (!pc) return;
        auto& u = AsaApi::GetApiUtils();
        const std::string eos = EosOf(pc);

        auto on = Store::bounties.find(eos);
        if (on != Store::bounties.end() && on->second.pool > 0)
            u.SendServerMessage(pc, FColorList::Red, "{}",
                Lang::Get("mine_on_you", on->second.pool, static_cast<int>(on->second.placers.size())).c_str());
        else
            u.SendServerMessage(pc, FColorList::Green, "{}", Lang::Get("mine_clear").c_str());

        int placed = 0;
        for (auto& [teos, b] : Store::bounties)
        {
            auto p = b.placers.find(eos);
            if (p != b.placers.end())
            {
                u.SendServerMessage(pc, FColorList::White, "{}",
                    Lang::Get("mine_placed", p->second, (b.targetName.empty() ? "a player" : b.targetName.c_str())).c_str());
                placed++;
            }
        }
        if (placed == 0) u.SendServerMessage(pc, FColorList::White, "{}", Lang::Get("mine_none").c_str());
    }

    inline void CheckExpiry()
    {
        const int hours = get<int>("Bounty", "ExpireHours", 0);
        const long long now = Store::Now();
        const long long ttl = static_cast<long long>(hours) * 3600;

        std::vector<std::string> expired;
        for (auto& [eos, b] : Store::bounties)
        {
            if (b.expiresAt > 0)
            {
                if (now >= b.expiresAt) expired.push_back(eos);
                continue;
            }
            if (hours > 0 && b.createdAt > 0 && now - b.createdAt >= ttl) expired.push_back(eos);
        }

        for (const auto& eos : expired)
        {
            Store::Bounty b = Store::bounties[eos];
            const long long backToPlayers = RefundAndClose(eos);

            Notify::Card e;
            e.unix = now;
            e.title = "Bounty expired";
            e.topic = "Expired";
            e.color = 0x93a9b4;
            e.description = fmt::format("The bounty on **{}** ran out of time. I sent {} points back to the placers.",
                b.targetName.empty() ? "a player" : b.targetName, backToPlayers < 0 ? b.pool : backToPlayers);
            if (b.housePool > 0)
                e.fields = { { "Server money dropped", std::to_string(b.housePool) } };
            Notify::note(e);
        }
    }

    inline bool AnnounceMostWanted(bool askedFor = false)
    {
        if (!askedFor && !get<bool>("Bounty", "AnnounceMostWanted", true)) return false;

        if (Precinct::ClusterWide())
        {
            const std::vector<Precinct::WideRow> wide = Precinct::Everything();
            if (wide.empty()) return false;

            const Precinct::WideRow& best = wide.front();
            const std::string who = best.row.name.empty() ? std::string("a player") : best.row.name;

            const Trail::Sighting spot = Trail::Find(best.row.eos);
            const std::string where = Trail::Phrase(spot);

            std::string shout;
            if (!where.empty())
            {
                shout = Trail::Crossed(best.row.eos, spot)
                    ? Lang::Get("most_wanted_moved", who.c_str(), best.row.pool, spot.server.c_str())
                    : Lang::Get("most_wanted_at", who.c_str(), best.row.pool, where.c_str());
            }
            else
            {
                shout = best.here
                    ? Lang::Get("most_wanted", who.c_str(), best.row.pool)
                    : Lang::Get("most_wanted_far", who.c_str(), best.row.pool, best.server.c_str());
            }

            AsaApi::GetApiUtils().SendServerMessageToAll(FColorList::Gold, "{}", shout.c_str());

            if (isDebug)
                Log::GetLog()->info("Most wanted is {} at {} points. The bounty sits on {} and I last put them {}.",
                    who, best.row.pool, best.server,
                    where.empty() ? std::string("nowhere I know of") : where);

            return true;
        }

        const Store::Bounty* best = nullptr;
        for (auto& [eos, b] : Store::bounties)
            if (b.pool > 0 && (!best || b.pool > best->pool)) best = &b;
        if (!best) return false;
        AsaApi::GetApiUtils().SendServerMessageToAll(FColorList::Gold, "{}",
            Lang::Get("most_wanted", (best->targetName.empty() ? "a player" : best->targetName.c_str()), best->pool).c_str());
        return true;
    }
}
