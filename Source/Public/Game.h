#pragma once

#include "BountyBoard.h"
#include "Store.h"
#include "Bridges.h"
#include "Discord.h"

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
        if (ArkShopBridge::linked) return ArkShopBridge::GetPoints(FString(eos.c_str()));
        auto it = Store::internalBalance.find(eos);
        return it == Store::internalBalance.end() ? 0 : it->second;
    }
    inline bool Charge(const std::string& eos, long long amount)
    {
        if (amount <= 0) return true;
        if (ArkShopBridge::linked) return ArkShopBridge::SpendPoints(static_cast<int>(amount), FString(eos.c_str()));
        auto& bal = Store::internalBalance[eos];
        if (bal < amount) return false;
        bal -= amount; Store::MarkDirty(); return true;
    }
    inline void Credit(const std::string& eos, long long amount)
    {
        if (amount <= 0) return;
        if (ArkShopBridge::linked)
            ArkShopBridge::AddPoints(static_cast<int>(amount > 2000000000LL ? 2000000000LL : amount), FString(eos.c_str()));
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

    inline std::string EosOf(AShooterPlayerController* pc)
    {
        return pc ? AsaApi::GetApiUtils().GetEOSIDFromController(pc).ToString() : std::string("");
    }
    inline std::string NameOf(AShooterPlayerController* pc)
    {
        return pc ? AsaApi::GetApiUtils().GetSteamName(pc).ToString() : std::string("Unknown");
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

    inline AShooterPlayerController* FindOnlineByName(const std::string& name)
    {
        const std::string want = Lower(name);
        if (want.empty()) return nullptr;
        AShooterPlayerController* partial = nullptr;
        try
        {
            auto& list = AsaApi::GetApiUtils().GetWorld()->PlayerControllerListField();
            for (TWeakObjectPtr<APlayerController> w : list)
            {
                auto* pc = static_cast<AShooterPlayerController*>(w.Get());
                if (!pc) continue;
                const std::string n = Lower(AsaApi::GetApiUtils().GetSteamName(pc).ToString());
                if (n == want) return pc;
                if (!partial && n.find(want) != std::string::npos) partial = pc;
            }
        }
        catch (...) {}
        return partial;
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
                if (!e.IsEmpty()) return e.ToString();
            }
        }
        catch (...) {}
        try
        {
            auto pid = AsaApi::GetApiUtils().GetPlayerID(static_cast<APrimalCharacter*>(c));
            if (pid != 0)
            {
                FString e = AsaApi::GetApiUtils().GetEOSIDForPlayerID(static_cast<int>(pid));
                if (!e.IsEmpty()) return e.ToString();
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

        auto it = Store::bounties.find(victimEOS);
        if (it == Store::bounties.end() || it->second.pool <= 0) return;

        AShooterPlayerController* killerPC = AsPlayer(killer);
        if (!killerPC) return;
        const std::string killerEOS = EosOf(killerPC);
        if (killerEOS.empty() || killerEOS == victimEOS) return;

        if (get<bool>("Bounty", "BlockSameTribe", true) && SameTeam(victim, killerPC)) return;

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

        AsaApi::GetApiUtils().SendServerMessageToAll(FColorList::Gold,
            "{} just collected the {} point bounty on {}!", killerName.c_str(), pool, targetName.c_str());
        AsaApi::GetApiUtils().SendServerMessage(killerPC, FColorList::Green,
            "You got your mark! I paid you {} points.", payout);

        Notify::Card e;
        e.unix = Store::Now();
        e.title = "Bounty claimed";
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

    inline void Place(AShooterPlayerController* pc, const std::string& targetName, long long amount)
    {
        if (!pc) return;
        auto& u = AsaApi::GetApiUtils();
        const std::string placerEOS = EosOf(pc);
        const std::string placerName = NameOf(pc);

        if (!PermissionsBridge::HasPermission(FString(placerEOS.c_str()), FString("BountyBoard.Use")))
        { u.SendServerMessage(pc, FColorList::Red, "You do not have permission to place a bounty right now."); return; }

        const long long minB = get<int>("Bounty", "MinBounty", 100);
        const long long maxB = get<int>("Bounty", "MaxBounty", 100000);
        if (amount < minB) { u.SendServerMessage(pc, FColorList::Red, "The smallest bounty is {} points.", minB); return; }
        if (amount > maxB) { u.SendServerMessage(pc, FColorList::Red, "The biggest bounty is {} points.", maxB); return; }

        AShooterPlayerController* tgt = FindOnlineByName(targetName);
        if (!tgt)
        { u.SendServerMessage(pc, FColorList::Red, "I could not find a player named {}. They need to be online.", targetName.c_str()); return; }

        const std::string targetEOS = EosOf(tgt);
        const std::string canonical = NameOf(tgt);
        if (targetEOS.empty())
        { u.SendServerMessage(pc, FColorList::Red, "I could not read that player's id right now. Try again in a moment."); return; }
        if (targetEOS == placerEOS && get<bool>("Bounty", "BlockSelf", true))
        { u.SendServerMessage(pc, FColorList::Red, "You can not put a bounty on yourself."); return; }

        if (Economy::Balance(placerEOS) < amount)
        { u.SendServerMessage(pc, FColorList::Red, "You do not have enough points. This bounty costs {}.", amount); return; }
        if (!Economy::Charge(placerEOS, amount))
        { u.SendServerMessage(pc, FColorList::Red, "I could not take your points. Try again."); return; }

        auto& b = Store::bounties[targetEOS];
        if (b.createdAt == 0) b.createdAt = Store::Now();
        b.targetName = canonical;
        b.pool += amount;
        b.placers[placerEOS] += amount;
        Store::MarkDirty();

        u.SendServerMessage(pc, FColorList::Green, "You placed a {} point bounty on {}. The pot is now {}.",
            amount, canonical.c_str(), b.pool);

        if (get<bool>("Bounty", "NotifyTarget", true))
            u.SendServerMessage(tgt, FColorList::Red, "Watch your back. There is a {} point bounty on you!", b.pool);

        if (get<bool>("Bounty", "AnnounceToAll", true))
            u.SendServerMessageToAll(FColorList::Yellow, "{} placed a bounty on {}! The pot is now {}.",
                placerName.c_str(), canonical.c_str(), b.pool);

        Notify::Card e;
        e.unix = Store::Now();
        e.title = "Bounty placed";
        e.color = 0xe48230;
        e.description = Notify::who(placerName, placerEOS) + " put a bounty on " + Notify::who(canonical, targetEOS) + ".";
        e.fields = { { "Added", std::to_string(amount) }, { "Total pot", std::to_string(b.pool) } };
        Notify::note(e);
    }

    inline void ListTop(AShooterPlayerController* pc)
    {
        if (!pc) return;
        auto& u = AsaApi::GetApiUtils();
        const int count = get<int>("Bounty", "ListCount", 10);

        std::vector<std::pair<std::string, const Store::Bounty*>> list;
        for (auto& [eos, b] : Store::bounties) if (b.pool > 0) list.push_back({ eos, &b });
        std::sort(list.begin(), list.end(),
            [](const auto& a, const auto& b) { return a.second->pool > b.second->pool; });

        if (list.empty())
        { u.SendServerMessage(pc, FColorList::White, "The board is empty right now. Be the first to place a bounty."); return; }

        u.SendServerMessage(pc, FColorList::Gold, "Top bounties:");
        int shown = 0;
        for (auto& [eos, b] : list)
        {
            if (shown >= count) break;
            u.SendServerMessage(pc, FColorList::White, "{}. {} for {} points ({} hunters)",
                shown + 1, (b->targetName.empty() ? "Unknown" : b->targetName.c_str()), b->pool, static_cast<int>(b->placers.size()));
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

        u.SendServerMessage(pc, FColorList::Gold, "Top bounty hunters:");
        int shown = 0;
        for (const auto* h : list)
        {
            if (shown >= count) break;
            if (h->collected <= 0) continue;
            u.SendServerMessage(pc, FColorList::White, "{}. {} earned {} from {} kills",
                shown + 1, (h->name.empty() ? "Unknown" : h->name.c_str()), h->collected, h->claims);
            shown++;
        }
        if (shown == 0) u.SendServerMessage(pc, FColorList::White, "No hunters yet. Go claim a bounty!");
    }

    inline void Mine(AShooterPlayerController* pc)
    {
        if (!pc) return;
        auto& u = AsaApi::GetApiUtils();
        const std::string eos = EosOf(pc);

        auto on = Store::bounties.find(eos);
        if (on != Store::bounties.end() && on->second.pool > 0)
            u.SendServerMessage(pc, FColorList::Red, "There is a {} point bounty on you ({} hunters). Stay sharp.",
                on->second.pool, static_cast<int>(on->second.placers.size()));
        else
            u.SendServerMessage(pc, FColorList::Green, "No bounty on your head right now. You are in the clear.");

        int placed = 0;
        for (auto& [teos, b] : Store::bounties)
        {
            auto p = b.placers.find(eos);
            if (p != b.placers.end())
            {
                u.SendServerMessage(pc, FColorList::White, "You put {} on {}.",
                    p->second, (b.targetName.empty() ? "a player" : b.targetName.c_str()));
                placed++;
            }
        }
        if (placed == 0) u.SendServerMessage(pc, FColorList::White, "You have no bounties out right now.");
    }

    inline void CheckExpiry()
    {
        const int hours = get<int>("Bounty", "ExpireHours", 0);
        if (hours <= 0) return;
        const long long now = Store::Now();
        const long long ttl = static_cast<long long>(hours) * 3600;

        std::vector<std::string> expired;
        for (auto& [eos, b] : Store::bounties)
            if (b.createdAt > 0 && now - b.createdAt >= ttl) expired.push_back(eos);

        for (const auto& eos : expired)
        {
            Store::Bounty b = Store::bounties[eos];
            for (auto& [pe, amt] : b.placers) Economy::Credit(pe, amt);
            Store::bounties.erase(eos);

            Notify::Card e;
            e.unix = now;
            e.title = "Bounty expired";
            e.color = 0x93a9b4;
            e.description = fmt::format("The bounty on **{}** ran out of time. I sent {} points back to the placers.",
                b.targetName.empty() ? "a player" : b.targetName, b.pool);
            Notify::note(e);
        }
        if (!expired.empty()) Store::MarkDirty();
    }

    inline void AnnounceMostWanted()
    {
        if (!get<bool>("Bounty", "AnnounceMostWanted", true)) return;
        const Store::Bounty* best = nullptr;
        for (auto& [eos, b] : Store::bounties)
            if (b.pool > 0 && (!best || b.pool > best->pool)) best = &b;
        if (!best) return;
        AsaApi::GetApiUtils().SendServerMessageToAll(FColorList::Gold,
            "Most wanted: {} has a {} point bounty. Hunt them down!",
            (best->targetName.empty() ? "a player" : best->targetName.c_str()), best->pool);
    }
}
